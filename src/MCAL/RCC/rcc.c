#include "rcc.h"
#include "rcc_cfg.h"
#include "rcc_priv.h"
#include "Bit_math.h"

static inline CLK_Type_t RCC_enuGetPLLSRCCLK()
{
    u8 Loc_u8PLLSRC = Get_bit(RCC_reg->RCC_PLLCFGR, RCC_PLLCFGR_PLLSRC);
    CLK_Type_t Loc_enuPLLSRCCLKType;
    if (Loc_u8PLLSRC)
    {
        Loc_enuPLLSRCCLKType = HSE;
    }
    else
    {
        Loc_enuPLLSRCCLKType = HSI;
    }
    return Loc_enuPLLSRCCLKType;
}

RCC_Error_Status_t RCC_enuGetCLKStatus(CLK_Type_t Copy_enuCLKType, CLK_Status_t *Ref_enuCLKStatus)
{
    RCC_Error_Status_t Loc_enuRCC_Error_Status = RCC_OK;
    u8 check_bit = 0;
    if (!Ref_enuCLKStatus)
    {
        Loc_enuRCC_Error_Status = RCC_InvalidPtr;
    }
    else
    {
        *Ref_enuCLKStatus = CLK_Enable;
    }
    if (Loc_enuRCC_Error_Status == RCC_OK)
    {
        switch (Copy_enuCLKType)
        {
        case HSI:
            check_bit = RCC_CR_HSION;
            break;
        case HSE:
            check_bit = RCC_CR_HSEON;
            break;
        case PLL:
            check_bit = RCC_CR_PLLON;
            break;
        default:
            *Ref_enuCLKStatus = UNDEFINED;
            Loc_enuRCC_Error_Status = RCC_InvalidParam;
            break;
        }
    }
    if (*Ref_enuCLKStatus != UNDEFINED && !(Get_bit(RCC_reg->RCC_CR, check_bit)))
    {
        *Ref_enuCLKStatus = CLK_Disable;
    }
    return Loc_enuRCC_Error_Status;
}

