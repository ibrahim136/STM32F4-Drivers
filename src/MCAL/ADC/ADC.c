#include "ADC_priv.h"
#include "ADC.h"
#include "rcc.h"
#include "STD_types.h"

static volatile ADC_reg_t *const ADCS[ADC_Count] = {ADC1_reg};
static Peripheral_t const ADCS_peripheral[ADC_Count] = {Peripheral_ADC1};

typedef enum
{
    Init_NotDone,
    Init_Done
} Init_State_t;

typedef enum
{
    Avaliable,
    Busy
} Conv_State_t;

static ADC_cfg_t ADCS_cfg[ADC_Count] = {0};
static Init_State_t Init_State[ADC_Count] = {0};
static u8 Regular_Current_Idx[ADC_Count] = {0};
static u16 Regular_Data[ADC_Count][Regular_Channels_Count] = {0};
static Conv_State_t Regular_Conv_State[ADC_Count] = {0};
static Conv_State_t Injected_Conv_State[ADC_Count] = {0};
static u16 Injected_Data[ADC_Count][Injected_Channels_Count] = {0};

static inline ADC_Error_Status_t check_ADC_No(ADC_No_t Copy_enuADC_No)
{
    ADC_Error_Status_t Loc_enuADC_Error_Status = ADC_OK;
    switch (Copy_enuADC_No)
    {
    case ADC_1 ... ADC_Count - 1:
        break;
    default:
        Loc_enuADC_Error_Status = ADC_InvalidADC_No;
        break;
    }
    return Loc_enuADC_Error_Status;
}

static inline ADC_Error_Status_t check_Resolution(Resolution_t Copy_enuResolution)
{
    ADC_Error_Status_t Loc_enuADC_Error_Status = ADC_OK;
    switch (Copy_enuResolution)
    {
    case _12_Bit_ ... _6_Bit_:
        break;
    default:
        Loc_enuADC_Error_Status = ADC_InvalidResolution;
        break;
    }
    return Loc_enuADC_Error_Status;
}

static inline ADC_Error_Status_t check_Data_Alignment(Data_Alignment_t Copy_enuData_Alignment)
{
    ADC_Error_Status_t Loc_enuADC_Error_Status = ADC_OK;
    switch (Copy_enuData_Alignment)
    {
    case Right_Alignment ... Left_Alignment:
        break;
    default:
        Loc_enuADC_Error_Status = ADC_InvalidData_Alignment;
        break;
    }
    return Loc_enuADC_Error_Status;
}

static inline ADC_Error_Status_t check_ADC_Reading_MODE(ADC_Reading_MODE_t Copy_enuADC_Reading_MODE)
{
    ADC_Error_Status_t Loc_enuADC_Error_Status = ADC_OK;
    switch (Copy_enuADC_Reading_MODE)
    {
    case ADC_MODE_Runnable ... ADC_MODE_DMA:
        break;
    default:
        Loc_enuADC_Error_Status = ADC_InvalidADC_Reading_MODE;
        break;
    }
    return Loc_enuADC_Error_Status;
}

static inline ADC_Error_Status_t check_Num_Of_Channels(u8 Copy_u8Regular_Num_Of_Channels, u8 Copy_u8Injected_Num_Of_Channels)
{
    ADC_Error_Status_t Loc_enuADC_Error_Status = ADC_OK;
    switch (Copy_u8Regular_Num_Of_Channels)
    {
    case 0 ... Regular_Channels_Count:
        break;
    default:
        Loc_enuADC_Error_Status = ADC_InvalidRegular_Num_Of_Channels;
        break;
    }
    if (Loc_enuADC_Error_Status == ADC_OK)
    {
        switch (Copy_u8Injected_Num_Of_Channels)
        {
        case 0 ... Injected_Channels_Count:
            break;
        default:
            Loc_enuADC_Error_Status = ADC_InvalidInjected_Num_Of_Channels;
            break;
        }
    }
    if (Loc_enuADC_Error_Status == ADC_OK && Copy_u8Regular_Num_Of_Channels + Copy_u8Injected_Num_Of_Channels == 0)
    {
        Loc_enuADC_Error_Status = ADC_InvalidNum_Of_Channels;
    }
    return Loc_enuADC_Error_Status;
}

static inline ADC_Error_Status_t check_Channel_No(Channel_No_t Copy_enuChannel_No)
{
    ADC_Error_Status_t Loc_enuADC_Error_Status = ADC_OK;
    switch (Copy_enuChannel_No)
    {
    case Channel_0 ... Channel_18:
        break;
    default:
        Loc_enuADC_Error_Status = ADC_InvalidChannel_No;
        break;
    }
    return Loc_enuADC_Error_Status;
}

static inline ADC_Error_Status_t check_Channel_Sampling_Time(Channel_Sampling_Time_t Copy_enuChannel_Sampling_Time)
{
    ADC_Error_Status_t Loc_enuADC_Error_Status = ADC_OK;
    switch (Copy_enuChannel_Sampling_Time)
    {
    case _3_cycles ... _480_cycles:
        break;
    default:
        Loc_enuADC_Error_Status = ADC_InvalidChannelSamplingTime;
        break;
    }
    return Loc_enuADC_Error_Status;
}

