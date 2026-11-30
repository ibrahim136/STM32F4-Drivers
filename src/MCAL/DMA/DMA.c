#include "DMA.h"
#include "DMA_priv.h"

DMA_reg_t *DMAS[DMA_Count] = {DMA1_reg, DMA2_reg};

static inline DMA_Error_Status_t check_DMA_NO(DMA_No_t Copy_enuDMA_No)
{
    DMA_Error_Status_t Loc_enuDMA_Error_Status = DMA_OK;
    switch (Copy_enuDMA_No)
    {
    case DMA_1 ... DMA_Count - 1:
        break;
    default:
        Loc_enuDMA_Error_Status = DMA_InvalidDMA_No;
        break;
    }
    return Loc_enuDMA_Error_Status;
}

static inline DMA_Error_Status_t check_StreamNo(Stream_No_t Copy_enuStream_No)
{
    DMA_Error_Status_t Loc_enuDMA_Error_Status = DMA_OK;
    switch (Copy_enuStream_No)
    {
    case Stream_0 ... Stream_Count - 1:
        break;
    default:
        Loc_enuDMA_Error_Status = DMA_InvalidStream_No;
    }
    return Loc_enuDMA_Error_Status;
}

typedef enum
{
    Stream_Not_StreamConfigured,
    Stream_Configured
} Stream_conf_status_t;

static inline DMA_Error_Status_t check_StreamCount(DMA_cfg_t *Ref_strDMAcfg)
{
    DMA_Error_Status_t Loc_enuDMA_Error_Status = DMA_OK;
    Stream_conf_status_t arr[Stream_Count] = {};
    for (u8 i = 0; i < Stream_Count; i++)
    {
        if (Ref_strDMAcfg->Streams_cfg[i] == nullptr) continue;
        Loc_enuDMA_Error_Status = check_StreamNo(Ref_strDMAcfg->Streams_cfg[i]->Stream_No);
        if (Loc_enuDMA_Error_Status != DMA_OK)
        {
            break;
        }
        else if (arr[Ref_strDMAcfg->Streams_cfg[i]->Stream_No] == Stream_Configured)
        {
            Loc_enuDMA_Error_Status = DMA_StreamsDuplicated;
            break;
        }
        arr[Ref_strDMAcfg->Streams_cfg[i]->Stream_No] = Stream_Configured;
    }
    return Loc_enuDMA_Error_Status;
}

static inline DMA_Error_Status_t check_DMA_cfg(DMA_cfg_t *Ref_strDMAcfg)
{
    DMA_Error_Status_t Loc_enuDMA_Error_Status = check_StreamCount(Ref_strDMAcfg);
    if (Loc_enuDMA_Error_Status == DMA_OK)
    {
    }
    if (Loc_enuDMA_Error_Status == DMA_OK)
    {
    }
    return Loc_enuDMA_Error_Status;
}

static inline DMA_Error_Status_t Configure_Streams(DMA_No_t Copy_enuDMA_No, DMA_cfg_t *Ref_strDMAcfg)
{
    DMA_Error_Status_t Loc_enuDMA_Error_Status = DMA_OK;
    u8 i = 0;
    for (u8 i=0;i<Stream_Count;i++)
    {
        if (Ref_strDMAcfg->Streams_cfg[i] == nullptr) continue;
        Clear_Bit(DMAS[Copy_enuDMA_No]->DMA_Streams[Ref_strDMAcfg->Streams_cfg[i]->Stream_No].SxCR, SxCR_EN);
        if (Get_bit(DMAS[Copy_enuDMA_No]->DMA_Streams[Ref_strDMAcfg->Streams_cfg[i]->Stream_No].SxCR, SxCR_EN))
        {
            Loc_enuDMA_Error_Status = DMA_Busy;
        }
    }
    return Loc_enuDMA_Error_Status;
}

DMA_Error_Status_t DMA_Configure(DMA_No_t Copy_enuDMA_No, DMA_cfg_t *Ref_strDMAcfg)
{
    DMA_Error_Status_t Loc_enuDMA_Error_Status = check_DMA_NO(Copy_enuDMA_No);
    if (Loc_enuDMA_Error_Status == DMA_OK)
    {
        if (Ref_strDMAcfg == nullptr) Loc_enuDMA_Error_Status = DMA_InvalidPtr;
    }
    if (Loc_enuDMA_Error_Status == DMA_OK)
    {
        Loc_enuDMA_Error_Status = check_DMA_cfg(Ref_strDMAcfg);
    }
    if (Loc_enuDMA_Error_Status == DMA_OK)
    {
        Loc_enuDMA_Error_Status = Configure_Streams(Copy_enuDMA_No, Ref_strDMAcfg);
    }
    if (Loc_enuDMA_Error_Status == DMA_OK)
    {
    }

    return Loc_enuDMA_Error_Status;
}
