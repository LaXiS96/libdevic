#include <libdevic/device/ydp420.h>
#include <libdevic/controller/st730x.h>

// TODO handle selection between st7305 and st7306
// TODO add runtime framerate change, power mode change
// TODO error handling and return
// TODO mutex lock for framebuffer while dma transfer / modification in progress

static uint8_t fb[LCD_STRIDE * (LCD_HEIGHT / 2)] = {};
static uint16_t fbdx1 = LCD_WIDTH, fbdy1 = LCD_HEIGHT, fbdx2 = 0, fbdy2 = 0;
static uint8_t fbd[LCD_DIRTY_SIZE] = {};

static inline bool is_selected(devic_ydp420_t *dev) { return devic_gpio_get(dev->config->cs) == 0; }
static inline void select(devic_ydp420_t *dev) { devic_gpio_clear(dev->config->cs); }
static inline void deselect(devic_ydp420_t *dev) { devic_gpio_set(dev->config->cs); }

static inline void set_command(devic_ydp420_t *dev) { devic_gpio_clear(dev->config->dc); }
static inline void set_data(devic_ydp420_t *dev) { devic_gpio_set(dev->config->dc); }

static inline devic_err_t send_data(devic_ydp420_t *dev, uint8_t *data, size_t len)
{
    set_data(dev);
    devic_err_return(devic_spi_transfer(dev->config->spi, data, len, NULL, 0));
    return DEVIC_OK;
}

static inline devic_err_t send_command(devic_ydp420_t *dev, st730x_command_t command)
{
    set_command(dev);
    devic_err_return(devic_spi_transfer(dev->config->spi, &command, 1, NULL, 0));
    return DEVIC_OK;
}

static inline devic_err_t send(devic_ydp420_t *dev, st730x_command_t command, uint8_t *data, size_t len)
{
    devic_err_return(send_command(dev, command));
    devic_err_return(send_data(dev, data, len));
    return DEVIC_OK;
}

static devic_err_t read_status(devic_ydp420_t *dev, st730x_status_t *status)
{
    bool desel = false;
    if (!is_selected(dev))
    {
        select(dev);
        desel = true;
    }
    uint8_t buf[3] = {};
    devic_err_return(send_command(dev, ST730X_CMD_RDDST));
    set_data(dev);
    devic_err_return(devic_spi_transfer(dev->config->spi, NULL, 0, buf, 3));
    if (desel)
        deselect(dev);
    *status = (buf[0] << 16) | (buf[1] << 8) | buf[2];
    return DEVIC_OK;
}