static inline ADC_Error_Status_t check_Injected_Auto(Injected_Auto_t Copy_enuInjected_Auto, CONT_t Copy_enuCONT, ADC_Reading_MODE_t Copy_enuADC_Reading_MODE, u8 Copy_u8Num_Of_Channels)
{
    ADC_Error_Status_t Loc_enuADC_Error_Status = ADC_OK;
    switch (Copy_enuInjected_Auto)
    {
    case Injected_Auto_Disable ... Injected_Auto_Enable:
        break;
    default:
        Loc_enuADC_Error_Status = ADC_InvalidInjected_Auto;
        break;
    }
    if (Loc_enuADC_Error_Status == ADC_OK && Copy_enuInjected_Auto == Injected_Auto_Enable && Copy_enuCONT == Continuous_conversion_mode)
    {
        Loc_enuADC_Error_Status = ADC_InvalidInjected_Auto_with_Continuous;
    }
    if (Loc_enuADC_Error_Status == ADC_OK && Copy_enuInjected_Auto == Injected_Auto_Enable && Copy_enuADC_Reading_MODE != ADC_MODE_DMA)
    {
        Loc_enuADC_Error_Status = ADC_InvalidInjected_Auto_with_Mode;
    }
    if (Loc_enuADC_Error_Status == ADC_OK && Copy_enuInjected_Auto == Injected_Auto_Enable && Copy_u8Num_Of_Channels == 0)
    {
        Loc_enuADC_Error_Status = ADC_InvalidInjected_Auto_with_Zero_Injected_Channels;
    }

    return Loc_enuADC_Error_Status;
}

static inline ADC_Error_Status_t check_Channels_cfg(u8 Copy_u8Num_Of_Channels, ADC_Channel_cfg_t *Ref_strChannels_cfg)
{
    ADC_Error_Status_t Loc_enuADC_Error_Status = ADC_OK;
    if (Copy_u8Num_Of_Channels != 0 && Ref_strChannels_cfg != nullptr)
    {
        for (u8 i = 0; i < Copy_u8Num_Of_Channels; i++)
        {
            Loc_enuADC_Error_Status = check_Channel_No(Ref_strChannels_cfg[i].Channel_No);
            if (Loc_enuADC_Error_Status == ADC_OK)
            {
                Loc_enuADC_Error_Status = check_Channel_Sampling_Time(Ref_strChannels_cfg[i].Channel_Sampling_Time);
                if (Loc_enuADC_Error_Status != ADC_OK)
                {
                    break;
                }
            }
            else
            {
                break;
            }
        }
    }
    return Loc_enuADC_Error_Status;
}

static inline ADC_Error_Status_t check_Conversion_Mode(CONT_t Copy_enuConversion_Mode, ADC_Reading_MODE_t Copy_enuADC_Reading_MODE)
{
    ADC_Error_Status_t Loc_enuADC_Error_Status = ADC_OK;
    switch (Copy_enuConversion_Mode)
    {
    case Single_conversion_mode ... Continuous_conversion_mode:
        break;
    default:
        Loc_enuADC_Error_Status = ADC_InvalidConversion_Mode;
        break;
    }
    if (Copy_enuADC_Reading_MODE == ADC_MODE_Runnable && Copy_enuConversion_Mode == Continuous_conversion_mode)
    {
        Loc_enuADC_Error_Status = ADC_InvalidRunnable_with_Continous;
    }
    if (Copy_enuADC_Reading_MODE == ADC_MODE_Interrupt && Copy_enuConversion_Mode == Continuous_conversion_mode)
    {
        Loc_enuADC_Error_Status = ADC_InvalidInterrupt_with_Continous;
    }
    return Loc_enuADC_Error_Status;
}

static inline ADC_Error_Status_t check_ADCPRE(ADCPRE_t Copy_ADCPRE, ADC_No_t Copy_enuADC_No)
{
    ADC_Error_Status_t Loc_enuADC_Error_Status = ADC_OK;
    u8 Loc_u8ADCPRE;
    switch (Copy_ADCPRE)
    {
    case PCLK2_by_2:
        Loc_u8ADCPRE = 2;
        break;
    case PCLK2_by_4:
        Loc_u8ADCPRE = 4;
        break;
    case PCLK2_by_6:
        Loc_u8ADCPRE = 6;
        break;
    case PCLK2_by_8:
        Loc_u8ADCPRE = 8;
        break;
    default:
        Loc_enuADC_Error_Status = ADC_InvalidADCPRE;
        break;
    }
    if (Loc_enuADC_Error_Status == ADC_OK)
    {
        u64 Loc_u64PeripheralCLK;
        RCC_enuGetPeripheralCLK(ADCS_peripheral[Copy_enuADC_No], &Loc_u64PeripheralCLK);

        if (Loc_u64PeripheralCLK / Loc_u8ADCPRE > ADCCLK_MAX_freq)
        {
            Loc_enuADC_Error_Status = ADC_ADCCLK_Exceed_Max;
        }
    }
    return Loc_enuADC_Error_Status;
}

