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
    Channel_0,
    Channel_1,
    Channel_2,
    Channel_3,
    Channel_4,
    Channel_5,
    Channel_6,
    Channel_7,
    Channel_Count
} Channel_No_t;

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
    Channel_No_t Channel_No;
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

typedef void (*DMA_Cbf_t)(void);

DMA_Error_Status_t DMA_Configure(DMA_No_t Copy_enuDMA_NO, DMA_cfg_t *Ref_strDMAcfg);

DMA_Error_Status_t DMA_Enable(DMA_No_t Copy_enuDMA_NO, Stream_No_t Copy_enuStreamNo);
DMA_Error_Status_t DMA_Disable(DMA_No_t Copy_enuDMA_NO, Stream_No_t Copy_enuStreamNo);

DMA_Error_Status_t DMA_SefCbf(DMA_No_t Copy_enuDMA_NO, Stream_No_t Copy_enuStreamNo,DMA_Cbf_t Copy_pfCbf);

DMA_Error_Status_t DMA_MemCpy(DMA_No_t Copy_enuDMA_NO, Stream_No_t Copy_enuStreamNo,u32 * Ref_u32Des,u32 * Ref_u32Src,u16 Copy_u16Size);

#endif