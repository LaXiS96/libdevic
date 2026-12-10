#include <libdevic/port/stm32f4.h>
#include <libopencm3/stm32/adc.h>
#include <libopencm3/stm32/can.h>
#include <libopencm3/stm32/dma.h>
#include <libopencm3/stm32/gpio.h>
#include <libopencm3/stm32/i2c.h>
#include <libopencm3/stm32/rcc.h>
#include <libopencm3/stm32/spi.h>
#include <libopencm3/stm32/timer.h>
#include <libopencm3/stm32/usart.h>

// TODO this sucks but what's the alternative?

void devic_periph_enable(uint32_t periph)
{
    enum rcc_periph_clken clken = 0;
    // clang-format off
    switch (periph)
    {
    case GPIOA: clken = RCC_GPIOA; break;
    case GPIOB: clken = RCC_GPIOB; break;
    case GPIOC: clken = RCC_GPIOC; break;
    case GPIOD: clken = RCC_GPIOD; break;
    case GPIOE: clken = RCC_GPIOE; break;
    case GPIOF: clken = RCC_GPIOF; break;
    case GPIOG: clken = RCC_GPIOG; break;
    case GPIOH: clken = RCC_GPIOH; break;
    case GPIOI: clken = RCC_GPIOI; break;
    case GPIOJ: clken = RCC_GPIOJ; break;
    case GPIOK: clken = RCC_GPIOK; break;
    // case CRC: clken = RCC_CRC; break;
    // case BKPSRAM: clken = RCC_BKPSRAM; break;
    // case CCMDATARAM: clken = RCC_CCMDATARAM; break;
    case DMA1: clken = RCC_DMA1; break;
    case DMA2: clken = RCC_DMA2; break;
    // case DMA2D: clken = RCC_DMA2D; break;
    // case ETHMAC: clken = RCC_ETHMAC; break;
    // case ETHMACTX: clken = RCC_ETHMACTX; break;
    // case ETHMACRX: clken = RCC_ETHMACRX; break;
    // case ETHMACPTP: clken = RCC_ETHMACPTP; break;
    // case OTGHS: clken = RCC_OTGHS; break;
    // case OTGHSULPI: clken = RCC_OTGHSULPI; break;
    // case DCMI: clken = RCC_DCMI; break;
    // case CRYP: clken = RCC_CRYP; break;
    // case HASH: clken = RCC_HASH; break;
    // case RNG: clken = RCC_RNG; break;
    // case OTGFS: clken = RCC_OTGFS; break;
    // case FSMC: clken = RCC_FSMC; break;
    // case FMC: clken = RCC_FMC; break;
    // case QUADSPI: clken = RCC_QUADSPI; break;
    case TIM2: clken = RCC_TIM2; break;
    case TIM3: clken = RCC_TIM3; break;
    case TIM4: clken = RCC_TIM4; break;
    case TIM5: clken = RCC_TIM5; break;
    case TIM6: clken = RCC_TIM6; break;
    case TIM7: clken = RCC_TIM7; break;
    case TIM12: clken = RCC_TIM12; break;
    case TIM13: clken = RCC_TIM13; break;
    case TIM14: clken = RCC_TIM14; break;
    // case WWDG: clken = RCC_WWDG; break;
    case SPI2: clken = RCC_SPI2; break;
    case SPI3: clken = RCC_SPI3; break;
    case USART2: clken = RCC_USART2; break;
    case USART3: clken = RCC_USART3; break;
    case UART4: clken = RCC_UART4; break;
    case UART5: clken = RCC_UART5; break;
    case I2C1: clken = RCC_I2C1; break;
    case I2C2: clken = RCC_I2C2; break;
    case I2C3: clken = RCC_I2C3; break;
    case CAN1: clken = RCC_CAN1; break;
    case CAN2: clken = RCC_CAN2; break;
    // case PWR: clken = RCC_PWR; break;
    // case DAC: clken = RCC_DAC; break;
    case UART7: clken = RCC_UART7; break;
    case UART8: clken = RCC_UART8; break;
    case TIM1: clken = RCC_TIM1; break;
    case TIM8: clken = RCC_TIM8; break;
    case USART1: clken = RCC_USART1; break;
    case USART6: clken = RCC_USART6; break;
    case ADC1: clken = RCC_ADC1; break;
    case ADC2: clken = RCC_ADC2; break;
    case ADC3: clken = RCC_ADC3; break;
    // case SDIO: clken = RCC_SDIO; break;
    case SPI1: clken = RCC_SPI1; break;
    case SPI4: clken = RCC_SPI4; break;
    // case SYSCFG: clken = RCC_SYSCFG; break;
    case TIM9: clken = RCC_TIM9; break;
    case TIM10: clken = RCC_TIM10; break;
    case TIM11: clken = RCC_TIM11; break;
    case SPI5: clken = RCC_SPI5; break;
    case SPI6: clken = RCC_SPI6; break;
    // case SAI1EN: clken = RCC_SAI1EN; break;
    // case LTDC: clken = RCC_LTDC; break;
    // case DSI: clken = RCC_DSI; break;
    // case RTC: clken = RCC_RTC; break;
    default:
        // TODO should error out somehow
    }
    // clang-format on
    rcc_periph_clock_enable(clken);
}