static inline ADC_Error_Status_t check_ADC_cfg(ADC_cfg_t *const Ref_strADC_cfg)
{
    ADC_Error_Status_t Loc_enuADC_Error_Status = check_ADC_No(Ref_strADC_cfg->ADC_No);
    if (Loc_enuADC_Error_Status == ADC_OK)
    {
        Loc_enuADC_Error_Status = check_Resolution(Ref_strADC_cfg->Resolution);
    }
    if (Loc_enuADC_Error_Status == ADC_OK)
    {
        Loc_enuADC_Error_Status = check_Data_Alignment(Ref_strADC_cfg->Data_Alignment);
    }
    if (Loc_enuADC_Error_Status == ADC_OK)
    {
        Loc_enuADC_Error_Status = check_ADC_Reading_MODE(Ref_strADC_cfg->ADC_Reading_MODE);
    }
    if (Loc_enuADC_Error_Status == ADC_OK)
    {
        Loc_enuADC_Error_Status = check_Conversion_Mode(Ref_strADC_cfg->Conversion_Mode, Ref_strADC_cfg->ADC_Reading_MODE);
    }
    if (Loc_enuADC_Error_Status == ADC_OK)
    {
        Loc_enuADC_Error_Status = check_ADCPRE(Ref_strADC_cfg->ADCPRE, Ref_strADC_cfg->ADC_No);
    }
    if (Loc_enuADC_Error_Status == ADC_OK)
    {
        Loc_enuADC_Error_Status = check_Num_Of_Channels(Ref_strADC_cfg->Regular_Num_Of_Channels, Ref_strADC_cfg->Injected_Num_Of_Channels);
    }
    if (Loc_enuADC_Error_Status == ADC_OK)
    {
        Loc_enuADC_Error_Status = check_Channels_cfg(Ref_strADC_cfg->Regular_Num_Of_Channels, Ref_strADC_cfg->Regular_Channels_cfg);
    }
    if (Loc_enuADC_Error_Status == ADC_OK)
    {
        Loc_enuADC_Error_Status = check_Channels_cfg(Ref_strADC_cfg->Injected_Num_Of_Channels, Ref_strADC_cfg->Injected_Channels_cfg);
    }
    if (Loc_enuADC_Error_Status == ADC_OK)
    {
        Loc_enuADC_Error_Status = check_Injected_Auto(Ref_strADC_cfg->Injected_Auto, Ref_strADC_cfg->Conversion_Mode, Ref_strADC_cfg->ADC_Reading_MODE, Ref_strADC_cfg->Injected_Num_Of_Channels);
    }
    return Loc_enuADC_Error_Status;
}

static inline void set_Channel_Sampling_Time(ADC_No_t Copy_enuADC_No, u8 Copy_u8Num_Of_Channels, ADC_Channel_cfg_t *Ref_strChannels_cfg)
{
    u32 Loc_u32ADC_SMPR1 = ADCS[Copy_enuADC_No]->ADC_SMPR1;
    u32 Loc_u32ADC_SMPR2 = ADCS[Copy_enuADC_No]->ADC_SMPR2;
    for (u8 i = 0; i < Copy_u8Num_Of_Channels; i++)
    {
        switch (Ref_strChannels_cfg[i].Channel_No)
        {
        case Channel_0 ... Channel_9:
            Clear_Mask(Loc_u32ADC_SMPR2, Shift_Left(ADC_SMPR1_2_SMPx_MASK, Ref_strChannels_cfg[i].Channel_No * ADC_SMPR1_2_SMPx_bit_size));
            Set_Mask(Loc_u32ADC_SMPR2, Shift_Left(Ref_strChannels_cfg[i].Channel_Sampling_Time, Ref_strChannels_cfg[i].Channel_No * ADC_SMPR1_2_SMPx_bit_size));
            break;
        default:
            Clear_Mask(Loc_u32ADC_SMPR1, Shift_Left(ADC_SMPR1_2_SMPx_MASK, (Ref_strChannels_cfg[i].Channel_No - Channel_10) * ADC_SMPR1_2_SMPx_bit_size));
            Set_Mask(Loc_u32ADC_SMPR1, Shift_Left(Ref_strChannels_cfg[i].Channel_Sampling_Time, (Ref_strChannels_cfg[i].Channel_No - Channel_10) * ADC_SMPR1_2_SMPx_bit_size));
            break;
        }
    }
    ADCS[Copy_enuADC_No]->ADC_SMPR1 = Loc_u32ADC_SMPR1;
    ADCS[Copy_enuADC_No]->ADC_SMPR2 = Loc_u32ADC_SMPR2;
}

