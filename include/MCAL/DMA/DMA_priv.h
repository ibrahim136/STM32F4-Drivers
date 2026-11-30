#ifndef DMA_Priv_H
#define DMA_Priv_H
#include "STD_types.h"
#include "Bit_math.h"

typedef struct
{
    u32 SxCR;
    u32 SxNDTR;
    u32 SxPAR;
    u32 SxM0AR;
    u32 SxM1AR;
    u32 SxFCR;
}Stream_t;


typedef struct {
    u32 DMA_LISR;
    u32 DMA_HIFSR;
    u32 DMA_LIFCR;
    u32 DMA_HIFCR;
    Stream_t DMA_Streams[8];

}DMA_reg_t;

#define DMA1_BASE ((volatile u32*) 0x40026000)
#define DMA2_BASE ((volatile u32*) 0x40026400)

#define DMA1_reg ((volatile DMA_reg_t*)DMA1_BASE)
#define DMA2_reg ((volatile DMA_reg_t*)DMA2_BASE)

//DMA_SxCR bits
#define SxCR_EN 0


#endif