devic_err_t devic_ydp420_init(devic_ydp420_t *dev, devic_ydp420_config_t *config)
{
    dev->config = config;

    devic_gpio_output(config->cs);
    devic_gpio_output(config->dc);

    deselect(dev);

    // If SWRESET is sent during sleep in, must wait 120ms before sending SLPOUT
    st730x_status_t status = 0;
    devic_err_return(read_status(dev, &status));
    bool wait = !(status & ST730X_STATUS_SLOUT);

    select(dev);
    send_command(dev, ST730X_CMD_SWRESET);
    devic_delay_ms(5);

    // Enable RAM clear
    send(dev, ST730X_CMD_CLRAM, (uint8_t[]){0xCF}, 1);

    // Disable loading stored NVM settings
    send(dev, ST730X_CMD_NVMLOADCTRL, (uint8_t[]){0x17, 0x00}, 2);
    // Enable booster
    send(dev, ST730X_CMD_BSTEN, (uint8_t[]){0x01}, 1);
    // Gate voltage: high=17V, low=-10V (default: 0x0E=15V, 0x0A=-10V)
    // Value from Osptek initialization
    send(dev, ST730X_CMD_GCTRL, (uint8_t[]){0x12, 0x0A}, 2);

    // Source high positive voltage (4 modes)
    // Default: 0x41=5V
    // Formula: value * 0.02 + 3.7 V
    send(dev, ST730X_CMD_VSHPCTRL, (uint8_t[]){0x41 /*0x2C 115*/, 0x41, 0x41, 0x41}, 4);
    // Source low positive voltage (4 modes)
    // Default: 0x32=1V
    // Formula: value * 0.02 V
    send(dev, ST730X_CMD_VSLPCTRL, (uint8_t[]){0x32 /*0x26 0*/, 0x32, 0x32, 0x32}, 4);
    // Source high negative voltage (4 modes)
    // Default: 0x46=-3.9V
    // Formula: -(value * 0.02 + 2.5) V
    send(dev, ST730X_CMD_VSHNCTRL, (uint8_t[]){0x46 /*0x42 50*/, 0x46, 0x46, 0x46}, 4);
    // Source low negative voltage (4 modes)
    // Default: 0x46=-0.4V
    // Formula: 1 - (value * 0.02) V
    send(dev, ST730X_CMD_VSLNCTRL, (uint8_t[]){0x46 /*0x32 50*/, 0x46, 0x46, 0x46}, 4);

    // Oscillator: enabled, 0xA6 = 32Hz max HPM frame rate (0x80 = 51Hz max)
    send(dev, ST730X_CMD_OSCSET, (uint8_t[]){0xA6, 0xE9}, 2);
    // Frame rate: HPM @32Hz max -> bit[4] 0=16Hz, 1=32Hz
    //             HPM @51Hz max -> bit[4] 0=25.5Hz, 1=51Hz
    //             LPM bit[2:0] -> 0=.25Hz, 1=.5Hz, 2=1Hz, 3=2Hz, 4=4Hz, 5=8Hz
    send(dev, ST730X_CMD_FRCTRL, (uint8_t[]){0x12}, 1);

    // HPM gate waveform
    // Default: {0xE5, 0xF6, 0x05, 0x46, 0x77, 0x77, 0x77, 0x77, 0x76, 0x45}
    // Values from Osptek initialization, fixes flickering red pixels
    send(dev, ST730X_CMD_GTUPEQH, (uint8_t[]){0xE5, 0xF6, 0x17, 0x77, 0x77, 0x77, 0x77, 0x77, 0x77, 0x71}, 10);
    // LPM gate waveform
    // Default: {0x05, 0x46, 0x77, 0x77, 0x77, 0x77, 0x76, 0x45}
    send(dev, ST730X_CMD_GTUPEQL, (uint8_t[]){0x05, 0x46, 0x77, 0x77, 0x77, 0x77, 0x76, 0x45}, 8);

    // TODO this is documented for ST7305 only
    // send(dev, ST730X_CMD_GTCON, (uint8_t[]){0x32, 0x03, 0x1F}, 3);

    // TODO this is documented for ST7305 only
    // send(dev, ST730X_CMD_PowerModeCTRL, (uint8_t[]){0xC1, 0x41, 0x26}, 3);

    // Enable source EQ (default) (?)
    send(dev, ST730X_CMD_SOUEQ, (uint8_t[]){0x13}, 1);
    // Number of display lines (gates) (LSB is 4 lines, max 480 lines)
    send(dev, ST730X_CMD_GATESET, (uint8_t[]){100}, 1);

    if (wait)
        devic_delay_ms(120);
    send_command(dev, ST730X_CMD_SLPOUT);
    devic_delay_ms(5);

    // Use voltage mode 1, as set in VSHPCTRL/VSLPCTRL/VSHNCTRL/VSLNCTRL
    send(dev, ST730X_CMD_VSHLSEL, (uint8_t[]){0}, 1);

    // RAM addressing order
    // Note: red and cyan colors switch between 0x00 and 0x48 (why?)
    send(dev, ST730X_CMD_MADCTL,
         (uint8_t[]){
             // 0x00 // Top right origin in portrait, MX=0 DO=0
             0x48 // Top left origin in portrait, MX=1 DO=1
             // 0x4C // MX=1 DO=1 GS=1
         },
         1);

    // Data written as 3 bytes for 24 bits
    send(dev, ST730X_CMD_DTFORM, (uint8_t[]){0x11}, 1);
    // Gamma mode: mono
    send(dev, ST730X_CMD_GAMAMS, (uint8_t[]){0x20}, 1);
    // Gate scan and panel layout: 1-Dot inversion, Frame interval, One Line Interlace
    send(dev, ST730X_CMD_PNLSET, (uint8_t[]){0x29}, 1);

    // Disable RAM clear
    send(dev, ST730X_CMD_CLRAM, (uint8_t[]){0x4F}, 1);
    // Enable auto power down (?)
    send(dev, ST730X_CMD_AUTOPWRCTRL, (uint8_t[]){0xFF}, 1);
    send_command(dev, ST730X_CMD_TEOFF);
    send_command(dev, ST730X_CMD_HPM);
    send_command(dev, ST730X_CMD_INVOFF);
    send_command(dev, ST730X_CMD_DISPON);

    deselect(dev);
    return DEVIC_OK;
}