static inline void set_regular_sequence(ADC_No_t Copy_enuADC_No, u8 Copy_u8Num_Of_Channels, ADC_Channel_cfg_t *Ref_strChannels_cfg)
{
    if (Copy_u8Num_Of_Channels != 0)
    {
        u32 Loc_u32ADC_SQR3 = ADCS[Copy_enuADC_No]->ADC_SQR3;
        u32 Loc_u32ADC_SQR2 = ADCS[Copy_enuADC_No]->ADC_SQR2;
        u32 Loc_u32ADC_SQR1 = ADCS[Copy_enuADC_No]->ADC_SQR1;
        Clear_Mask(Loc_u32ADC_SQR1, Masking_Value(ADC_SQR1_L_MASK, ADC_SQR1_L));
        Set_Mask(Loc_u32ADC_SQR1, Masking_Value(Copy_u8Num_Of_Channels - 1, ADC_SQR1_L));
        for (u8 i = 0; i < Copy_u8Num_Of_Channels; i++)
        {
            switch (i)
            {
            case 0 ... 5:
                Clear_Mask(Loc_u32ADC_SQR3, Masking_Value(ADC_SQRx_SQ_MASK, i * ADC_SQRx_SQ_bit_size));
                Set_Mask(Loc_u32ADC_SQR3, Masking_Value(Ref_strChannels_cfg[i].Channel_No, i * ADC_SQRx_SQ_bit_size));
                break;
            case 6 ... 11:
                Clear_Mask(Loc_u32ADC_SQR2, Masking_Value(ADC_SQRx_SQ_MASK, (i - 6) * ADC_SQRx_SQ_bit_size));
                Set_Mask(Loc_u32ADC_SQR2, Masking_Value(Ref_strChannels_cfg[i].Channel_No, (i - 6) * ADC_SQRx_SQ_bit_size));
                break;
            default:
                Clear_Mask(Loc_u32ADC_SQR1, Masking_Value(ADC_SQRx_SQ_MASK, (i - 12) * ADC_SQRx_SQ_bit_size));
                Set_Mask(Loc_u32ADC_SQR1, Masking_Value(Ref_strChannels_cfg[i].Channel_No, (i - 12) * ADC_SQRx_SQ_bit_size));
                break;
            }
        }
        ADCS[Copy_enuADC_No]->ADC_SQR3 = Loc_u32ADC_SQR3;
        ADCS[Copy_enuADC_No]->ADC_SQR2 = Loc_u32ADC_SQR2;
        ADCS[Copy_enuADC_No]->ADC_SQR1 = Loc_u32ADC_SQR1;
    }
}

static inline void set_injected_sequence(ADC_No_t Copy_enuADC_No, u8 Copy_u8Num_Of_Channels, ADC_Channel_cfg_t *Ref_strChannels_cfg)
{
    if (Copy_u8Num_Of_Channels != 0)
    {
        u32 Loc_u32ADC_JSQR = ADCS[Copy_enuADC_No]->ADC_JSQR;
        Clear_Mask(Loc_u32ADC_JSQR, Masking_Value(ADC_JSQR_JL_MASK, ADC_JSQR_JL));
        Set_Mask(Loc_u32ADC_JSQR, Masking_Value(Copy_u8Num_Of_Channels - 1, ADC_JSQR_JL));
        for (u8 i = 0; i < Copy_u8Num_Of_Channels; i++)
        {
            Clear_Mask(Loc_u32ADC_JSQR, Masking_Value(ADC_JSQR_JSQ_MASK, (Injected_Channels_Count - Copy_u8Num_Of_Channels + i) * ADC_JSQR_JSQ_bit_size));
            Set_Mask(Loc_u32ADC_JSQR, Masking_Value(Ref_strChannels_cfg[i].Channel_No, (Injected_Channels_Count - Copy_u8Num_Of_Channels + i) * ADC_JSQR_JSQ_bit_size));
        }
        ADCS[Copy_enuADC_No]->ADC_JSQR = Loc_u32ADC_JSQR;
    }
}

