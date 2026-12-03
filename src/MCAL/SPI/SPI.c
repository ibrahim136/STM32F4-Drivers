#include "rcc.h"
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
    case _8_bit ... _16_bit:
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
    case CRC_Disable ... CRC_Enable :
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
        Loc_enuSPI_Error_Status = check_SPI_NSS_Mode(Ref_strSPI_cfg->SPI_NSS_Mode,Ref_strSPI_cfg->MSTR);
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
        Clear_Mask(SPIS[Copy_enuSPI_No]->SPI_CR1,SPI_CR1_MASK);
        u32 Loc_u32SPI_CR1 =0UL;
        Set_Bit(Loc_u32SPI_CR1,Ref_strSPI_cfg->CPHA);
        Set_Bit(Loc_u32SPI_CR1,Ref_strSPI_cfg->CPOL);
        Set_Bit(Loc_u32SPI_CR1,Ref_strSPI_cfg->MSTR);
        Set_Mask(Loc_enuSPI_Error_Status,Masking_Value(Ref_strSPI_cfg->BR,SPI_CR1_BR));
        Set_Bit(Loc_enuSPI_Error_Status,Ref_strSPI_cfg->LSBFIRST);
        switch(Ref_strSPI_cfg->SPI_NSS_Mode)
        {
            case SPI_NSS_Software:
            break;
            //case SPI
        }

        Set_Bit(SPIS[Copy_enuSPI_No]->SPI_CR1,SPI_CR1_SPE);

    }

    return Loc_enuSPI_Error_Status;
}
