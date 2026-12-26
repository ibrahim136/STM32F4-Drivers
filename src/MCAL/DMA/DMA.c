#include "DMA.h"
#include "DMA_priv.h"

static volatile DMA_reg_t *DMAS[DMA_Count] = {DMA1_reg, DMA2_reg};

static volatile ptr2fun DMA_Cbf[DMA_Count][Stream_Count] = {{nullptr}};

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

static inline DMA_Error_Status_t check_ChannelNo(DMA_Channel_No_t Copy_enuChannel_No)
{
    DMA_Error_Status_t Loc_enuDMA_Error_Status = DMA_OK;
    switch (Copy_enuChannel_No)
    {
    case DMA_Channel_0 ... DMA_Channel_Count - 1:
        break;
    default:
        Loc_enuDMA_Error_Status = DMA_InvalidChannel_No;
    }
    return Loc_enuDMA_Error_Status;
}

static inline DMA_Error_Status_t check_CIRC(CIRC_t Copy_enuCIRC)
{
    DMA_Error_Status_t Loc_enuDMA_Error_Status = DMA_OK;
    switch (Copy_enuCIRC)
    {
    case CIRC_Disable ... CIRC_Enable:
        break;
    default:
        Loc_enuDMA_Error_Status = DMA_InvalidCIRC;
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
    Stream_conf_status_t arr[Stream_Count] = {Stream_Not_StreamConfigured};
    for (u8 i = 0; i < Stream_Count; i++)
    {
        if (Ref_strDMAcfg->Streams_cfg[i] == nullptr)
            continue;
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
        Loc_enuDMA_Error_Status = check_CIRC(Ref_strDMAcfg->Streams_cfg[i]->CIRC);
        if (Loc_enuDMA_Error_Status != DMA_OK)
        {
            break;
        }
        arr[Ref_strDMAcfg->Streams_cfg[i]->Stream_No] = Stream_Configured;
    }
    return Loc_enuDMA_Error_Status;
}

static inline DMA_Error_Status_t check_DMA_cfg(DMA_No_t Copy_enuDMA_No, DMA_cfg_t *Ref_strDMAcfg)
{
    DMA_Error_Status_t Loc_enuDMA_Error_Status = check_StreamCount(Ref_strDMAcfg);
    if (Loc_enuDMA_Error_Status == DMA_OK)
    {
        for (u8 i = 0; i < Stream_Count; i++)
        {
            if (Ref_strDMAcfg->Streams_cfg[i] == nullptr)
                continue;
            Loc_enuDMA_Error_Status = check_ChannelNo(Ref_strDMAcfg->Streams_cfg[i]->Channel_No);
            if (Loc_enuDMA_Error_Status != DMA_OK)
                break;
        }
    }
    if (Loc_enuDMA_Error_Status == DMA_OK)
    {
        if (Copy_enuDMA_No == DMA_1)
        {
            for (u8 i = 0; i < Stream_Count; i++)
            {
                if (Ref_strDMAcfg->Streams_cfg[i] == nullptr)
                    continue;
                if (Ref_strDMAcfg->Streams_cfg[i]->DIR == Memory_to_memory)
                {
                    Loc_enuDMA_Error_Status = DMA_MemToMemUnavailable;
                    break;
                }
            }
        }
        for (u8 i = 0; i < Stream_Count; i++)
        {
            if (Ref_strDMAcfg->Streams_cfg[i] == nullptr)
                continue;
            if (Ref_strDMAcfg->Streams_cfg[i]->DIR == Memory_to_memory && Ref_strDMAcfg->Streams_cfg[i]->PFCTRL == peripheral)
            {
                Loc_enuDMA_Error_Status = DMA_MemToMemIsDMA_PFCTRL;
                break;
            }
        }
    }
    return Loc_enuDMA_Error_Status;
}

static inline DMA_Error_Status_t Configure_Streams(DMA_No_t Copy_enuDMA_No, DMA_cfg_t *Ref_strDMAcfg)
{
    DMA_Error_Status_t Loc_enuDMA_Error_Status = DMA_OK;
    for (u8 i = 0; i < Stream_Count; i++)
    {
        if (Ref_strDMAcfg->Streams_cfg[i] == nullptr)
            continue;
        Clear_Bit(DMAS[Copy_enuDMA_No]->DMA_Streams[Ref_strDMAcfg->Streams_cfg[i]->Stream_No].SxCR, SxCR_EN);
        if (Get_bit(DMAS[Copy_enuDMA_No]->DMA_Streams[Ref_strDMAcfg->Streams_cfg[i]->Stream_No].SxCR, SxCR_EN))
        {
            Loc_enuDMA_Error_Status = DMA_Stream_Busy;
            break;
        }
    }
    if (Loc_enuDMA_Error_Status == DMA_OK)
    {
        for (u8 i = 0; i < Stream_Count; i++)
        {
            if (Ref_strDMAcfg->Streams_cfg[i] == nullptr)
                continue;
            Clear_Mask(DMAS[Copy_enuDMA_No]->DMA_Streams[Ref_strDMAcfg->Streams_cfg[i]->Stream_No].SxCR, SxCR_MASK);
            u32 Loc_SxCR = 0;
            Set_Mask(Loc_SxCR, Masking_Value(Ref_strDMAcfg->Streams_cfg[i]->Channel_No, DMA_SxCR_CHSEL));
            Set_Mask(Loc_SxCR, Masking_Value(Ref_strDMAcfg->Streams_cfg[i]->TCIE, DMA_SxCR_TCIE));
            Set_Mask(Loc_SxCR, Masking_Value(Ref_strDMAcfg->Streams_cfg[i]->DIR, DMA_SxCR_DIR));
            Set_Mask(Loc_SxCR, Masking_Value(Ref_strDMAcfg->Streams_cfg[i]->PFCTRL, DMA_SxCR_PFCTRL));
            Set_Mask(Loc_SxCR, Masking_Value(Ref_strDMAcfg->Streams_cfg[i]->PINC, DMA_SxCR_PINC));
            Set_Mask(Loc_SxCR, Masking_Value(Ref_strDMAcfg->Streams_cfg[i]->MINC, DMA_SxCR_MINC));
            Set_Mask(Loc_SxCR, Masking_Value(Ref_strDMAcfg->Streams_cfg[i]->PSIZE, DMA_SxCR_PSIZE));
            Set_Mask(Loc_SxCR, Masking_Value(Ref_strDMAcfg->Streams_cfg[i]->MSIZE, DMA_SxCR_MSIZE));
            Set_Mask(Loc_SxCR, Masking_Value(Ref_strDMAcfg->Streams_cfg[i]->PL, DMA_SxCR_PL));
            Set_Mask(Loc_SxCR, Masking_Value(Ref_strDMAcfg->Streams_cfg[i]->CIRC, DMA_SxCR_CIRC));

            Set_Mask(DMAS[Copy_enuDMA_No]->DMA_Streams[Ref_strDMAcfg->Streams_cfg[i]->Stream_No].SxCR, Loc_SxCR);
        }
    }
    return Loc_enuDMA_Error_Status;
}

static inline void Clear_Stream_Interrupt_Flags(DMA_No_t Copy_enuDMA_No, Stream_No_t Copy_enuStreamNo)
{
    switch (Copy_enuStreamNo)
    {
    case Stream_0 ... Stream_1:
        Set_Mask(DMAS[Copy_enuDMA_No]->DMA_LIFCR, Shift_Left(DMA_Stream_IFCR_Mask, Copy_enuStreamNo * 6));
        break;
    case Stream_2 ... Stream_3:
        Set_Mask(DMAS[Copy_enuDMA_No]->DMA_LIFCR, Shift_Left(DMA_Stream_IFCR_Mask, (Copy_enuStreamNo - 2) * 6 + 16));
        break;
    case Stream_4 ... Stream_5:
        Set_Mask(DMAS[Copy_enuDMA_No]->DMA_HIFCR, Shift_Left(DMA_Stream_IFCR_Mask, (Copy_enuStreamNo - 4) * 6));
        break;
    case Stream_6 ... Stream_7:
        Set_Mask(DMAS[Copy_enuDMA_No]->DMA_HIFCR, Shift_Left(DMA_Stream_IFCR_Mask, (Copy_enuStreamNo - 6) * 6 + 16));
        break;
    }
}

static inline void Clear_Interrupt_Flags(DMA_No_t Copy_enuDMA_No, DMA_cfg_t *Ref_strDMAcfg)
{
    for (u8 i = 0; i < Stream_Count; i++)
    {
        if (Ref_strDMAcfg->Streams_cfg[i] == nullptr)
            continue;
        Clear_Stream_Interrupt_Flags(Copy_enuDMA_No, Ref_strDMAcfg->Streams_cfg[i]->Stream_No);
    }
}

DMA_Error_Status_t DMA_Configure(DMA_No_t Copy_enuDMA_No, DMA_cfg_t *Ref_strDMAcfg)
{
    DMA_Error_Status_t Loc_enuDMA_Error_Status = check_DMA_NO(Copy_enuDMA_No);
    if (Loc_enuDMA_Error_Status == DMA_OK)
    {
        if (Ref_strDMAcfg == nullptr)
            Loc_enuDMA_Error_Status = DMA_InvalidPtr;
    }
    if (Loc_enuDMA_Error_Status == DMA_OK)
    {
        Loc_enuDMA_Error_Status = check_DMA_cfg(Copy_enuDMA_No, Ref_strDMAcfg);
    }
    if (Loc_enuDMA_Error_Status == DMA_OK)
    {
        Loc_enuDMA_Error_Status = Configure_Streams(Copy_enuDMA_No, Ref_strDMAcfg);
    }
    if (Loc_enuDMA_Error_Status == DMA_OK)
    {
        Clear_Interrupt_Flags(Copy_enuDMA_No, Ref_strDMAcfg);
    }

    return Loc_enuDMA_Error_Status;
}

DMA_Error_Status_t DMA_Disable(DMA_No_t Copy_enuDMA_No, Stream_No_t Copy_enuStreamNo)
{
    DMA_Error_Status_t Loc_enuDMA_Error_Status = check_DMA_NO(Copy_enuDMA_No);
    if (Loc_enuDMA_Error_Status == DMA_OK)
    {
        Loc_enuDMA_Error_Status = check_StreamNo(Copy_enuStreamNo);
    }
    if (Loc_enuDMA_Error_Status == DMA_OK)
        Clear_Bit(DMAS[Copy_enuDMA_No]->DMA_Streams[Copy_enuStreamNo].SxCR, SxCR_EN);

    if (Loc_enuDMA_Error_Status == DMA_OK && Get_bit(DMAS[Copy_enuDMA_No]->DMA_Streams[Copy_enuStreamNo].SxCR, SxCR_EN))
    {
        Loc_enuDMA_Error_Status = DMA_Stream_Busy;
    }
    return Loc_enuDMA_Error_Status;
}

DMA_Error_Status_t DMA_Enable(DMA_No_t Copy_enuDMA_No, Stream_No_t Copy_enuStreamNo)
{
    DMA_Error_Status_t Loc_enuDMA_Error_Status = check_DMA_NO(Copy_enuDMA_No);
    if (Loc_enuDMA_Error_Status == DMA_OK)
    {
        Loc_enuDMA_Error_Status = check_StreamNo(Copy_enuStreamNo);
    }
    if (Loc_enuDMA_Error_Status == DMA_OK && Get_bit(DMAS[Copy_enuDMA_No]->DMA_Streams[Copy_enuStreamNo].SxCR, SxCR_EN))
    {
        Loc_enuDMA_Error_Status = DMA_Stream_Busy;
    }
    if (Loc_enuDMA_Error_Status == DMA_OK)
    {
        Clear_Stream_Interrupt_Flags(Copy_enuDMA_No, Copy_enuStreamNo);

        Set_Bit(DMAS[Copy_enuDMA_No]->DMA_Streams[Copy_enuStreamNo].SxCR, SxCR_EN);
    }
    return Loc_enuDMA_Error_Status;
}

DMA_Error_Status_t DMA_SefCbf(DMA_No_t Copy_enuDMA_No, Stream_No_t Copy_enuStreamNo, ptr2fun Copy_pfCbf)
{
    DMA_Error_Status_t Loc_enuDMA_Error_Status = check_DMA_NO(Copy_enuDMA_No);
    if (Loc_enuDMA_Error_Status == DMA_OK)
    {
        Loc_enuDMA_Error_Status = check_StreamNo(Copy_enuStreamNo);
    }
    if (Loc_enuDMA_Error_Status == DMA_OK && Copy_pfCbf == nullptr)
    {
        Loc_enuDMA_Error_Status = DMA_InvalidPtr;
    }
    if (Loc_enuDMA_Error_Status == DMA_OK)
    {
        DMA_Cbf[Copy_enuDMA_No][Copy_enuStreamNo] = Copy_pfCbf;
    }
    return Loc_enuDMA_Error_Status;
}

DMA_Error_Status_t DMA_MemCpy(DMA_No_t Copy_enuDMA_No, Stream_No_t Copy_enuStreamNo, u32 *Ref_u32Des, u32 *Ref_u32Src, u16 Copy_u16Size)
{
    DMA_Error_Status_t Loc_enuDMA_Error_Status = check_DMA_NO(Copy_enuDMA_No);
    if (Loc_enuDMA_Error_Status == DMA_OK)
    {
        Loc_enuDMA_Error_Status = check_StreamNo(Copy_enuStreamNo);
    }
    if (Loc_enuDMA_Error_Status == DMA_OK && Get_bit(DMAS[Copy_enuDMA_No]->DMA_Streams[Copy_enuStreamNo].SxCR, SxCR_EN))
    {
        Loc_enuDMA_Error_Status = DMA_Stream_Busy;
    }
    if (Loc_enuDMA_Error_Status == DMA_OK && (Ref_u32Des == nullptr || Ref_u32Src == nullptr))
    {
        Loc_enuDMA_Error_Status = DMA_InvalidPtr;
    }
    if (Loc_enuDMA_Error_Status == DMA_OK)
    {
        Clear_Mask(DMAS[Copy_enuDMA_No]->DMA_Streams[Copy_enuStreamNo].SxNDTR, FULL_16);
        Set_Mask(DMAS[Copy_enuDMA_No]->DMA_Streams[Copy_enuStreamNo].SxNDTR, Copy_u16Size);
        switch (Get_Mask_Value(Get_Mask(DMAS[Copy_enuDMA_No]->DMA_Streams[Copy_enuStreamNo].SxCR, DMA_SxCR_DIR_MASK), DMA_SxCR_DIR))
        {
        case Peripheral_to_memory:
            DMAS[Copy_enuDMA_No]->DMA_Streams[Copy_enuStreamNo].SxPAR = (u32)Ref_u32Src;
            DMAS[Copy_enuDMA_No]->DMA_Streams[Copy_enuStreamNo].SxM0AR = (u32)Ref_u32Des;
            break;
        case Memory_to_peripheral:
            DMAS[Copy_enuDMA_No]->DMA_Streams[Copy_enuStreamNo].SxPAR = (u32)Ref_u32Des;
            DMAS[Copy_enuDMA_No]->DMA_Streams[Copy_enuStreamNo].SxM0AR = (u32)Ref_u32Src;
            break;
        default:
            DMAS[Copy_enuDMA_No]->DMA_Streams[Copy_enuStreamNo].SxPAR = (u32)Ref_u32Src;
            DMAS[Copy_enuDMA_No]->DMA_Streams[Copy_enuStreamNo].SxM0AR = (u32)Ref_u32Des;
            break;
        }
    }
    return Loc_enuDMA_Error_Status;
}

static inline u8 DMA_Stream_Read_TCIF(DMA_No_t Copy_enuDMA_No, Stream_No_t Copy_enuStreamNo)
{
    u8 Loc_u8ReturnStatus = 0;
    switch (Copy_enuStreamNo)
    {
    case Stream_0 ... Stream_1:
        Loc_u8ReturnStatus = Get_bit(DMAS[Copy_enuDMA_No]->DMA_LISR, (Copy_enuStreamNo * 6) + 5);
        break;
    case Stream_2 ... Stream_3:
        Loc_u8ReturnStatus = Get_bit(DMAS[Copy_enuDMA_No]->DMA_LISR, (Copy_enuStreamNo - 2) * 6 + 16 + 5);
        break;
    case Stream_4 ... Stream_5:
        Loc_u8ReturnStatus = Get_bit(DMAS[Copy_enuDMA_No]->DMA_HISR, (Copy_enuStreamNo - 4) * 6 + 5);
        break;
    case Stream_6 ... Stream_7:
        Loc_u8ReturnStatus = Get_bit(DMAS[Copy_enuDMA_No]->DMA_HISR, (Copy_enuStreamNo - 6) * 6 + 16 + 5);
        break;
    }
    return Loc_u8ReturnStatus;
}

static inline void DMA_HANDLER(DMA_No_t Copy_enuDMA_No, Stream_No_t Copy_enuStreamNo)
{
    if (DMA_Cbf[Copy_enuDMA_No][Copy_enuStreamNo] != nullptr && DMA_Stream_Read_TCIF(Copy_enuDMA_No, Copy_enuStreamNo))
    {
        Clear_Stream_Interrupt_Flags(Copy_enuDMA_No, Copy_enuStreamNo);
        DMA_Cbf[Copy_enuDMA_No][Copy_enuStreamNo]();
    }
    else
    {
        Clear_Stream_Interrupt_Flags(Copy_enuDMA_No, Copy_enuStreamNo);
    }
}

void DMA1_Stream0_IRQHandler(void)
{
    DMA_HANDLER(DMA_1, Stream_0);
}
void DMA1_Stream1_IRQHandler(void)
{
    DMA_HANDLER(DMA_1, Stream_1);
}
void DMA1_Stream2_IRQHandler(void)
{
    DMA_HANDLER(DMA_1, Stream_2);
}
void DMA1_Stream3_IRQHandler(void)
{
    DMA_HANDLER(DMA_1, Stream_3);
}
void DMA1_Stream4_IRQHandler(void)
{
    DMA_HANDLER(DMA_1, Stream_4);
}
void DMA1_Stream5_IRQHandler(void)
{
    DMA_HANDLER(DMA_1, Stream_5);
}
void DMA1_Stream6_IRQHandler(void)
{
    DMA_HANDLER(DMA_1, Stream_6);
}
void DMA1_Stream7_IRQHandler(void)
{
    DMA_HANDLER(DMA_1, Stream_7);
}

void DMA2_Stream0_IRQHandler(void)
{
    DMA_HANDLER(DMA_2, Stream_0);
}
void DMA2_Stream1_IRQHandler(void)
{
    DMA_HANDLER(DMA_2, Stream_1);
}
void DMA2_Stream2_IRQHandler(void)
{
    DMA_HANDLER(DMA_2, Stream_2);
}
void DMA2_Stream3_IRQHandler(void)
{
    DMA_HANDLER(DMA_2, Stream_3);
}
void DMA2_Stream4_IRQHandler(void)
{
    DMA_HANDLER(DMA_2, Stream_4);
}
void DMA2_Stream5_IRQHandler(void)
{
    DMA_HANDLER(DMA_2, Stream_5);
}
void DMA2_Stream6_IRQHandler(void)
{
    DMA_HANDLER(DMA_2, Stream_6);
}
void DMA2_Stream7_IRQHandler(void)
{
    DMA_HANDLER(DMA_2, Stream_7);
}