// static void st7305_init(void)
// {
//     // From Osptek sample code
//     send(ST730X_CMD_NVMLOADCTRL, (uint8_t[]){0x13, 0x02}, 2);
//     send(ST730X_CMD_BSTEN, (uint8_t[]){0x01}, 1);
//     send(ST730X_CMD_GCTRL, (uint8_t[]){0x12, 0x0A}, 2);
//     send(ST730X_CMD_VSHPCTRL, (uint8_t[]){0x73, 0x3E, 0x3C, 0x3C}, 4);
//     send(ST730X_CMD_VSLPCTRL, (uint8_t[]){0x00, 0x21, 0x23, 0x23}, 4);
//     send(ST730X_CMD_VSHNCTRL, (uint8_t[]){0x32, 0x5C, 0x5A, 0x5A}, 4);
//     send(ST730X_CMD_VSLNCTRL, (uint8_t[]){0x32, 0x35, 0x37, 0x37}, 4);
//     send(ST730X_CMD_OSCSET, (uint8_t[]){0x80, 0xE9}, 2);
//     send(ST730X_CMD_FRCTRL, (uint8_t[]){0x12}, 1);
//     send(ST730X_CMD_GTUPEQH, (uint8_t[]){0xE5, 0xF6, 0x17, 0x77, 0x77, 0x77, 0x77, 0x77, 0x77, 0x71}, 10);
//     send(ST730X_CMD_GTUPEQL, (uint8_t[]){0x05, 0x46, 0x77, 0x77, 0x77, 0x77, 0x76, 0x45}, 8);
//     send(ST730X_CMD_GTCON, (uint8_t[]){0x32, 0x03, 0x1F}, 3);
//     send(ST730X_CMD_SOUEQ, (uint8_t[]){0x13, 0xB0, 0x64}, 3);
//     send(ST730X_CMD_GATESET, (uint8_t[]){0x64}, 1);
//     send_command(ST730X_CMD_SLPOUT);
//     vTaskDelay(pdMS_TO_TICKS(120));
//     send(ST730X_CMD_VSHLSEL, (uint8_t[]){0x00, 0x36, 0x48}, 3);
//     send(ST730X_CMD_DTFORM, (uint8_t[]){0x11}, 1);
//     send(ST730X_CMD_GAMAMS, (uint8_t[]){0x20}, 1);
//     send(ST730X_CMD_PNLSET, (uint8_t[]){0x29}, 1);
//     send(ST730X_CMD_CASET, (uint8_t[]){0x12, 0x2A}, 2);
//     send(ST730X_CMD_RASET, (uint8_t[]){0x00, 0xC7}, 2);
//     send(ST730X_CMD_TEON, (uint8_t[]){0x00}, 1);
//     send(ST730X_CMD_AUTOPWRCTRL, (uint8_t[]){0xFF}, 1);
//     send_command(ST730X_CMD_HPM);
//     send_command(ST730X_CMD_DISPON);
//     send_command(ST730X_CMD_INVOFF);
//     // st7305_send(ST730X_CMD_CLRAM, (uint8_t){0x4F}, 1);
// }

devic_err_t devic_ydp420_tearing_effect_line(devic_ydp420_t *dev, bool enable)
{
    select(dev);
    if (enable)
        send(dev, ST730X_CMD_TEON, (uint8_t[]){0x00}, 1);
    else
        send_command(dev, ST730X_CMD_TEOFF);
    deselect(dev);
    return DEVIC_OK;
}

void devic_ydp420_set_pixel(uint16_t x, uint16_t y, lcd_color_t color)
{
    if (x >= LCD_WIDTH || y >= LCD_HEIGHT)
        return;

    if (x < fbdx1)
        fbdx1 = x;
    if (x > fbdx2)
        fbdx2 = x;
    if (y < fbdy1)
        fbdy1 = y;
    if (y > fbdy2)
        fbdy2 = y;

    uint32_t offset = (y / 2) * LCD_STRIDE + (x / 2);
    uint8_t bit = 5 - (x % 2) * 4 - (y % 2);
    uint8_t mask = 0b101 << bit;
    fb[offset] = (fb[offset] & ~mask) | (color << bit);
}