RCC_Error_Status_t RCC_enuCLKControl(CLK_Type_t Copy_enuCLKType, CLK_Status_t Copy_enuCLKStatus)
{
    RCC_Error_Status_t Loc_enuRCC_Error_Status = RCC_OK;
    u32 Loc_u32TimeOut = TIMEOUT;
    u8 Loc_u8targetbit = 0;
    u8 Loc_u8readytbit = 0;
    u8 Loc_u8check = 0;
    switch (Copy_enuCLKType)
    {
    case HSI:
        Loc_u8targetbit = RCC_CR_HSION;
        Loc_u8readytbit = RCC_CR_HSIRDY;
        break;
    case HSE:
        Loc_u8targetbit = RCC_CR_HSEON;
        Loc_u8readytbit = RCC_CR_HSERDY;
        break;
    case PLL:
        Loc_u8targetbit = RCC_CR_PLLON;
        Loc_u8readytbit = RCC_CR_PLLRDY;
        break;
    default:
        Loc_enuRCC_Error_Status = RCC_InvalidParam;
        break;
    }
    if (Loc_enuRCC_Error_Status == RCC_OK)
    {
        switch (Copy_enuCLKStatus)
        {
        case CLK_Enable:
            if (Loc_u8targetbit == RCC_CR_PLLON)
            {
                CLK_Type_t Loc_enuPLLSRCCLK = RCC_enuGetPLLSRCCLK();
                CLK_Status_t Loc_enuPLLSRCCLKState;
                Loc_enuRCC_Error_Status = RCC_enuGetCLKStatus(Loc_enuPLLSRCCLK, &Loc_enuPLLSRCCLKState);
                if (Loc_enuPLLSRCCLKState != CLK_Enable)
                {
                    Loc_enuRCC_Error_Status = RCC_PLLSRCDisabled;
                    break;
                }
            }
            Set_Bit(RCC_reg->RCC_CR, Loc_u8targetbit);
            Loc_u8check = 1;
            break;
        case CLK_Disable:
            switch (Loc_u8targetbit)
            {
            case RCC_CR_HSION:
            {
                CLK_Type_t Loc_enuPLLSRCCLK = RCC_enuGetPLLSRCCLK();
                CLK_Type_t Loc_enuSysCLK;
                Loc_enuRCC_Error_Status = RCC_enuGetSysCLK(&Loc_enuSysCLK);
                if ((Loc_enuPLLSRCCLK == HSI && Get_bit(RCC_reg->RCC_CR, RCC_CR_PLLON)) || Loc_enuSysCLK == HSI)
                {
                    Loc_enuRCC_Error_Status = RCC_ClockInUse;
                    break;
                }
                Clear_Bit(RCC_reg->RCC_CR, Loc_u8targetbit);
                Loc_u8check = 0;
                break;
            }
            case RCC_CR_HSEON:
            {
                CLK_Type_t Loc_enuPLLSRCCLK = RCC_enuGetPLLSRCCLK();
                CLK_Type_t Loc_enuSysCLK;
                Loc_enuRCC_Error_Status = RCC_enuGetSysCLK(&Loc_enuSysCLK);
                if ((Loc_enuPLLSRCCLK == HSE && Get_bit(RCC_reg->RCC_CR, RCC_CR_PLLON)) || Loc_enuSysCLK == HSE)
                {
                    Loc_enuRCC_Error_Status = RCC_ClockInUse;
                    break;
                }
                Clear_Bit(RCC_reg->RCC_CR, Loc_u8targetbit);
                Loc_u8check = 0;
                break;
            }
            default:
            {
                CLK_Type_t Loc_enuSysCLK;
                Loc_enuRCC_Error_Status = RCC_enuGetSysCLK(&Loc_enuSysCLK);

                if (Loc_enuSysCLK == PLL)
                {
                    Loc_enuRCC_Error_Status = RCC_ClockInUse;
                    break;
                }
                Clear_Bit(RCC_reg->RCC_CR, Loc_u8targetbit);
                Loc_u8check = 0;
                break;
            }
            }
            break;
        default:
            Loc_enuRCC_Error_Status = RCC_InvalidParam;
            break;
        }
    }
    if (Loc_enuRCC_Error_Status == RCC_OK)
    {
        while ((Get_bit(RCC_reg->RCC_CR, Loc_u8readytbit) != Loc_u8check) && (Loc_u32TimeOut--))
            ;
        if (!Loc_u32TimeOut)
        {
            Loc_enuRCC_Error_Status = RCC_Timeout;
        }
    }

    return Loc_enuRCC_Error_Status;
}

RCC_Error_Status_t RCC_enuSelectSysCLK(CLK_Type_t Copy_enuCLKType)
{
    RCC_Error_Status_t Loc_enuRCC_Error_Status = RCC_OK;
    u32 Loc_u32TimeOut = TIMEOUT;
    u8 Loc_u8targetSWValue = 0;
    CLK_Status_t Loc_enuCLKState;
    Loc_enuRCC_Error_Status = RCC_enuGetCLKStatus(Copy_enuCLKType, &Loc_enuCLKState);
    if (Loc_enuCLKState != CLK_Enable)
    {
        Loc_enuRCC_Error_Status = RCC_CLKDisabled;
    }
    if (Loc_enuRCC_Error_Status == RCC_OK)
    {
        switch (Copy_enuCLKType)
        {
        case HSI:
        {
            Loc_u8targetSWValue = HSI;
            break;
        }
        case HSE:

            Loc_u8targetSWValue = HSE;
            break;
        case PLL:
            Loc_u8targetSWValue = PLL;
            break;
        default:
            Loc_enuRCC_Error_Status = RCC_InvalidParam;
            break;
        }
    }
    if (Loc_enuRCC_Error_Status == RCC_OK)
    {
        Clear_Mask(RCC_reg->RCC_CFGR, RCC_CFGR_SW_MASK);
        Set_Mask(RCC_reg->RCC_CFGR, Loc_u8targetSWValue << RCC_CFGR_SW);
        while ((RCC_reg->RCC_CFGR & RCC_CFGR_SWS_MASK) != (Loc_u8targetSWValue << RCC_CFGR_SWS) && --Loc_u32TimeOut)
            ;

        if (Loc_u32TimeOut == 0)
        {
            Loc_enuRCC_Error_Status = RCC_Timeout;
        }
    }

    return Loc_enuRCC_Error_Status;
}

