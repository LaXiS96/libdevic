#include <libdevic/port/stm32f4.h>
#include <libopencm3/cm3/nvic.h>
#include <libopencm3/stm32/dma.h>
#include <libopencm3/stm32/gpio.h>
#include <libopencm3/stm32/spi.h>

// TODO error handling

static void dma_setup(const devic_dma_config_t *c, uint32_t spi, uint32_t direction)
{
    devic_periph_enable(c->dma);

    dma_stream_reset(c->dma, c->stream);
    dma_channel_select(c->dma, c->stream, c->channel);
    dma_set_priority(c->dma, c->stream, c->priority);
    dma_set_peripheral_address(c->dma, c->stream, (uint32_t)&SPI_DR(spi));
    dma_enable_memory_increment_mode(c->dma, c->stream);
    dma_set_transfer_mode(c->dma, c->stream, direction);
    dma_enable_transfer_complete_interrupt(c->dma, c->stream);
    nvic_set_priority(c->irq, c->irq_priority);
    nvic_clear_pending_irq(c->irq);
    nvic_enable_irq(c->irq);
}

static void spi_start(devic_spi_t *spi)
{
    gpio_mode_setup(spi->config->sck->port, GPIO_MODE_AF, GPIO_PUPD_NONE, spi->config->sck->pin);
    spi_enable(spi->config->spi);
}

static void spi_stop(devic_spi_t *spi)
{
    gpio_mode_setup(spi->config->sck->port, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, spi->config->sck->pin);
    spi_disable(spi->config->spi);
}

// TODO since we moved to separate runtime and config structs, we could bring this signature into hal
devic_err_t devic_spi_init(devic_spi_t *spi, const devic_spi_config_t *config)
{
    spi->config = config;
    devic_err_return(devic_event_init(&spi->dma_complete));

    devic_periph_enable(config->sck->port);

    // Keep SCK low. We switch SCK between output and AF modes as needed because the SPI
    // peripheral doesn't drive SCK low when it's disabled.
    // SCK pin must be set to 100MHz, otherwise the last bit of each byte may be corrupted (errata 2.11.4)
    gpio_clear(config->sck->port, config->sck->pin);
    gpio_mode_setup(config->sck->port, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, config->sck->pin);
    gpio_set_output_options(config->sck->port, GPIO_OTYPE_PP, GPIO_OSPEED_100MHZ, config->sck->pin);
    gpio_set_af(config->sck->port, config->sck->af, config->sck->pin);

    if (config->mosi != 0)
    {
        devic_periph_enable(config->mosi->port);
        gpio_set_af(config->mosi->port, config->mosi->af, config->mosi->pin);
        gpio_mode_setup(config->mosi->port, GPIO_MODE_AF, GPIO_PUPD_NONE, config->mosi->pin);
    }

    if (config->miso != 0)
    {
        // TODO miso
    }

    if (config->dma_tx != NULL)
        dma_setup(config->dma_tx, config->spi, DMA_SxCR_DIR_MEM_TO_PERIPHERAL);

    if (config->dma_rx != NULL)
        dma_setup(config->dma_rx, config->spi, DMA_SxCR_DIR_PERIPHERAL_TO_MEM);

    devic_periph_reset(config->spi);
    devic_periph_enable(config->spi);

    spi_set_master_mode(config->spi);
    spi_set_baudrate_prescaler(config->spi, config->baudrate);

    if (config->bidirectional)
        spi_set_bidirectional_mode(config->spi);

    spi_enable_software_slave_management(config->spi);
    // Internal NSS line must be driven high or the peripheral won't work
    spi_set_nss_high(config->spi);

    return DEVIC_OK;
}

