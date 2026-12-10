#pragma once

typedef struct devic_spi_config devic_spi_config_t;

typedef struct devic_spi devic_spi_t;

devic_err_t devic_spi_transfer(devic_spi_t *spi, const uint8_t *write_data, size_t write_len, uint8_t *read_data, size_t read_len);
