#ifndef ADC_H
#define ADC_H

#include "STD_types.h"

typedef enum
{
    ADC_OK,
    ADC_InvalidADC_No,
    ADC_InvalidResolution,
    ADC_InvalidEOCIE,
    ADC_InvalidData_Alignment,
    ADC_InvalidConversion_Mode,
    ADC_InvalidADCPRE,
    ADC_InvalidPtr,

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
    EOCIE_disable,
    EOCIE_enable
}EOCIE_t;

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

typedef struct{
    ADC_No_t ADC_No;
    Resolution_t Resolution;
    EOCIE_t EOCIE;
    Data_Alignment_t Data_Alignment;
    CONT_t Conversion_Mode;
    ADCPRE_t ADCPRE;
}ADC_cfg_t;

ADC_Error_Status_t ADC_enuInit(ADC_cfg_t* Ref_strADC_cfg);

#endif