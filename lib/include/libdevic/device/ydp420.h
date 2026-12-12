#pragma once

#include <libdevic.h>

// TODO these shouldn't be here?
#define LCD_WIDTH 300
#define LCD_HEIGHT 400
#define LCD_STRIDE (LCD_WIDTH / 2) // 150bytes per 2 rows, 4pixels per byte in a 2x2 grid
#define LCD_DIRTY_SIZE (16 * LCD_STRIDE)
#define LCD_CA_MIN 5
#define LCD_CA_MAX 54
#define LCD_RA_MIN 0
#define LCD_RA_MAX 199

typedef enum
{
    LCD_COLOR_OFF = 0b000,
    LCD_COLOR_CYAN = 0b001,
    LCD_COLOR_RED = 0b100,
    LCD_COLOR_BLACK = 0b101,
} lcd_color_t;

typedef struct
{
    devic_spi_t *spi;
    devic_gpio_t *cs;
    devic_gpio_t *dc;
} devic_ydp420_config_t;

typedef struct
{
    const devic_ydp420_config_t *config;
} devic_ydp420_t;

devic_err_t devic_ydp420_init(devic_ydp420_t *dev, devic_ydp420_config_t *config);
devic_err_t devic_ydp420_tearing_effect_line(devic_ydp420_t *dev, bool enable);
void devic_ydp420_set_pixel(uint16_t x, uint16_t y, lcd_color_t color);
void devic_ydp420_fill_rect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, lcd_color_t color);
devic_err_t devic_ydp420_flush(devic_ydp420_t *dev);
