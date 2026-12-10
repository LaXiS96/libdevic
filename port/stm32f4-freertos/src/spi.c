#include <libdevic/port/stm32f4.h>
#include <libopencm3/cm3/nvic.h>
#include <libopencm3/stm32/dma.h>
#include <libopencm3/stm32/gpio.h>
#include <libopencm3/stm32/spi.h>

// TODO error handling

// TODO document: init functions should remain port-specific, there is no need to abstract over them
//      since they will always be called from application code (are you sure about that?)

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

devic_err_t devic_spi_init(devic_spi_t *dev, const devic_spi_config_t *config)
{
    dev->config = config;

    uint32_t sck_port = devic_gpio_get_port(config->sck);
    uint16_t sck_pin = devic_gpio_get_pin(config->sck);

    devic_periph_enable(sck_port);

    // Keep SCK low. We switch SCK between output and AF modes as needed because the SPI
    // peripheral doesn't drive SCK low when it's disabled.
    // SCK pin must be set to 100MHz, otherwise the last bit of each byte may be corrupted (errata 2.11.4)
    gpio_clear(sck_port, sck_pin);
    gpio_mode_setup(sck_port, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, sck_pin);
    gpio_set_output_options(sck_port, GPIO_OTYPE_PP, GPIO_OSPEED_100MHZ, sck_pin);
    gpio_set_af(sck_port, config->alt_func_num, sck_pin);

    if (config->mosi != 0)
    {
        uint32_t mosi_port = devic_gpio_get_port(config->mosi);
        uint16_t mosi_pin = devic_gpio_get_pin(config->mosi);
        devic_periph_enable(mosi_port);
        gpio_set_af(mosi_port, config->alt_func_num, mosi_pin);
        gpio_mode_setup(mosi_port, GPIO_MODE_AF, GPIO_PUPD_NONE, mosi_pin);
    }

    if (config->miso != 0)
    {
        // TODO miso
        // uint32_t miso_port = devic_gpio_get_port(config->miso);
        // uint16_t miso_pin = devic_gpio_get_pin(config->miso);
        // devic_periph_enable(miso_port);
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
    // TODO we don't ever clean the dma_complete event, do we need to?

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

    gpio_mode_setup(devic_gpio_get_port(spi->config->sck), GPIO_MODE_AF, GPIO_PUPD_NONE, devic_gpio_get_pin(spi->config->sck));
    spi_enable(spi->config->spi);

    if (write)
    {
        if (spi->config->bidirectional)
            spi_set_bidirectional_transmit_only_mode(spi->config->spi);

        if (dma_tx)
        {
            devic_event_init(&spi->dma_complete);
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
    }

    // TODO what about dual-data-line reading?
    if (read)
    {
        // Clear any pending condition (RXNE mainly)
        SPI_DR(spi->config->spi);
        SPI_SR(spi->config->spi);

        if (dma_rx)
        {
            devic_event_init(&spi->dma_complete);
            dma_enable_stream(spi->config->dma_rx->dma, spi->config->dma_rx->stream);
        }

        if (spi->config->bidirectional)
            spi_set_bidirectional_receive_only_mode(spi->config->spi);

        if (dma_rx)
            devic_event_wait(&spi->dma_complete, UINT32_MAX);
        else
            for (size_t i = 0; i < read_len; i++)
                read_data[i] = spi_read(spi->config->spi);
    }

    // TODO see RM chapter 20.3.8 for properly terminating a bidirectional read
    gpio_mode_setup(devic_gpio_get_port(spi->config->sck), GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, devic_gpio_get_pin(spi->config->sck));
    spi_disable(spi->config->spi);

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
