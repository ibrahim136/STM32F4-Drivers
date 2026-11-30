#ifndef DMA_H
#define DMA_H

#include "STD_types.h"

typedef enum
{
    DMA_OK,
    DMA_Busy,
    DMA_InvalidPara,
    DMA_InvalidPtr,
    DMA_InvalidDMA_No,
    DMA_InvalidStream_No,
    DMA_InvalidNumberOfStreams,
    DMA_StreamsDuplicated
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

typedef struct
{
    Stream_No_t Stream_No;
    Channel_No_t Channel_No;
} Stream_cfg_t;

typedef struct
{
    Stream_cfg_t *Streams_cfg[Stream_Count];
} DMA_cfg_t;

DMA_Error_Status_t DMA_Configure(DMA_No_t Copy_enuDMA_NO, DMA_cfg_t *Ref_strDMAcfg);

#endif