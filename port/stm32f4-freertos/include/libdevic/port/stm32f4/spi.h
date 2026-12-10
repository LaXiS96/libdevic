#pragma once

struct devic_spi_config
{
    /** `SPI*` */
    uint32_t spi;
    devic_gpio_pin_t sck;
    devic_gpio_pin_t mosi;
    devic_gpio_pin_t miso;
    /** `GPIO_AF*` */
    uint8_t alt_func_num;
    /** `SPI_CR1_BR_FPCLK_DIV_*` of the peripheral bus clock */
    uint8_t baudrate;
    /** Use one data line (MOSI in master mode) for half duplex communication */
    bool bidirectional;

    const devic_dma_config_t *dma_tx;
    const devic_dma_config_t *dma_rx;
};

struct devic_spi
{
    const devic_spi_config_t *config;
    devic_event_t dma_complete;
};

devic_err_t devic_spi_init(devic_spi_t *dev, const devic_spi_config_t *config);
void devic_spi_dma_tx_irq_handler(devic_spi_t *spi);
void devic_spi_dma_rx_irq_handler(devic_spi_t *spi);