RCC_Error_Status_t RCC_enuSetBusPrescaler(BUS_Type_t Copy_enuBus, Prescaler_t Copy_enuPrescaler)
{
    RCC_Error_Status_t Loc_enuRCC_Error_Status = RCC_OK;
    u32 Loc_u32TargetToSetMask = 0x00UL;
    u32 Loc_u32TargetToClearMask = 0x00UL;
    switch (Copy_enuBus)
    {
    case AHB:
        if (Copy_enuPrescaler != AHB_PRE_1 && (Copy_enuPrescaler < AHB_PRE_2 || Copy_enuPrescaler > AHB_PRE_512))
        {
            Loc_enuRCC_Error_Status = RCC_InvalidParam;
        }
        else
        {
            Loc_u32TargetToSetMask = Copy_enuPrescaler;
        }
        break;
    case APB1:
        if (Copy_enuPrescaler != APB1_PRE_1 && (Copy_enuPrescaler > APB1_PRE_16 || Copy_enuPrescaler < APB1_PRE_2))
        {
            Loc_enuRCC_Error_Status = RCC_InvalidParam;
        }
        else
        {
            Loc_u32TargetToSetMask = Copy_enuPrescaler;
        }
        break;
    case APB2:
        if (Copy_enuPrescaler != APB2_PRE_1 && (Copy_enuPrescaler > APB2_PRE_16 || Copy_enuPrescaler < APB2_PRE_2))
        {
            Loc_enuRCC_Error_Status = RCC_InvalidParam;
        }
        else
        {
            Loc_u32TargetToSetMask = Copy_enuPrescaler;
        }
        break;
    default:
        Loc_enuRCC_Error_Status = RCC_InvalidParam;
        break;
    }
    if (Loc_enuRCC_Error_Status == RCC_OK)
    {
        switch (Copy_enuBus)
        {
        case AHB:
            Loc_u32TargetToSetMask <<= RCC_CFGR_HPRE;
            Loc_u32TargetToClearMask = RCC_CFGR_HPRE_MASK;
            break;
        case APB1:
            Loc_u32TargetToSetMask <<= RCC_CFGR_PPRE1;
            Loc_u32TargetToClearMask = RCC_CFGR_PPRE1_MASK;
            break;
        case APB2:
            Loc_u32TargetToSetMask <<= RCC_CFGR_PPRE2;
            Loc_u32TargetToClearMask = RCC_CFGR_PPRE2_MASK;
            break;
        default:
            Loc_enuRCC_Error_Status = RCC_InvalidParam;
            break;
        }
    }
    if (Loc_enuRCC_Error_Status == RCC_OK)
    {
        Clear_Mask(RCC_reg->RCC_CFGR, Loc_u32TargetToClearMask);
        Set_Mask(RCC_reg->RCC_CFGR, Loc_u32TargetToSetMask);
    }
    return Loc_enuRCC_Error_Status;
}