devic_err_t devic_spi_transfer(devic_spi_t *spi, const uint8_t *write_data, size_t write_len, uint8_t *read_data, size_t read_len)
{
    bool write = write_data != NULL && write_len > 0;
    bool read = read_data != NULL && read_len > 0;
    if (!write && !read)
        return DEVIC_OK; // TODO or error?

    bool dma_tx = spi->config->dma_tx != NULL && write_len >= 8;
    if (dma_tx)
    {
        dma_disable_stream(spi->config->dma_tx->dma, spi->config->dma_tx->stream);
        while (DMA_SCR(spi->config->dma_tx->dma, spi->config->dma_tx->stream) & DMA_SxCR_EN)
            ;
        dma_clear_interrupt_flags(spi->config->dma_tx->dma, spi->config->dma_tx->stream, DMA_TCIF | DMA_HTIF | DMA_TEIF | DMA_DMEIF | DMA_FEIF);
        dma_set_memory_address(spi->config->dma_tx->dma, spi->config->dma_tx->stream, (uint32_t)write_data);
        dma_set_number_of_data(spi->config->dma_tx->dma, spi->config->dma_tx->stream, write_len);
        spi_enable_tx_dma(spi->config->spi);
    }
    else
        spi_disable_tx_dma(spi->config->spi);

    bool dma_rx = spi->config->dma_rx != NULL && read_len >= 8;
    if (dma_rx)
    {
        dma_disable_stream(spi->config->dma_rx->dma, spi->config->dma_rx->stream);
        while (DMA_SCR(spi->config->dma_rx->dma, spi->config->dma_rx->stream) & DMA_SxCR_EN)
            ;
        dma_clear_interrupt_flags(spi->config->dma_rx->dma, spi->config->dma_rx->stream, DMA_TCIF | DMA_HTIF | DMA_TEIF | DMA_DMEIF | DMA_FEIF);
        dma_set_memory_address(spi->config->dma_rx->dma, spi->config->dma_rx->stream, (uint32_t)read_data);
        dma_set_number_of_data(spi->config->dma_rx->dma, spi->config->dma_rx->stream, read_len);
        spi_enable_rx_dma(spi->config->spi);
    }
    else
        spi_disable_rx_dma(spi->config->spi);

    if (write)
    {
        if (spi->config->bidirectional)
            spi_set_bidirectional_transmit_only_mode(spi->config->spi);

        spi_start(spi);

        if (dma_tx)
        {
            dma_enable_stream(spi->config->dma_tx->dma, spi->config->dma_tx->stream);
            devic_event_wait(&spi->dma_complete, UINT32_MAX);
        }
        else
            for (size_t i = 0; i < write_len; i++)
                spi_send(spi->config->spi, write_data[i]);

        while (!(SPI_SR(spi->config->spi) & SPI_SR_TXE))
            ;
        while (SPI_SR(spi->config->spi) & SPI_SR_BSY)
            ;
        spi_stop(spi);
    }

    if (read)
    {
        // Clear any pending condition (RXNE mainly)
        SPI_DR(spi->config->spi);
        SPI_SR(spi->config->spi);

        if (spi->config->bidirectional)
            spi_set_bidirectional_receive_only_mode(spi->config->spi);

        if (dma_rx)
            dma_enable_stream(spi->config->dma_rx->dma, spi->config->dma_rx->stream);

        spi_start(spi);

        if (dma_rx)
            devic_event_wait(&spi->dma_complete, UINT32_MAX);
        else
            for (size_t i = 0; i < read_len; i++)
                read_data[i] = spi_read(spi->config->spi);

        // TODO see RM chapter 20.3.8 for properly terminating a bidirectional read
        spi_stop(spi);
    }

    return DEVIC_OK;
}

void devic_spi_dma_tx_irq_handler(devic_spi_t *spi)
{
    if (dma_get_interrupt_flag(spi->config->dma_tx->dma, spi->config->dma_tx->stream, DMA_TCIF))
    {
        dma_disable_stream(spi->config->dma_tx->dma, spi->config->dma_tx->stream);
        dma_clear_interrupt_flags(spi->config->dma_tx->dma, spi->config->dma_tx->stream, DMA_TCIF);

        devic_event_signal_from_isr(&spi->dma_complete);
    }
}

void devic_spi_dma_rx_irq_handler(devic_spi_t *spi)
{
    if (dma_get_interrupt_flag(spi->config->dma_rx->dma, spi->config->dma_rx->stream, DMA_TCIF))
    {
        dma_disable_stream(spi->config->dma_rx->dma, spi->config->dma_rx->stream);
        dma_clear_interrupt_flags(spi->config->dma_rx->dma, spi->config->dma_rx->stream, DMA_TCIF);

        devic_event_signal_from_isr(&spi->dma_complete);
    }
}