ADC_Error_Status_t ADC_enuInit(ADC_cfg_t *const Ref_strADC_cfg)
{
    ADC_Error_Status_t Loc_enuADC_Error_Status = ADC_OK;
    if (Ref_strADC_cfg == nullptr)
    {
        Loc_enuADC_Error_Status = ADC_InvalidPtr;
    }
    if (Loc_enuADC_Error_Status == ADC_OK)
    {
        Loc_enuADC_Error_Status = check_ADC_cfg(Ref_strADC_cfg);
    }
    if (Loc_enuADC_Error_Status == ADC_OK)
    {
        // clear ADC on and SR Flags
        Clear_Bit(ADCS[Ref_strADC_cfg->ADC_No]->ADC_CR2, ADC_CR2_ADCON);
        Clear_Mask(ADCS[Ref_strADC_cfg->ADC_No]->ADC_SR, ADC_SR_MASK);

        // configure CR1
        u32 Loc_u32ADC_CR1 = ADCS[Ref_strADC_cfg->ADC_No]->ADC_CR1;
        Clear_Mask(Loc_u32ADC_CR1, ADC_CR1_MASK);
        Set_Mask(Loc_u32ADC_CR1, Masking_Value(Ref_strADC_cfg->Resolution, ADC_CR1_RES));
        if (Ref_strADC_cfg->Regular_Num_Of_Channels > 1 || Ref_strADC_cfg->Injected_Num_Of_Channels > 1)
        {
            Set_Bit(Loc_u32ADC_CR1, ADC_CR1_SCAN);
        }

        // configure CR2
        u32 Loc_u32ADC_CR2 = ADCS[Ref_strADC_cfg->ADC_No]->ADC_CR2;
        Clear_Mask(Loc_u32ADC_CR2, ADC_CR2_MASK);
        Set_Mask(Loc_u32ADC_CR2, Masking_Value(Ref_strADC_cfg->Data_Alignment, ADC_CR2_ALIGN));
        Set_Mask(Loc_u32ADC_CR2, Masking_Value(Ref_strADC_cfg->Conversion_Mode, ADC_CR2_CONT));

        // Configure CCR
        u32 Loc_u32ADC_CCR = *ADC_CCR;
        Clear_Mask(Loc_u32ADC_CCR, ADC_CCR_MASK);
        Set_Mask(Loc_u32ADC_CCR, Masking_Value(Ref_strADC_cfg->ADCPRE, ADC_CCR_ADCPRE));

        // configure SMPR1/2
        set_Channel_Sampling_Time(Ref_strADC_cfg->ADC_No, Ref_strADC_cfg->Regular_Num_Of_Channels, Ref_strADC_cfg->Regular_Channels_cfg);
        set_Channel_Sampling_Time(Ref_strADC_cfg->ADC_No, Ref_strADC_cfg->Injected_Num_Of_Channels, Ref_strADC_cfg->Injected_Channels_cfg);

        // configure sequence
        set_regular_sequence(Ref_strADC_cfg->ADC_No, Ref_strADC_cfg->Regular_Num_Of_Channels, Ref_strADC_cfg->Regular_Channels_cfg);
        set_injected_sequence(Ref_strADC_cfg->ADC_No, Ref_strADC_cfg->Injected_Num_Of_Channels, Ref_strADC_cfg->Injected_Channels_cfg);

        // configure ADC_Reading_MODE
        switch (Ref_strADC_cfg->ADC_Reading_MODE)
        {
        case ADC_MODE_Runnable:
            if (Ref_strADC_cfg->Regular_Num_Of_Channels > 0)
            {
                Set_Bit(Loc_u32ADC_CR1, ADC_CR1_DISCEN);
                Set_Bit(Loc_u32ADC_CR2, ADC_CR2_EOCS);
            }
            break;
        case ADC_MODE_Interrupt:
            if (Ref_strADC_cfg->Regular_Num_Of_Channels > 0)
            {
                Set_Bit(Loc_u32ADC_CR1, ADC_CR1_DISCEN);
                Set_Bit(Loc_u32ADC_CR2, ADC_CR2_EOCS);
                Set_Bit(Loc_u32ADC_CR1, ADC_CR1_EOCIE);
            }
            if (Ref_strADC_cfg->Injected_Num_Of_Channels > 0)
            {
                Set_Bit(Loc_u32ADC_CR1, ADC_CR1_JEOCIE);
            }
            break;
        default:
            if (Ref_strADC_cfg->Regular_Num_Of_Channels > 0)
            {
                Set_Bit(Loc_u32ADC_CR2, ADC_CR2_DMA);
                if (Ref_strADC_cfg->Conversion_Mode == Continuous_conversion_mode)
                {
                    Set_Bit(Loc_u32ADC_CR2, ADC_CR2_DDS);
                }
            }
            if (Ref_strADC_cfg->Injected_Num_Of_Channels > 0)
            {
                Set_Bit(Loc_u32ADC_CR1, ADC_CR1_JEOCIE);
                if (Ref_strADC_cfg->Injected_Auto == Injected_Auto_Enable)
                {
                    Set_Bit(Loc_u32ADC_CR1, ADC_CR1_JAUTO);
                }
            }

            break;
        }

        ADCS[Ref_strADC_cfg->ADC_No]->ADC_CR2 = Loc_u32ADC_CR2;
        ADCS[Ref_strADC_cfg->ADC_No]->ADC_CR1 = Loc_u32ADC_CR1;
        *ADC_CCR = Loc_u32ADC_CCR;
        // set ADC ON back
        Set_Bit(ADCS[Ref_strADC_cfg->ADC_No]->ADC_CR2, ADC_CR2_ADCON);

        // copying cfg
        ADCS_cfg[Ref_strADC_cfg->ADC_No] = *Ref_strADC_cfg;
        Init_State[Ref_strADC_cfg->ADC_No] = Init_Done;
        Regular_Current_Idx[Ref_strADC_cfg->ADC_No] = 0;
    }

    return Loc_enuADC_Error_Status;
}

ADC_Error_Status_t ADC_enuStartRegularConversion(ADC_No_t Copy_enuADC_No)
{
    ADC_Error_Status_t Loc_enuADC_Error_Status = check_ADC_No(Copy_enuADC_No);

    if (Loc_enuADC_Error_Status == ADC_OK && Init_State[Copy_enuADC_No] != Init_Done)
    {
        Loc_enuADC_Error_Status = ADC_NotInitialized;
    }
    if (Loc_enuADC_Error_Status == ADC_OK && Regular_Conv_State[Copy_enuADC_No] == Busy)
    {
        Loc_enuADC_Error_Status = ADC_RegularBusy;
    }
    if (Loc_enuADC_Error_Status == ADC_OK && ADCS_cfg[Copy_enuADC_No].Regular_Num_Of_Channels == 0)
    {
        Loc_enuADC_Error_Status = ADC_NoRegularChannels;
    }
    if (Loc_enuADC_Error_Status == ADC_OK)
    {
        Set_Bit(ADCS[Copy_enuADC_No]->ADC_CR2, ADC_CR2_SWSTART);
        Regular_Conv_State[Copy_enuADC_No] = Busy;
    }

    return Loc_enuADC_Error_Status;
}