RCC_Error_Status_t RCC_enuCTRLPeripheral(Peripheral_t Copy_enuPeripheral, Peripheral_State_t Copy_enuPeripheralState)
{
    RCC_Error_Status_t Loc_enuRCC_Error_Status = RCC_OK;
    Peripheral_Bus_t Loc_enuBUSCODE = Get_Mask(Copy_enuPeripheral, BUS_CODE_MASK);
    volatile u32 *Loc_u32Targetreg;
    switch (Loc_enuBUSCODE)
    {
    case AHB1_BUS:
        Loc_u32Targetreg = &(RCC_reg->RCC_AHB1ENR);
        break;
    case AHB2_BUS:
        Loc_u32Targetreg = &(RCC_reg->RCC_AHB2ENR);
        break;
    case APB1_BUS:
        Loc_u32Targetreg = &(RCC_reg->RCC_APB1ENR);
        break;
    case APB2_BUS:
        Loc_u32Targetreg = &(RCC_reg->RCC_APB2ENR);
        break;
    default:
        Loc_enuRCC_Error_Status = RCC_InvalidParam;
        break;
    }
    if (Loc_enuRCC_Error_Status == RCC_OK)
    {
        Clear_Mask(Copy_enuPeripheral, BUS_CODE_MASK);
        switch (Copy_enuPeripheralState)
        {
        case Peripheral_Enable:
            Set_Bit(*Loc_u32Targetreg, Copy_enuPeripheral);
            break;
        case Peripheral_Disable:
            Clear_Bit(*Loc_u32Targetreg, Copy_enuPeripheral);
            break;
        default:
            Loc_enuRCC_Error_Status = RCC_InvalidParam;
            break;
        }
    }
    return Loc_enuRCC_Error_Status;
}

inline u8 RCC_PLLDivisionFactorsCheck(PLL_Config_t *Copy_strPLLConfig, u8 Copy_u8CLKFreq)
{
    u8 is_valid;
    if (Copy_strPLLConfig->M > M_MAX || Copy_strPLLConfig->M < M_MIN)
    {
        is_valid = 0;
    }
    else if (Copy_u8CLKFreq > VIN_MAX * Copy_strPLLConfig->M || Copy_u8CLKFreq < VIN_MIN * Copy_strPLLConfig->M)
    {
        is_valid = 0;
    }
    else if (Copy_strPLLConfig->N > N_MAX || Copy_strPLLConfig->N < N_MIN)
    {
        is_valid = 0;
    }
    else if (Copy_strPLLConfig->Q > Q_MAX || Copy_strPLLConfig->Q < Q_MIN)
    {
        is_valid = 0;
    }
    else if (Copy_u8CLKFreq * Copy_strPLLConfig->N > VOUT_MAX * Copy_strPLLConfig->M ||
             Copy_u8CLKFreq * Copy_strPLLConfig->N < VOUT_MIN * Copy_strPLLConfig->M)
    {
        is_valid = 0;
    }
    else if (Copy_u8CLKFreq * Copy_strPLLConfig->N / Copy_strPLLConfig->M != USBOTG_Freq * Copy_strPLLConfig->Q)
    {
        is_valid = 0;
    }
    else if (Copy_strPLLConfig->P > P_MAX || Copy_strPLLConfig->P < P_MIN || Copy_strPLLConfig->P % 2 != 0)
    {
        is_valid = 0;
    }
    else if (Copy_u8CLKFreq * Copy_strPLLConfig->N / Copy_strPLLConfig->M / Copy_strPLLConfig->P > MAX_SYSCLKFreq)
    {
        is_valid = 0;
    }
    else
    {
        is_valid = 1;
    }
    return is_valid;
}

