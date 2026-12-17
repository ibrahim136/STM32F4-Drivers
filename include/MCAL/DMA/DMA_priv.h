#ifndef DMA_Priv_H
#define DMA_Priv_H
#include "STD_types.h"
#include "Bit_math.h"

typedef struct
{
    volatile u32 SxCR;
    volatile u32 SxNDTR;
    volatile u32 SxPAR;
    volatile u32 SxM0AR;
    volatile u32 SxM1AR;
    volatile u32 SxFCR;
}Stream_t;


typedef struct {
    volatile u32 DMA_LISR;
    volatile u32 DMA_HISR;
    volatile u32 DMA_LIFCR;
    volatile u32 DMA_HIFCR;
    volatile Stream_t DMA_Streams[8];

}DMA_reg_t;

#define DMA1_BASE ((volatile u32*) 0x40026000)
#define DMA2_BASE ((volatile u32*) 0x40026400)

#define DMA1_reg ((volatile DMA_reg_t*)DMA1_BASE)
#define DMA2_reg ((volatile DMA_reg_t*)DMA2_BASE)

//DMA_SxCR bits
#define SxCR_EN 0


//IFCR Mask for stream
#define DMA_Stream_IFCR_Mask (0x3D)


//DMA_SxCR bits
#define DMA_SxCR_CHSEL (25)
#define DMA_SxCR_TCIE (4)
#define DMA_SxCR_DIR (6)
#define DMA_SxCR_PFCTRL (5)
#define DMA_SxCR_PINC (9)
#define DMA_SxCR_MINC (10)
#define DMA_SxCR_PSIZE (11)
#define DMA_SxCR_MSIZE (13)
#define DMA_SxCR_PL (16)
#define DMA_SxCR_CIRC (8)

//DMA_SxCR MASK
#define SxCR_MASK (0xFEFFFFEUL)
#define DMA_SxCR_DIR_MASK (0x3UL << DMA_SxCR_DIR)

#define FULL_16 (0xFFFFUL)

#endif