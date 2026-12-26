#include "SPI_priv.h"
#include "SPI.h"

static volatile SPI_reg_t *SPIS[SPI_Count] = {SPI_1_reg, SPI_2_reg, SPI_3_reg, SPI_4_reg};

static inline SPI_Error_Status_t check_SPI_no(SPI_No_t Copy_enuSPI_No)
{
    SPI_Error_Status_t Loc_enuSPI_Error_Status = SPI_OK;
    switch (Copy_enuSPI_No)
    {
    case SPI_1 ... SPI_Count - 1:
        break;
    default:
        Loc_enuSPI_Error_Status = SPI_InvalidSPINo;
        break;
    }
    return Loc_enuSPI_Error_Status;
}

static inline SPI_Error_Status_t check_mode(MSTR_t Copy_enuMode)
{
    SPI_Error_Status_t Loc_enuSPI_Error_Status = SPI_OK;
    switch (Copy_enuMode)
    {
    case Slave_Mode ... Master_Mode:
        break;
    default:
        Loc_enuSPI_Error_Status = SPI_InvalidMasterSlaveMode;
        break;
    }
    return Loc_enuSPI_Error_Status;
}

static inline SPI_Error_Status_t check_DFF(DFF_t Copy_enuDFF)
{
    SPI_Error_Status_t Loc_enuSPI_Error_Status = SPI_OK;
    switch (Copy_enuDFF)
    {
    case SPI_8_bit ... SPI_16_bit:
        break;
    default:
        Loc_enuSPI_Error_Status = SPI_InvalidDFF;
        break;
    }
    return Loc_enuSPI_Error_Status;
}

static inline SPI_Error_Status_t check_CPHA(CPHA_t Copy_enuCPHA)
{
    SPI_Error_Status_t Loc_enuSPI_Error_Status = SPI_OK;
    switch (Copy_enuCPHA)
    {
    case read_at_first_transition ... read_at_second_transition:
        break;
    default:
        Loc_enuSPI_Error_Status = SPI_InvalidCPHA;
        break;
    }
    return Loc_enuSPI_Error_Status;
}

static inline SPI_Error_Status_t check_CPOL(CPOL_t Copy_enuCPOL)
{
    SPI_Error_Status_t Loc_enuSPI_Error_Status = SPI_OK;
    switch (Copy_enuCPOL)
    {
    case low_when_idle ... high_when_idle:
        break;
    default:
        Loc_enuSPI_Error_Status = SPI_InvalidCPOL;
        break;
    }
    return Loc_enuSPI_Error_Status;
}

static inline SPI_Error_Status_t check_BR(BR_t Copy_enuBR)
{
    SPI_Error_Status_t Loc_enuSPI_Error_Status = SPI_OK;
    switch (Copy_enuBR)
    {
    case fPCLK_2 ... fPCLK_256:
        break;
    default:
        Loc_enuSPI_Error_Status = SPI_InvalidBR;
        break;
    }
    return Loc_enuSPI_Error_Status;
}

static inline SPI_Error_Status_t check_LSBFIRST(LSBFIRST_t Copy_enuLSBFIRST)
{
    SPI_Error_Status_t Loc_enuSPI_Error_Status = SPI_OK;
    switch (Copy_enuLSBFIRST)
    {
    case MSB_transmitted_first ... LSB_transmitted_first:
        break;
    default:
        Loc_enuSPI_Error_Status = SPI_InvalidLSBFIRST;
        break;
    }
    return Loc_enuSPI_Error_Status;
}

static inline SPI_Error_Status_t check_CRC(CRC_t Copy_enuCRC)
{
    SPI_Error_Status_t Loc_enuSPI_Error_Status = SPI_OK;
    switch (Copy_enuCRC)
    {
    case CRC_Disable ... CRC_Enable:
        break;
    default:
        Loc_enuSPI_Error_Status = SPI_InvalidCRC;
        break;
    }
    return Loc_enuSPI_Error_Status;
}

static inline SPI_Error_Status_t check_SPI_NSS_Mode(SPI_NSS_Mode_t Copy_enuSPI_NSS_Mode, MSTR_t Copy_enuMode)
{
    SPI_Error_Status_t Loc_enuSPI_Error_Status = SPI_OK;
    switch (Copy_enuSPI_NSS_Mode)
    {
    case SPI_NSS_Software ... SPI_NSS_Hardware_Output:
        break;
    default:
        Loc_enuSPI_Error_Status = SPI_InvalidSPI_NSS_Mode;
        break;
    }
    if (Loc_enuSPI_Error_Status == SPI_OK && Copy_enuSPI_NSS_Mode == SPI_NSS_Hardware_Output && Copy_enuMode == Slave_Mode)
    {
        Loc_enuSPI_Error_Status = SPI_InvalidSPI_NSS_Mode;
    }
    return Loc_enuSPI_Error_Status;
}