RCC_Error_Status_t RCC_enuConfigurePLL(PLL_Config_t *Copy_strPLLConfig)
{

    RCC_Error_Status_t Loc_enuRCC_Error_Status = RCC_OK;
    u8 Copy_u8CLKFreq;
    if (!Copy_strPLLConfig)
    {
        Loc_enuRCC_Error_Status = RCC_InvalidParam;
    }
    CLK_Status_t Loc_enuCLKStatus;
    RCC_enuGetCLKStatus(PLL, &Loc_enuCLKStatus);
    if (Loc_enuRCC_Error_Status == RCC_OK && Loc_enuCLKStatus == CLK_Enable) // check PLLDisable
    {
        Loc_enuRCC_Error_Status = RCC_PLLEnabled;
    }
    if (Loc_enuRCC_Error_Status == RCC_OK) // validating Divisiors
    {
        switch (Copy_strPLLConfig->SRC)
        {
        case RCC_PLLCFGR_PLLSRC_HSI:
            Copy_u8CLKFreq = blackpill_f401cc_STM32F401CC_HSI_Freq;
            break;
        case RCC_PLLCFGR_PLLSRC_HSE:
            Copy_u8CLKFreq = blackpill_f401cc_STM32F401CC_HSE_Freq;
            break;
        default:
            Loc_enuRCC_Error_Status = RCC_InvalidPLLDivisiors;
            break;
        }
        if (Loc_enuRCC_Error_Status == RCC_OK && !RCC_PLLDivisionFactorsCheck(Copy_strPLLConfig, Copy_u8CLKFreq))
        {
            Loc_enuRCC_Error_Status = RCC_InvalidPLLDivisiors;
        }
    }
    if (Loc_enuRCC_Error_Status == RCC_OK) // writing to PLLCFGR reg
    {
        u32 Loc_RCC_PLLCFGR = RCC_reg->RCC_PLLCFGR;

        Clear_Mask(Loc_RCC_PLLCFGR, RCC_PLLCFGR_PLLM_MASK);
        Clear_Mask(Loc_RCC_PLLCFGR, RCC_PLLCFGR_PLLN_MASK);
        Clear_Mask(Loc_RCC_PLLCFGR, RCC_PLLCFGR_PLLP_MASK);
        Clear_Mask(Loc_RCC_PLLCFGR, RCC_PLLCFGR_PLLQ_MASK);
        Clear_Bit(Loc_RCC_PLLCFGR, RCC_PLLCFGR_PLLSRC);

        Loc_RCC_PLLCFGR |= Masking_Value(Copy_strPLLConfig->M, RCC_PLLCFGR_PLLM);
        Loc_RCC_PLLCFGR |= Masking_Value(Copy_strPLLConfig->N, RCC_PLLCFGR_PLLN);
        Loc_RCC_PLLCFGR |= Masking_Value(Copy_strPLLConfig->Q, RCC_PLLCFGR_PLLQ);
        Loc_RCC_PLLCFGR |= Masking_Value(((Copy_strPLLConfig->P / 2) - 1), RCC_PLLCFGR_PLLP);
        Loc_RCC_PLLCFGR |= Masking_Value(Copy_strPLLConfig->SRC, RCC_PLLCFGR_PLLSRC);
        RCC_reg->RCC_PLLCFGR = Loc_RCC_PLLCFGR;
    }
    return Loc_enuRCC_Error_Status;
}

RCC_Error_Status_t RCC_enuGetSysCLK(CLK_Type_t *Ref_enuCLKType)
{
    RCC_Error_Status_t Loc_enuRCC_Error_Status = RCC_OK;
    if (!Ref_enuCLKType)
    {
        Loc_enuRCC_Error_Status = RCC_InvalidPtr;
    }
    else
    {
        u8 Loc_u8RCC_CFGR_SWS = Get_Mask(RCC_reg->RCC_CFGR, RCC_CFGR_SWS_MASK);
        Loc_u8RCC_CFGR_SWS = Get_Mask_Value(Loc_u8RCC_CFGR_SWS, RCC_CFGR_SWS);
        switch (Loc_u8RCC_CFGR_SWS)
        {
        case SWS_HSI:
            *Ref_enuCLKType = HSI;
            break;
        case SWS_HSE:
            *Ref_enuCLKType = HSE;
            break;
        case SWS_PLL:
            *Ref_enuCLKType = PLL;
            break;
        default:
            *Ref_enuCLKType = Not_applicable;
            break;
        }
    }
    return Loc_enuRCC_Error_Status;
}

