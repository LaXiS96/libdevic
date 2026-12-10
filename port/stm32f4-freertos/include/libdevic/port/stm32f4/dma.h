#pragma once

struct devic_dma_config
{
    /** `DMA*` */
    uint32_t dma;
    /** `DMA_STREAM*` */
    uint8_t stream;
    /** `DMA_SxCR_CHSEL_*` */
    uint32_t channel;
    /** `DMA_SxCR_PL_*` */
    uint32_t priority;
    /** `NVIC_DMA*_STREAM*_IRQ` */
    uint8_t irq;
    /** Priority value (eg. `5 << 4`) */
    uint8_t irq_priority;
};