static inline SPI_Error_Status_t check_SPI_cfg(SPI_cfg_t *Ref_strSPI_cfg)
{
    SPI_Error_Status_t Loc_enuSPI_Error_Status = check_mode(Ref_strSPI_cfg->MSTR);
    if (Loc_enuSPI_Error_Status == SPI_OK)
    {
        Loc_enuSPI_Error_Status = check_DFF(Ref_strSPI_cfg->DFF);
    }
    if (Loc_enuSPI_Error_Status == SPI_OK)
    {
        Loc_enuSPI_Error_Status = check_CPHA(Ref_strSPI_cfg->CPHA);
    }
    if (Loc_enuSPI_Error_Status == SPI_OK)
    {
        Loc_enuSPI_Error_Status = check_CPOL(Ref_strSPI_cfg->CPOL);
    }
    if (Loc_enuSPI_Error_Status == SPI_OK)
    {
        Loc_enuSPI_Error_Status = check_BR(Ref_strSPI_cfg->BR);
    }
    if (Loc_enuSPI_Error_Status == SPI_OK)
    {
        Loc_enuSPI_Error_Status = check_LSBFIRST(Ref_strSPI_cfg->LSBFIRST);
    }
    if (Loc_enuSPI_Error_Status == SPI_OK)
    {
        Loc_enuSPI_Error_Status = check_CRC(Ref_strSPI_cfg->CRC);
    }
    if (Loc_enuSPI_Error_Status == SPI_OK)
    {
        Loc_enuSPI_Error_Status = check_SPI_NSS_Mode(Ref_strSPI_cfg->SPI_NSS_Mode, Ref_strSPI_cfg->MSTR);
    }

    return Loc_enuSPI_Error_Status;
}

SPI_Error_Status_t SPI_enuInit(SPI_No_t Copy_enuSPI_No, SPI_cfg_t *Ref_strSPI_cfg)
{
    SPI_Error_Status_t Loc_enuSPI_Error_Status = check_SPI_no(Copy_enuSPI_No);
    if (Loc_enuSPI_Error_Status == SPI_OK && Get_bit(SPIS[Copy_enuSPI_No]->SPI_SR, SPI_SR_BSY))
    {
        Loc_enuSPI_Error_Status = SPI_Busy;
    }
    if (Loc_enuSPI_Error_Status == SPI_OK && Ref_strSPI_cfg == nullptr)
    {
        Loc_enuSPI_Error_Status = SPI_InvalidPtr;
    }
    if (Loc_enuSPI_Error_Status == SPI_OK)
    {
        Loc_enuSPI_Error_Status = check_SPI_cfg(Ref_strSPI_cfg);
    }
    if (Loc_enuSPI_Error_Status == SPI_OK)
    {
        Clear_Bit(SPIS[Copy_enuSPI_No]->SPI_CR1, SPI_CR1_SPE);
        Clear_Mask(SPIS[Copy_enuSPI_No]->SPI_CR1, SPI_CR1_MASK);
        Clear_Mask(SPIS[Copy_enuSPI_No]->SPI_CR2, SPI_CR2_MASK);
        u32 Loc_u32SPI_CR1 = 0UL;
        Set_Mask(Loc_u32SPI_CR1, Masking_Value(Ref_strSPI_cfg->CPHA, SPI_CR1_CPHA));
        Set_Mask(Loc_u32SPI_CR1, Masking_Value(Ref_strSPI_cfg->CPOL, SPI_CR1_CPOL));
        Set_Mask(Loc_u32SPI_CR1, Masking_Value(Ref_strSPI_cfg->MSTR, SPI_CR1_MSTR));
        Set_Mask(Loc_u32SPI_CR1, Masking_Value(Ref_strSPI_cfg->BR, SPI_CR1_BR));
        Set_Mask(Loc_u32SPI_CR1, Masking_Value(Ref_strSPI_cfg->DFF, SPI_CR1_DFF));
        Set_Mask(Loc_u32SPI_CR1, Masking_Value(Ref_strSPI_cfg->CRC, SPI_CR1_CRCEN));
        Set_Mask(Loc_u32SPI_CR1, Masking_Value(Ref_strSPI_cfg->LSBFIRST, SPI_CR1_LSBFIRST));
        u32 Loc_u32SPI_CR2 = 0UL;

        switch (Ref_strSPI_cfg->SPI_NSS_Mode)
        {
        case SPI_NSS_Software:
            Set_Bit(Loc_u32SPI_CR1, SPI_CR1_SSM);
            if (Ref_strSPI_cfg->MSTR == Master_Mode)
            {
                Set_Bit(Loc_u32SPI_CR1, SPI_CR1_SSI);
            }
            else
            {
                Clear_Bit(Loc_u32SPI_CR1, SPI_CR1_SSI);
            }
            break;
        case SPI_NSS_Hardware_Input:
            Clear_Bit(Loc_u32SPI_CR1, SPI_CR1_SSM);
            Clear_Bit(Loc_u32SPI_CR2, SPI_CR2_SSOE);
            break;
        default:
            Clear_Bit(Loc_u32SPI_CR1, SPI_CR1_SSM);
            Set_Bit(Loc_u32SPI_CR2, SPI_CR2_SSOE);
            break;
        }
        Set_Mask(SPIS[Copy_enuSPI_No]->SPI_CR1, Loc_u32SPI_CR1);
        Set_Mask(SPIS[Copy_enuSPI_No]->SPI_CR2, Loc_u32SPI_CR2);
        Set_Bit(SPIS[Copy_enuSPI_No]->SPI_CR1, SPI_CR1_SPE);
    }

    return Loc_enuSPI_Error_Status;
}