static inline u32 RCC_u32GetPLLSysFreq()
{
    u32 freq;
    u32 Loc_u32PLLCFGR = RCC_reg->RCC_PLLCFGR;
    u16 M = Get_Mask_Value(Get_Mask(Loc_u32PLLCFGR, RCC_PLLCFGR_PLLM_MASK), RCC_PLLCFGR_PLLM);
    u16 N = Get_Mask_Value(Get_Mask(Loc_u32PLLCFGR, RCC_PLLCFGR_PLLN_MASK), RCC_PLLCFGR_PLLN);
    u16 P = Get_Mask_Value(Get_Mask(Loc_u32PLLCFGR, RCC_PLLCFGR_PLLP_MASK), RCC_PLLCFGR_PLLP);
    P = (P + 1) * 2;
    u16 src = Get_bit(Loc_u32PLLCFGR, RCC_PLLCFGR_PLLSRC);
    if (src)
    {
        freq = blackpill_f401cc_STM32F401CC_HSE_Freq * MHZ_to_HZ;
    }
    else
    {
        freq = blackpill_f401cc_STM32F401CC_HSI_Freq * MHZ_to_HZ;
    }
    freq = ((freq / M) * N) / P;
    return freq;
}

RCC_Error_Status_t RCC_enuGetSysCLKFreq(u32 *Ref_u32Freq)
{
    RCC_Error_Status_t Loc_enuRCC_Error_Status = RCC_OK;
    if (!Ref_u32Freq)
    {
        Loc_enuRCC_Error_Status = RCC_InvalidPtr;
    }
    else
    {
        CLK_Type_t Loc_enuSysCLKType;
        Loc_enuRCC_Error_Status = RCC_enuGetSysCLK(&Loc_enuSysCLKType);
        switch (Loc_enuSysCLKType)
        {
        case HSI:
            *Ref_u32Freq = blackpill_f401cc_STM32F401CC_HSI_Freq * MHZ_to_HZ;
            break;
        case HSE:
            *Ref_u32Freq = blackpill_f401cc_STM32F401CC_HSE_Freq * MHZ_to_HZ;
            break;

        default:
            *Ref_u32Freq = RCC_u32GetPLLSysFreq();
            break;
        }
    }
    return Loc_enuRCC_Error_Status;
}

RCC_Error_Status_t GetRCC_enuResetCause(RCC_ResetCause_t *Ref_enuResetCause)
{
    RCC_Error_Status_t Loc_enuRCC_Error_Status = RCC_OK;
    if (!Ref_enuResetCause)
    {
        Loc_enuRCC_Error_Status = RCC_InvalidPtr;
    }
    else
    {
        *Ref_enuResetCause = RCC_Reset_Cause_UNKNOWN;
        u8 Loc_u8BitPosition = RCC_CSR_ResetCauseStartBit;
        u32 Loc_u32RCC_CSR = RCC_reg->RCC_CSR;
        while (Loc_u8BitPosition <= RCC_CSR_ResetCauseEndBit)
        {
            u8 Loc_u8TempFlag = Get_bit(Loc_u32RCC_CSR, Loc_u8BitPosition);
            if (Loc_u8TempFlag)
            {
                *Ref_enuResetCause = (RCC_ResetCause_t)Loc_u8BitPosition;
                break;
            }
            Loc_u8BitPosition++;
        }
        Set_Bit(RCC_reg->RCC_CSR, RCC_CSR_RMVF);
    }
    return Loc_enuRCC_Error_Status;
}

static inline u16 PrescalerenuToDivisor(Prescaler_t Copy_enuPrescaler)
{
    u32 Loc_u32Divisor;
    switch (Copy_enuPrescaler)
    {
    case AHB_PRE_1:
        Loc_u32Divisor = 1;
        break;
    case AHB_PRE_2:
    case APB1_PRE_2:
        Loc_u32Divisor = 2;
        break;
    case AHB_PRE_4:
    case APB1_PRE_4:
        Loc_u32Divisor = 4;
        break;
    case AHB_PRE_8:
    case APB1_PRE_8:
        Loc_u32Divisor = 8;
        break;
    case AHB_PRE_16:
    case APB1_PRE_16:
        Loc_u32Divisor = 16;
        break;
    case AHB_PRE_64:
        Loc_u32Divisor = 64;
        break;
    case AHB_PRE_128:
        Loc_u32Divisor = 128;
        break;
    case AHB_PRE_256:
        Loc_u32Divisor = 256;
        break;
    default:
        Loc_u32Divisor = 512;
        break;
    }
    return Loc_u32Divisor;
}