ADC_Error_Status_t ADC_enuStartInjectedConversion(ADC_No_t Copy_enuADC_No)
{
    ADC_Error_Status_t Loc_enuADC_Error_Status = check_ADC_No(Copy_enuADC_No);

    if (Loc_enuADC_Error_Status == ADC_OK && Init_State[Copy_enuADC_No] != Init_Done)
    {
        Loc_enuADC_Error_Status = ADC_NotInitialized;
    }
    if (Loc_enuADC_Error_Status == ADC_OK && Injected_Conv_State[Copy_enuADC_No] == Busy)
    {
        Loc_enuADC_Error_Status = ADC_InjectedBusy;
    }
    if (Loc_enuADC_Error_Status == ADC_OK && ADCS_cfg[Copy_enuADC_No].Injected_Num_Of_Channels == 0)
    {
        Loc_enuADC_Error_Status = ADC_NoInjectedChannels;
    }
    if (Loc_enuADC_Error_Status == ADC_OK && ADCS_cfg[Copy_enuADC_No].Injected_Auto == Injected_Auto_Enable)
    {
        Loc_enuADC_Error_Status = ADC_InvalidStartWithInjectedAuto;
    }
    if (Loc_enuADC_Error_Status == ADC_OK)
    {
        Set_Bit(ADCS[Copy_enuADC_No]->ADC_CR2, ADC_CR2_JSWSTART);
        Injected_Conv_State[Copy_enuADC_No] = Busy;
    }

    return Loc_enuADC_Error_Status;
}

enum
{
    Flag_Not_Active,
    Flag_Active
};

void ADC_vRunnable(void)
{
    for (u8 Loc_u8ADC = 0; Loc_u8ADC < ADC_Count; Loc_u8ADC++)
    {
        if (ADCS_cfg[Loc_u8ADC].ADC_Reading_MODE == ADC_MODE_Runnable && Init_State[Loc_u8ADC] == Init_Done)
        {
            if (Regular_Conv_State[Loc_u8ADC] == Busy && Get_bit(ADCS[Loc_u8ADC]->ADC_SR, ADC_SR_EOC) == Flag_Active)
            {
                Regular_Data[Loc_u8ADC][Regular_Current_Idx[Loc_u8ADC]] = ADCS[Loc_u8ADC]->ADC_DR;
                if (ADCS_cfg[Loc_u8ADC].Data_Alignment == Left_Alignment)
                {
                    switch (ADCS_cfg[Loc_u8ADC].Resolution)
                    {
                    case _12_Bit_:
                        Left_Shift(Regular_Data[Loc_u8ADC][Regular_Current_Idx[Loc_u8ADC]], _12_Bit_);
                        break;
                    case _10_Bit_:
                        Left_Shift(Regular_Data[Loc_u8ADC][Regular_Current_Idx[Loc_u8ADC]], _10_Bit_);
                        break;
                    case _8_Bit_:
                        Left_Shift(Regular_Data[Loc_u8ADC][Regular_Current_Idx[Loc_u8ADC]], _8_Bit_);
                        break;
                    default:
                        Regular_Data[Loc_u8ADC][Regular_Current_Idx[Loc_u8ADC]] = Shift_Right(Regular_Data[Loc_u8ADC][Regular_Current_Idx[Loc_u8ADC]], 2);
                        break;
                    }
                }
                Regular_Current_Idx[Loc_u8ADC] = (Regular_Current_Idx[Loc_u8ADC] + 1) % ADCS_cfg[Loc_u8ADC].Regular_Num_Of_Channels;
                Set_Bit(ADCS[Loc_u8ADC]->ADC_CR2, ADC_CR2_SWSTART);
            }
            if (Injected_Conv_State[Loc_u8ADC] == Busy && Get_bit(ADCS[Loc_u8ADC]->ADC_SR, ADC_SR_JEOC) == Flag_Active)
            {
                for (u8 i = 0; i < ADCS_cfg[Loc_u8ADC].Injected_Num_Of_Channels; i++)
                {
                    switch (i)
                    {
                    case 0:
                        Injected_Data[Loc_u8ADC][i] = ADCS[Loc_u8ADC]->ADC_JDR1;
                        break;
                    case 1:
                        Injected_Data[Loc_u8ADC][i] = ADCS[Loc_u8ADC]->ADC_JDR2;
                        break;
                    case 2:
                        Injected_Data[Loc_u8ADC][i] = ADCS[Loc_u8ADC]->ADC_JDR3;
                        break;
                    default:
                        Injected_Data[Loc_u8ADC][i] = ADCS[Loc_u8ADC]->ADC_JDR4;
                        break;
                    }
                }
                Clear_Bit(ADCS[Loc_u8ADC]->ADC_SR, ADC_SR_JEOC);
                Set_Bit(ADCS[Loc_u8ADC]->ADC_CR2, ADC_CR2_JSWSTART);
            }
        }
    }
}