static ptr2fun SPI_Cbf[SPI_Count] = {nullptr};

SPI_Error_Status_t SPI_enuSetCbf(SPI_No_t Copy_enuSPI_No, ptr2fun Ref_SPICbf)
{
    SPI_Error_Status_t Loc_enuSPI_Error_Status = check_SPI_no(Copy_enuSPI_No);
    if (Loc_enuSPI_Error_Status == SPI_OK && Ref_SPICbf == nullptr)
    {
        Loc_enuSPI_Error_Status = SPI_InvalidPtr;
    }
    if (Loc_enuSPI_Error_Status == SPI_OK)
    {
        SPI_Cbf[Copy_enuSPI_No] = Ref_SPICbf;
    }
    return Loc_enuSPI_Error_Status;
}

static u16 *u16RxData[SPI_Count] = {nullptr};

typedef enum
{
    SPI_IdleState,
    SPI_BusyState
} SPI_State_t;

static SPI_State_t SPI_States[SPI_Count] = {SPI_IdleState};

SPI_Error_Status_t SPI_enuSendRecieve(SPI_No_t Copy_enuSPI_No, u16 Copy_u16TxData, u16 *Ref_u16RxData)
{
    SPI_Error_Status_t Loc_enuSPI_Error_Status = check_SPI_no(Copy_enuSPI_No);
    if (Loc_enuSPI_Error_Status == SPI_OK && (SPI_States[Copy_enuSPI_No] == SPI_BusyState || Get_bit(SPIS[Copy_enuSPI_No]->SPI_SR, SPI_SR_BSY)))
    {
        Loc_enuSPI_Error_Status = SPI_Busy;
    }
    if (Loc_enuSPI_Error_Status == SPI_OK && (Get_bit(SPIS[Copy_enuSPI_No]->SPI_CR1, SPI_CR1_DFF) == SPI_8_bit) && Get_Mask(Copy_u16TxData, MSB_8Bits_Of16bit))
    {
        Loc_enuSPI_Error_Status = SPI_InvalidTransmiteData;
    }
    if (Loc_enuSPI_Error_Status == SPI_OK)
    {
        SPI_States[Copy_enuSPI_No] = SPI_BusyState;
        u16RxData[Copy_enuSPI_No] = Ref_u16RxData;
        SPIS[Copy_enuSPI_No]->SPI_DR = Copy_u16TxData;
        Set_Bit(SPIS[Copy_enuSPI_No]->SPI_CR2, SPI_CR2_RXNEIE);
    }
    return Loc_enuSPI_Error_Status;
}

static inline void SPI_IQRHandler(SPI_No_t Copy_enuSPINo)
{
    if (Get_bit(SPIS[Copy_enuSPINo]->SPI_CR2, SPI_CR2_RXNEIE) && Get_bit(SPIS[Copy_enuSPINo]->SPI_SR, SPI_SR_RXNE))
    {
        Clear_Bit(SPIS[Copy_enuSPINo]->SPI_CR2, SPI_CR2_RXNEIE);
        if (u16RxData[Copy_enuSPINo] != nullptr)
        {
            *u16RxData[Copy_enuSPINo] = SPIS[Copy_enuSPINo]->SPI_DR;
            u16RxData[Copy_enuSPINo] = nullptr;
        }
        else
        {
            SPIS[Copy_enuSPINo]->SPI_DR;
        }
        SPI_States[Copy_enuSPINo] = SPI_IdleState;
        if (SPI_Cbf[Copy_enuSPINo] != nullptr)
            SPI_Cbf[Copy_enuSPINo]();
    }
}