void devic_periph_reset(uint32_t periph)
{
    enum rcc_periph_rst rst = 0;
    // clang-format off
    switch (periph)
    {
    case GPIOA: rst = RST_GPIOA; break;
    case GPIOB: rst = RST_GPIOB; break;
    case GPIOC: rst = RST_GPIOC; break;
    case GPIOD: rst = RST_GPIOD; break;
    case GPIOE: rst = RST_GPIOE; break;
    case GPIOF: rst = RST_GPIOF; break;
    case GPIOG: rst = RST_GPIOG; break;
    case GPIOH: rst = RST_GPIOH; break;
    case GPIOI: rst = RST_GPIOI; break;
    case GPIOJ: rst = RST_GPIOJ; break;
    case GPIOK: rst = RST_GPIOK; break;
    // case CRC: rst = RST_CRC; break;
    case DMA1: rst = RST_DMA1; break;
    case DMA2: rst = RST_DMA2; break;
    // case DMA2D: rst = RST_DMA2D; break;
    // case ETHMAC: rst = RST_ETHMAC; break;
    // case OTGHS: rst = RST_OTGHS; break;
    // case DCMI: rst = RST_DCMI; break;
    // case CRYP: rst = RST_CRYP; break;
    // case HASH: rst = RST_HASH; break;
    // case RNG: rst = RST_RNG; break;
    // case OTGFS: rst = RST_OTGFS; break;
    // case QSPI: rst = RST_QSPI; break;
    // case FSMC: rst = RST_FSMC; break;
    // case FMC: rst = RST_FMC; break;
    case TIM2: rst = RST_TIM2; break;
    case TIM3: rst = RST_TIM3; break;
    case TIM4: rst = RST_TIM4; break;
    case TIM5: rst = RST_TIM5; break;
    case TIM6: rst = RST_TIM6; break;
    case TIM7: rst = RST_TIM7; break;
    case TIM12: rst = RST_TIM12; break;
    case TIM13: rst = RST_TIM13; break;
    case TIM14: rst = RST_TIM14; break;
    // case WWDG: rst = RST_WWDG; break;
    case SPI2: rst = RST_SPI2; break;
    case SPI3: rst = RST_SPI3; break;
    case USART2: rst = RST_USART2; break;
    case USART3: rst = RST_USART3; break;
    case UART4: rst = RST_UART4; break;
    case UART5: rst = RST_UART5; break;
    case I2C1: rst = RST_I2C1; break;
    case I2C2: rst = RST_I2C2; break;
    case I2C3: rst = RST_I2C3; break;
    case CAN1: rst = RST_CAN1; break;
    case CAN2: rst = RST_CAN2; break;
    // case PWR: rst = RST_PWR; break;
    // case DAC: rst = RST_DAC; break;
    case UART7: rst = RST_UART7; break;
    case UART8: rst = RST_UART8; break;
    case TIM1: rst = RST_TIM1; break;
    case TIM8: rst = RST_TIM8; break;
    case USART1: rst = RST_USART1; break;
    case USART6: rst = RST_USART6; break;
    // case ADC: rst = RST_ADC; break;
    // case SDIO: rst = RST_SDIO; break;
    case SPI1: rst = RST_SPI1; break;
    case SPI4: rst = RST_SPI4; break;
    // case SYSCFG: rst = RST_SYSCFG; break;
    case TIM9: rst = RST_TIM9; break;
    case TIM10: rst = RST_TIM10; break;
    case TIM11: rst = RST_TIM11; break;
    case SPI5: rst = RST_SPI5; break;
    case SPI6: rst = RST_SPI6; break;
    // case SAI1RST: rst = RST_SAI1RST; break;
    // case LTDC: rst = RST_LTDC; break;
    // case DSI: rst = RST_DSI; break;
    // case BDCR: rst = RST_BDCR; break;
    default:
        // TODO error
    }
    // clang-format on
    rcc_periph_reset_pulse(rst);
}