ADC_Error_Status_t ADC_enuStopRegularConversion(ADC_No_t Copy_enuADC_No)
{
    ADC_Error_Status_t Loc_enuADC_Error_Status = check_ADC_No(Copy_enuADC_No);
    if (Loc_enuADC_Error_Status == ADC_OK && Init_State[Copy_enuADC_No] != Init_Done)
    {
        Loc_enuADC_Error_Status = ADC_NotInitialized;
    }
    if (Loc_enuADC_Error_Status == ADC_OK && Regular_Conv_State[Copy_enuADC_No] == Avaliable)
    {
        Loc_enuADC_Error_Status = ADC_RegularAlreadyStop;
    }
    if (Loc_enuADC_Error_Status == ADC_OK)
    {
        Regular_Conv_State[Copy_enuADC_No] = Avaliable;
        Regular_Current_Idx[Copy_enuADC_No] = 0;
    }
    return Loc_enuADC_Error_Status;
}

ADC_Error_Status_t ADC_enuStopInjectedConversion(ADC_No_t Copy_enuADC_No)
{
    ADC_Error_Status_t Loc_enuADC_Error_Status = check_ADC_No(Copy_enuADC_No);
    if (Loc_enuADC_Error_Status == ADC_OK && Init_State[Copy_enuADC_No] != Init_Done)
    {
        Loc_enuADC_Error_Status = ADC_NotInitialized;
    }
    if (Loc_enuADC_Error_Status == ADC_OK && Injected_Conv_State[Copy_enuADC_No] == Avaliable)
    {
        Loc_enuADC_Error_Status = ADC_InjectedAlreadyStop;
    }
    if (Loc_enuADC_Error_Status == ADC_OK)
    {
        Injected_Conv_State[Copy_enuADC_No] = Avaliable;
    }
    return Loc_enuADC_Error_Status;
}

ADC_Error_Status_t ADC_enuGetRegularData(ADC_No_t Copy_enuADC_No, Channel_No_t Copy_enuChannel_No, u16 *Ref_u16Data)
{
    ADC_Error_Status_t Loc_enuADC_Error_Status = check_ADC_No(Copy_enuADC_No);
    if (Loc_enuADC_Error_Status == ADC_OK)
    {
        Loc_enuADC_Error_Status = check_Channel_No(Copy_enuChannel_No);
    }
    if (Loc_enuADC_Error_Status == ADC_OK && Ref_u16Data == nullptr)
    {
        Loc_enuADC_Error_Status = ADC_InvalidPtr;
    }
    if (Loc_enuADC_Error_Status == ADC_OK && Init_State[Copy_enuADC_No] != Init_Done)
    {
        Loc_enuADC_Error_Status = ADC_NotInitialized;
    }
    if (Loc_enuADC_Error_Status == ADC_OK)
    {
        u8 Loc_u8foundflag = 0;
        for (u8 i = 0; i < ADCS_cfg[Copy_enuADC_No].Regular_Num_Of_Channels; i++)
        {
            if (ADCS_cfg[Copy_enuADC_No].Regular_Channels_cfg[i].Channel_No == Copy_enuChannel_No)
            {
                *Ref_u16Data = Regular_Data[Copy_enuADC_No][i];
                Loc_u8foundflag = 1;
                break;
            }
        }
        if (!Loc_u8foundflag)
        {
            Loc_enuADC_Error_Status = ADC_InvalidChannel_No;
        }
    }

    return Loc_enuADC_Error_Status;
}

ADC_Error_Status_t ADC_enuGetInjectedData(ADC_No_t Copy_enuADC_No, Channel_No_t Copy_enuChannel_No, u16 *Ref_u16Data)
{
    ADC_Error_Status_t Loc_enuADC_Error_Status = check_ADC_No(Copy_enuADC_No);
    if (Loc_enuADC_Error_Status == ADC_OK)
    {
        Loc_enuADC_Error_Status = check_Channel_No(Copy_enuChannel_No);
    }
    if (Loc_enuADC_Error_Status == ADC_OK && Ref_u16Data == nullptr)
    {
        Loc_enuADC_Error_Status = ADC_InvalidPtr;
    }
    if (Loc_enuADC_Error_Status == ADC_OK && Init_State[Copy_enuADC_No] != Init_Done)
    {
        Loc_enuADC_Error_Status = ADC_NotInitialized;
    }
    if (Loc_enuADC_Error_Status == ADC_OK)
    {
        u8 Loc_u8foundflag = 0;
        for (u8 i = 0; i < ADCS_cfg[Copy_enuADC_No].Injected_Num_Of_Channels; i++)
        {
            if (ADCS_cfg[Copy_enuADC_No].Injected_Channels_cfg[i].Channel_No == Copy_enuChannel_No)
            {
                *Ref_u16Data = Injected_Data[Copy_enuADC_No][i];
                Loc_u8foundflag = 1;
                break;
            }
        }
        if (!Loc_u8foundflag)
        {
            Loc_enuADC_Error_Status = ADC_InvalidChannel_No;
        }
    }

    return Loc_enuADC_Error_Status;
}

static ptr2fun Regular_CallBack[ADC_Count] = {nullptr};
static ptr2fun Injected_CallBack[ADC_Count] = {nullptr};