void SPI1_IRQHandler(void)
{
    SPI_IQRHandler(SPI_1);
}
void SPI2_IRQHandler(void)
{
    SPI_IQRHandler(SPI_2);
}
void SPI3_IRQHandler(void)
{
    SPI_IQRHandler(SPI_3);
}
void SPI4_IRQHandler(void)
{
    SPI_IQRHandler(SPI_4);
}


static inline SPI_Error_Status_t Check_DMA_State(SPI_DMA_State_t Copy_enuDMAState)
{
    SPI_Error_Status_t Loc_enuSPI_Error_Status = SPI_OK;
    switch (Copy_enuDMAState)
    {
    case SPI_DMAT_Enable ... SPI_DMAR_Disable:
        break;
    default:
        Loc_enuSPI_Error_Status = SPI_InvalidDMAState;
        break;
    }
    return Loc_enuSPI_Error_Status;
}

enum
{
    Disabled,
    Enabled
};

SPI_Error_Status_t SPI_enuDMACtrl(SPI_No_t Copy_enuSPI_NO, SPI_DMA_State_t Copy_enuDMAState)
{
    SPI_Error_Status_t Loc_enuSPI_Error_Status = check_SPI_no(Copy_enuSPI_NO);
    if (Loc_enuSPI_Error_Status == SPI_OK)
    {
        Loc_enuSPI_Error_Status = Check_DMA_State(Copy_enuDMAState);
    }
    if (Loc_enuSPI_Error_Status == SPI_OK)
    {
        switch (Copy_enuDMAState)
        {
        case SPI_DMAT_Enable:
            if (Get_bit(SPIS[Copy_enuSPI_NO]->SPI_CR2, SPI_CR2_TXDMAEN) == Enabled)
            {
                Loc_enuSPI_Error_Status = SPI_AlreadyDMATEnabled;
            }
            else
            {
                Set_Bit(SPIS[Copy_enuSPI_NO]->SPI_CR2, SPI_CR2_TXDMAEN);
            }
            break;
        case SPI_DMAT_Disable:
            if (Get_bit(SPIS[Copy_enuSPI_NO]->SPI_CR2, SPI_CR2_TXDMAEN) == Disabled)
            {
                Loc_enuSPI_Error_Status = SPI_AlreadyDMATDisabled;
            }
            else
            {
                Clear_Bit(SPIS[Copy_enuSPI_NO]->SPI_CR2, SPI_CR2_TXDMAEN);
            }
            break;
        case SPI_DMAR_Enable:
            if (Get_bit(SPIS[Copy_enuSPI_NO]->SPI_CR2, SPI_CR2_RXDMAEN) == Enabled)
            {
                Loc_enuSPI_Error_Status = SPI_AlreadyDMAREnabled;
            }
            else
            {
                Set_Bit(SPIS[Copy_enuSPI_NO]->SPI_CR2, SPI_CR2_RXDMAEN);
            }
            break;
        default:
            if (Get_bit(SPIS[Copy_enuSPI_NO]->SPI_CR2, SPI_CR2_RXDMAEN) == Disabled)
            {
                Loc_enuSPI_Error_Status = SPI_AlreadyDMARDisabled;
            }
            else
            {
                Clear_Bit(SPIS[Copy_enuSPI_NO]->SPI_CR2, SPI_CR2_RXDMAEN);
            }
            break;
        }
    }
    return Loc_enuSPI_Error_Status;
}


SPI_Error_Status_t SPI_enuDRAddress(SPI_No_t Copy_enuSPI_NO, u32 **Ref_u32DR)
{
    SPI_Error_Status_t Loc_enuSPI_Error_Status = check_SPI_no(Copy_enuSPI_NO);
    if (Loc_enuSPI_Error_Status == SPI_OK && Ref_u32DR == nullptr)
    {
        Loc_enuSPI_Error_Status = SPI_InvalidPtr;
    }
    if (Loc_enuSPI_Error_Status == SPI_OK)
    {
        *Ref_u32DR = (u32*)&SPIS[Copy_enuSPI_NO]->SPI_DR; 
    }
    return Loc_enuSPI_Error_Status;
}