RCC_Error_Status_t RCC_enuGetPeripheralCLK(Peripheral_t Copy_enuPeripheral, u64 *Ref_u64PeripheralCLK)
{
    RCC_Error_Status_t Loc_enuRCC_Error_Status = RCC_OK;
    Peripheral_Bus_t Loc_enuBUSCODE = Get_Mask(Copy_enuPeripheral, BUS_CODE_MASK);
    Prescaler_t Loc_u32AHB_PRE;
    Prescaler_t Loc_u32APB1_PRE;
    Prescaler_t Loc_u32APB2_PRE;
    u16 Loc_u32AHB_PRE_Div;
    u16 Loc_u32APB1_PRE_Div;
    u16 Loc_u32APB2_PRE_Div;

    u32 Loc_u32SysCLKFreq;
    Loc_enuRCC_Error_Status = RCC_enuGetSysCLKFreq(&Loc_u32SysCLKFreq);
    if (Loc_enuRCC_Error_Status == RCC_OK && !Ref_u64PeripheralCLK)
    {
        Loc_enuRCC_Error_Status = RCC_InvalidPtr;
    }
    if (Loc_enuRCC_Error_Status == RCC_OK)
    {
        switch (Loc_enuBUSCODE)
        {
        case AHB1_BUS:
        case AHB2_BUS:
            Loc_u32AHB_PRE = Get_Mask_Value(Get_Mask(RCC_reg->RCC_CFGR, RCC_CFGR_HPRE_MASK), RCC_CFGR_HPRE);
            Loc_u32AHB_PRE_Div = PrescalerenuToDivisor(Loc_u32AHB_PRE);
            *Ref_u64PeripheralCLK = Loc_u32SysCLKFreq / Loc_u32AHB_PRE_Div;
            break;
        case APB1_BUS:
            Loc_u32AHB_PRE = Get_Mask_Value(Get_Mask(RCC_reg->RCC_CFGR, RCC_CFGR_HPRE_MASK), RCC_CFGR_HPRE);
            Loc_u32AHB_PRE_Div = PrescalerenuToDivisor(Loc_u32AHB_PRE);
            Loc_u32APB1_PRE = Get_Mask_Value(Get_Mask(RCC_reg->RCC_CFGR, RCC_CFGR_PPRE1_MASK), RCC_CFGR_PPRE1);
            Loc_u32APB1_PRE_Div = PrescalerenuToDivisor(Loc_u32APB1_PRE);
            *Ref_u64PeripheralCLK = Loc_u32SysCLKFreq / Loc_u32AHB_PRE_Div / Loc_u32APB1_PRE_Div;
            break;
        case APB2_BUS:
            Loc_u32AHB_PRE = Get_Mask_Value(Get_Mask(RCC_reg->RCC_CFGR, RCC_CFGR_HPRE_MASK), RCC_CFGR_HPRE);
            Loc_u32AHB_PRE_Div = PrescalerenuToDivisor(Loc_u32AHB_PRE);
            Loc_u32APB2_PRE = Get_Mask_Value(Get_Mask(RCC_reg->RCC_CFGR, RCC_CFGR_PPRE2_MASK), RCC_CFGR_PPRE2);
            Loc_u32APB2_PRE_Div = PrescalerenuToDivisor(Loc_u32APB2_PRE);
            *Ref_u64PeripheralCLK = Loc_u32SysCLKFreq / Loc_u32AHB_PRE_Div / Loc_u32APB2_PRE_Div;
            break;
        default:
            Loc_enuRCC_Error_Status = RCC_InvalidParam;
            break;
        }
    }
    return Loc_enuRCC_Error_Status;
}