ADC_Error_Status_t ADC_enuSetRegularCallBack(ADC_No_t Copy_enuADC_No, ptr2fun Ref_CallBack)
{
    ADC_Error_Status_t Loc_enuADC_Error_Status = check_ADC_No(Copy_enuADC_No);
    if (Loc_enuADC_Error_Status == ADC_OK && Ref_CallBack == nullptr)
    {
        Loc_enuADC_Error_Status = ADC_InvalidPtr;
    }
    if (Loc_enuADC_Error_Status == ADC_OK)
    {
        Regular_CallBack[Copy_enuADC_No] = Ref_CallBack;
    }
    return Loc_enuADC_Error_Status;
}

ADC_Error_Status_t ADC_enuSetInjectedCallBack(ADC_No_t Copy_enuADC_No, ptr2fun Ref_CallBack)
{
    ADC_Error_Status_t Loc_enuADC_Error_Status = check_ADC_No(Copy_enuADC_No);
    if (Loc_enuADC_Error_Status == ADC_OK && Ref_CallBack == nullptr)
    {
        Loc_enuADC_Error_Status = ADC_InvalidPtr;
    }
    if (Loc_enuADC_Error_Status == ADC_OK)
    {
        Injected_CallBack[Copy_enuADC_No] = Ref_CallBack;
    }
    return Loc_enuADC_Error_Status;
}

void ADC_IRQHandler(void)
{
    for (u8 Loc_u8ADC = 0; Loc_u8ADC < ADC_Count; Loc_u8ADC++)
    {
        if (Init_State[Loc_u8ADC] == Init_Done && ADCS_cfg[Loc_u8ADC].ADC_Reading_MODE != ADC_MODE_Runnable)
        {
            if (ADCS_cfg[Loc_u8ADC].ADC_Reading_MODE == ADC_MODE_Interrupt &&
                Regular_Conv_State[Loc_u8ADC] == Busy &&
                Get_bit(ADCS[Loc_u8ADC]->ADC_SR, ADC_SR_EOC) == Flag_Active)
            {
                Regular_Data[Loc_u8ADC][Regular_Current_Idx[Loc_u8ADC]] = ADCS[Loc_u8ADC]->ADC_DR;
                if (ADCS_cfg[Loc_u8ADC].Data_Alignment == Left_Alignment)
                {
                    switch (ADCS_cfg[Loc_u8ADC].Resolution)
                    {
                    case _12_Bit_:
                        Left_Shift(Regular_Data[Loc_u8ADC][Regular_Current_Idx[Loc_u8ADC]], _12_Bit_);
                        break;
                    case _10_Bit_:
                        Left_Shift(Regular_Data[Loc_u8ADC][Regular_Current_Idx[Loc_u8ADC]], _10_Bit_);
                        break;
                    case _8_Bit_:
                        Left_Shift(Regular_Data[Loc_u8ADC][Regular_Current_Idx[Loc_u8ADC]], _8_Bit_);
                        break;
                    default:
                        Regular_Data[Loc_u8ADC][Regular_Current_Idx[Loc_u8ADC]] = Shift_Right(Regular_Data[Loc_u8ADC][Regular_Current_Idx[Loc_u8ADC]], 2);
                        break;
                    }
                }
                Regular_Current_Idx[Loc_u8ADC] = (Regular_Current_Idx[Loc_u8ADC] + 1) % ADCS_cfg[Loc_u8ADC].Regular_Num_Of_Channels;
                Set_Bit(ADCS[Loc_u8ADC]->ADC_CR2, ADC_CR2_SWSTART);

                if (Regular_CallBack[Loc_u8ADC] != nullptr)
                {
                    Regular_CallBack[Loc_u8ADC]();
                }
            }


            if ((Injected_Conv_State[Loc_u8ADC] == Busy || ADCS_cfg[Loc_u8ADC].Injected_Auto == Injected_Auto_Enable) &&
                Get_bit(ADCS[Loc_u8ADC]->ADC_SR, ADC_SR_JEOC) == Flag_Active)
            {
                for (u8 i = 0; i < ADCS_cfg[Loc_u8ADC].Injected_Num_Of_Channels; i++)
                {
                    switch (i)
                    {
                    case 0:
                        Injected_Data[Loc_u8ADC][i] = ADCS[Loc_u8ADC]->ADC_JDR1;
                        break;
                    case 1:
                        Injected_Data[Loc_u8ADC][i] = ADCS[Loc_u8ADC]->ADC_JDR2;
                        break;
                    case 2:
                        Injected_Data[Loc_u8ADC][i] = ADCS[Loc_u8ADC]->ADC_JDR3;
                        break;
                    default:
                        Injected_Data[Loc_u8ADC][i] = ADCS[Loc_u8ADC]->ADC_JDR4;
                        break;
                    }
                }
                Clear_Bit(ADCS[Loc_u8ADC]->ADC_SR, ADC_SR_JEOC);

                if (ADCS_cfg[Loc_u8ADC].Injected_Auto != Injected_Auto_Enable && Injected_Conv_State[Loc_u8ADC] == Busy)
                {
                    Set_Bit(ADCS[Loc_u8ADC]->ADC_CR2, ADC_CR2_JSWSTART);
                }

                if (Injected_CallBack[Loc_u8ADC] != nullptr)
                {
                    Injected_CallBack[Loc_u8ADC]();
                }
            }
        }
    }
}