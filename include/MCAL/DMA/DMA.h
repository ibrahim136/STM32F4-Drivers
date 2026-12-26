#ifndef DMA_H
#define DMA_H

#include "STD_types.h"

typedef enum
{
    DMA_OK,
    DMA_Stream_Busy,
    DMA_InvalidPara,
    DMA_InvalidPtr,
    DMA_InvalidDMA_No,
    DMA_InvalidStream_No,
    DMA_InvalidChannel_No,
    DMA_InvalidNumberOfStreams,
    DMA_InvalidCIRC,
    DMA_StreamsDuplicated,
    DMA_MemToMemUnavailable,
    DMA_MemToMemIsDMA_PFCTRL,
    
} DMA_Error_Status_t;

typedef enum
{
    DMA_1,
    DMA_2,
    DMA_Count
} DMA_No_t;

typedef enum
{
    Stream_0,
    Stream_1,
    Stream_2,
    Stream_3,
    Stream_4,
    Stream_5,
    Stream_6,
    Stream_7,
    Stream_Count
} Stream_No_t;

typedef enum
{
    DMA_Channel_0,
    DMA_Channel_1,
    DMA_Channel_2,
    DMA_Channel_3,
    DMA_Channel_4,
    DMA_Channel_5,
    DMA_Channel_6,
    DMA_Channel_7,
    DMA_Channel_Count
} DMA_Channel_No_t;

typedef enum
{
    Transfer_complete_interrupt_disable,
    Transfer_complete_interrupt_enable
} TCIE_t;

typedef enum
{
    Peripheral_to_memory,
    Memory_to_peripheral,
    Memory_to_memory
} DIR_t;

typedef enum
{
    DMA,
    peripheral
} PFCTRL_t;

typedef enum
{
    Prepheral_fixed,
    Prepheral_incremental
} PINC_t;

typedef enum
{
    Memory_fixed,
    Memory_incremental
} MINC_t;

typedef enum
{
    P_Byte,
    P_Half_word,
    P_Word
} PSIZE_t;

typedef enum
{
    M_Byte,
    M_Half_word,
    M_Word
} MSIZE_t;

typedef enum
{
    Low,
    Medium,
    High,
    Very_high
} PL_t;

typedef enum{
    CIRC_Disable,
    CIRC_Enable
}CIRC_t;

typedef struct
{
    Stream_No_t Stream_No;
    DMA_Channel_No_t Channel_No;
    TCIE_t TCIE;
    DIR_t DIR;
    PFCTRL_t PFCTRL;
    PINC_t PINC;
    MINC_t MINC;
    PSIZE_t PSIZE;
    MSIZE_t MSIZE;
    PL_t PL;
    CIRC_t CIRC;
} Stream_cfg_t;

typedef struct
{
    Stream_cfg_t *Streams_cfg[Stream_Count];
} DMA_cfg_t;



DMA_Error_Status_t DMA_Configure(DMA_No_t Copy_enuDMA_NO, DMA_cfg_t *Ref_strDMAcfg);

DMA_Error_Status_t DMA_Enable(DMA_No_t Copy_enuDMA_NO, Stream_No_t Copy_enuStreamNo);
DMA_Error_Status_t DMA_Disable(DMA_No_t Copy_enuDMA_NO, Stream_No_t Copy_enuStreamNo);

DMA_Error_Status_t DMA_SefCbf(DMA_No_t Copy_enuDMA_NO, Stream_No_t Copy_enuStreamNo,ptr2fun Copy_pfCbf);

DMA_Error_Status_t DMA_MemCpy(DMA_No_t Copy_enuDMA_NO, Stream_No_t Copy_enuStreamNo,u32 * Ref_u32Des,u32 * Ref_u32Src,u16 Copy_u16Size);

#endif