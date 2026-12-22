#ifndef ADC_H
#define ADC_H

#include "STD_types.h"

#define Regular_Channels_Count (16)
#define Injected_Channels_Count (4)

typedef void (*ptr2fn) (void);

typedef enum
{
    ADC_OK,
    ADC_InvalidADC_No,
    ADC_InvalidResolution,
    ADC_InvalidData_Alignment,
    ADC_InvalidConversion_Mode,
    ADC_InvalidADCPRE,
    ADC_ADCCLK_Exceed_Max,
    ADC_InvalidADC_Reading_MODE,
    ADC_InvalidChannelSamplingTime,
    ADC_InvalidNum_Of_Channels,
    ADC_InvalidRegular_Num_Of_Channels,
    ADC_InvalidInjected_Num_Of_Channels,
    ADC_InvalidChannel_No,
    ADC_InvalidRunnable_with_Continous,
    ADC_InvalidInterrupt_with_Continous,
    ADC_InvalidPtr,
    ADC_InvalidInjected_Auto,
    ADC_InvalidInjected_Auto_with_Mode,
    ADC_InvalidInjected_Auto_with_Continuous,
    ADC_InvalidInjected_Auto_with_Zero_Injected_Channels,


    ADC_NotInitialized,
    ADC_NoRegularChannels,
    ADC_RegularBusy,
    ADC_InjectedBusy,
    ADC_NoInjectedChannels,
    ADC_InvalidStartWithInjectedAuto,

    ADC_RegularAlreadyStop,
    ADC_InjectedAlreadyStop


} ADC_Error_Status_t;

typedef enum{
    ADC_1,
    ADC_Count
}ADC_No_t;

typedef enum{
    _12_Bit_,
    _10_Bit_,
    _8_Bit_,
    _6_Bit_
}Resolution_t;



typedef enum{
    Right_Alignment,
    Left_Alignment
}Data_Alignment_t;

typedef enum{
    Single_conversion_mode,
    Continuous_conversion_mode
}CONT_t;

typedef enum{
    PCLK2_by_2,
    PCLK2_by_4,
    PCLK2_by_6,
    PCLK2_by_8
}ADCPRE_t;

typedef enum{
    ADC_MODE_Runnable,
    ADC_MODE_Interrupt,
    ADC_MODE_DMA,
}ADC_Reading_MODE_t;

typedef enum{
    Channel_0,
    Channel_1,
    Channel_2,
    Channel_3,
    Channel_4,
    Channel_5,
    Channel_6,
    Channel_7,
    Channel_8,
    Channel_9,
    Channel_10,
    Channel_11,
    Channel_12,
    Channel_13,
    Channel_14,
    Channel_15,
    Channel_16,
    Channel_17,
    Channel_18
}Channel_No_t;

typedef enum{
    _3_cycles,
    _15_cycles,
    _28_cycles,
    _56_cycles,
    _84_cycles,
    _112_cycles,
    _144_cycles,
    _480_cycles
}Channel_Sampling_Time_t;

typedef enum{
    Injected_Auto_Disable,
    Injected_Auto_Enable
}Injected_Auto_t;

typedef struct{
    Channel_No_t Channel_No;
    Channel_Sampling_Time_t Channel_Sampling_Time;
}ADC_Channel_cfg_t;

typedef struct{
    ADC_No_t ADC_No;
    Resolution_t Resolution;
    Data_Alignment_t Data_Alignment;
    CONT_t Conversion_Mode;
    ADCPRE_t ADCPRE;
    ADC_Reading_MODE_t ADC_Reading_MODE;
    u8 Regular_Num_Of_Channels;
    ADC_Channel_cfg_t Regular_Channels_cfg[Regular_Channels_Count];
    u8 Injected_Num_Of_Channels;
    ADC_Channel_cfg_t Injected_Channels_cfg[Injected_Channels_Count];
    Injected_Auto_t Injected_Auto;
}ADC_cfg_t;



ADC_Error_Status_t ADC_enuInit(ADC_cfg_t* Ref_strADC_cfg);
ADC_Error_Status_t ADC_enuStartRegularConversion(ADC_No_t Copy_enuADC_No);
ADC_Error_Status_t ADC_enuStartInjectedConversion(ADC_No_t Copy_enuADC_No);
ADC_Error_Status_t ADC_enuStopRegularConversion(ADC_No_t Copy_enuADC_No);
ADC_Error_Status_t ADC_enuStopInjectedConversion(ADC_No_t Copy_enuADC_No);
ADC_Error_Status_t ADC_enuGetRegularData(ADC_No_t Copy_enuADC_No, Channel_No_t Copy_enuChannel_No, u16 *Ref_u16Data);
ADC_Error_Status_t ADC_enuGetInjectedData(ADC_No_t Copy_enuADC_No, Channel_No_t Copy_enuChannel_No, u16 *Ref_u16Data);
ADC_Error_Status_t ADC_enuSetRegularCallBack(ADC_No_t Copy_enuADC_No, ptr2fn Ref_CallBack);
ADC_Error_Status_t ADC_enuSetInjectedCallBack(ADC_No_t Copy_enuADC_No, ptr2fn Ref_CallBack);

void ADC_vRunnable(void); //providing runnable to be used in HAL or APP layer
#endif