void devic_ydp420_fill_rect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, lcd_color_t color)
{
    if (x >= LCD_WIDTH || y >= LCD_HEIGHT || w == 0 || h == 0)
        return;

    if (x + w > LCD_WIDTH)
        w = LCD_WIDTH - x;
    if (y + h > LCD_HEIGHT)
        h = LCD_HEIGHT - y;

    if (x < fbdx1)
        fbdx1 = x;
    if (x + w > fbdx2)
        fbdx2 = x + w - 1;
    if (y < fbdy1)
        fbdy1 = y;
    if (y + h > fbdy2)
        fbdy2 = y + h - 1;

    uint8_t fill = (color << 5) | (color << 4) | (color << 1) | color;
    uint16_t x_end = x + w,
             y_end = y + h,
             x1 = x / 2,
             y1 = y / 2,
             x2 = (x_end + 1) / 2,
             y2 = (y_end + 1) / 2;
    for (uint16_t cy = y1; cy < y2; cy++)
    {
        uint8_t row_mask = 0xFF;
        if (cy == y1 && (y & 1)) // Odd starting Y coordinate -> modify lower pixels
            row_mask &= 0x55;
        if (cy == y2 - 1 && (y_end & 1)) // Odd ending Y coordinate -> modify upper pixels
            row_mask &= 0xAA;

        for (uint16_t cx = x1; cx < x2; cx++)
        {
            uint8_t mask = row_mask;
            if (cx == x1 && (x & 1)) // Odd starting X coordinate -> modify right pixels
                mask &= 0x0F;
            if (cx == x2 - 1 && (x_end & 1)) // Odd ending X coordinate -> modify left pixels
                mask &= 0xF0;

            size_t index = cy * LCD_STRIDE + cx;
            if (mask == 0xFF)
                fb[index] = fill;
            else
                fb[index] = (fb[index] & ~mask) | (fill & mask);
        }
    }
}

devic_err_t devic_ydp420_flush(devic_ydp420_t *dev)
{
    if (fbdx1 == LCD_WIDTH && fbdy1 == LCD_HEIGHT && fbdx2 == 0 && fbdy2 == 0)
        return DEVIC_OK;

    // Align dirty rect to display RAM addresses
    // Each display RAM address stores 3bytes = 6x2pixels
    // 50 column addresses = 150bytes = 300x2pixels
    uint8_t col1 = fbdx1 / 6,
            col2 = fbdx2 / 6,
            row1 = fbdy1 / 2,
            row2 = fbdy2 / 2;

    // Send dirty region only if small enough, otherwise send the full framebuffer
    if ((col2 - col1 + 1) * 3 * (row2 - row1 + 1) < LCD_DIRTY_SIZE)
    {
        size_t i = 0;
        for (size_t r = row1; r < row2 + 1; r++)
            for (size_t c = col1 * 3; c < (col2 + 1) * 3; c++)
                fbd[i++] = fb[r * LCD_STRIDE + c];

        // Column address 0 is at top right in portrait, so we invert column addresses
        select(dev);
        send(dev, ST730X_CMD_CASET, (uint8_t[]){LCD_CA_MAX - col2, LCD_CA_MAX - col1}, 2);
        send(dev, ST730X_CMD_RASET, (uint8_t[]){LCD_RA_MIN + row1, LCD_RA_MIN + row2}, 2);
        send_command(dev, ST730X_CMD_RAMWR);
        send_data(dev, fbd, i);
        deselect(dev);
    }
    else
    {
        select(dev);
        send(dev, ST730X_CMD_CASET, (uint8_t[]){LCD_CA_MIN, LCD_CA_MAX}, 2);
        send(dev, ST730X_CMD_RASET, (uint8_t[]){LCD_RA_MIN, LCD_RA_MAX}, 2);
        send_command(dev, ST730X_CMD_RAMWR);
        send_data(dev, fb, sizeof(fb));
        deselect(dev);
    }

    fbdx1 = LCD_WIDTH;
    fbdy1 = LCD_HEIGHT;
    fbdx2 = 0;
    fbdy2 = 0;
    return DEVIC_OK;
}
