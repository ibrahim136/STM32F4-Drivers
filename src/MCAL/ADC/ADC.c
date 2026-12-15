#include "ADC_priv.h"
#include "ADC.h"

#include "STD_types.h"

static volatile ADC_reg_t * const ADCS[ADC_Count] = {ADC1_reg};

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

static inline ADC_Error_Status_t check_EOCIE(EOCIE_t Copy_enuEOCIE)
{
    ADC_Error_Status_t Loc_enuADC_Error_Status = ADC_OK;
    switch (Copy_enuEOCIE)
    {
    case EOCIE_disable ... EOCIE_enable:
        break;
    default:
        Loc_enuADC_Error_Status = ADC_InvalidEOCIE;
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

static inline ADC_Error_Status_t check_Conversion_Mode(CONT_t Copy_Conversion_Mode)
{
    ADC_Error_Status_t Loc_enuADC_Error_Status = ADC_OK;
    switch (Copy_Conversion_Mode)
    {
    case Single_conversion_mode ... Continuous_conversion_mode:
        break;
    default:
        Loc_enuADC_Error_Status = ADC_InvalidConversion_Mode;
        break;
    }
    return Loc_enuADC_Error_Status;
}

static inline ADC_Error_Status_t check_ADCPRE(ADCPRE_t Copy_ADCPRE)
{
    ADC_Error_Status_t Loc_enuADC_Error_Status = ADC_OK;
    switch (Copy_ADCPRE)
    {
    case PCLK2_by_2 ... PCLK2_by_8:
        break;
    default:
        Loc_enuADC_Error_Status = ADC_InvalidADCPRE;
        break;
    }
    return Loc_enuADC_Error_Status;
}

static inline ADC_Error_Status_t check_ADC_cfg(ADC_cfg_t * const Ref_strADC_cfg)
{
    ADC_Error_Status_t Loc_enuADC_Error_Status = check_ADC_No(Ref_strADC_cfg->ADC_No);
    if (Loc_enuADC_Error_Status == ADC_OK)
    {
        Loc_enuADC_Error_Status = check_Resolution(Ref_strADC_cfg->Resolution);
    }
    if (Loc_enuADC_Error_Status == ADC_OK)
    {
        Loc_enuADC_Error_Status = check_EOCIE(Ref_strADC_cfg->EOCIE);
    }
    if (Loc_enuADC_Error_Status == ADC_OK){
        Loc_enuADC_Error_Status = check_Data_Alignment(Ref_strADC_cfg->Data_Alignment);
    }
    if (Loc_enuADC_Error_Status == ADC_OK){
        Loc_enuADC_Error_Status = check_Conversion_Mode(Ref_strADC_cfg->Conversion_Mode);
    }
    if (Loc_enuADC_Error_Status == ADC_OK){
        Loc_enuADC_Error_Status = check_ADCPRE(Ref_strADC_cfg->ADCPRE);
    }
    if (Loc_enuADC_Error_Status == ADC_OK){
        
    }
    return Loc_enuADC_Error_Status;
}

ADC_Error_Status_t ADC_enuInit(ADC_cfg_t * const Ref_strADC_cfg)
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
    if (Loc_enuADC_Error_Status == ADC_OK){
        // clear ADC on and SR Flags
        Clear_Bit(ADCS[Ref_strADC_cfg->ADC_No]->ADC_CR2,ADC_CR2_ADCON);
        Clear_Mask(ADCS[Ref_strADC_cfg->ADC_No]->ADC_SR,ADC_SR_MASK);
        //configure CR1
        u32 Loc_u32ADC_CR1 = ADCS[Ref_strADC_cfg->ADC_No]->ADC_CR1;
        Clear_Mask(Loc_u32ADC_CR1,ADC_CR1_MASK);
        Set_Mask(Loc_u32ADC_CR1,Masking_Value(Ref_strADC_cfg->Resolution,ADC_CR1_RES));
        Set_Mask(Loc_u32ADC_CR1,Masking_Value(Ref_strADC_cfg->EOCIE,ADC_CR1_EOCIE));
        

        ADCS[Ref_strADC_cfg->ADC_No]->ADC_CR1= Loc_u32ADC_CR1;
        
        //configure CR2
        u32 Loc_u32ADC_CR2 = ADCS[Ref_strADC_cfg->ADC_No]->ADC_CR2;
        Clear_Mask(Loc_u32ADC_CR2,ADC_CR2_MASK);
        Set_Mask(Loc_u32ADC_CR2,Masking_Value(Ref_strADC_cfg->Data_Alignment,ADC_CR2_ALIGN));
        Set_Mask(Loc_u32ADC_CR2,Masking_Value(Ref_strADC_cfg->Conversion_Mode,ADC_CR2_CONT));
        
        
        
        
        
        ADCS[Ref_strADC_cfg->ADC_No]->ADC_CR2= Loc_u32ADC_CR2;
        
        
        //Configure CCR
        u32 Loc_u32ADC_CCR = *ADC_CCR;
        Clear_Mask(Loc_u32ADC_CCR,ADC_CCR_MASK);
        Set_Mask(Loc_u32ADC_CCR,Masking_Value(Ref_strADC_cfg->ADCPRE,ADC_CCR_ADCPRE));

        *ADC_CCR = Loc_u32ADC_CCR;
        //set ADC ON back
        Set_Bit(ADCS[Ref_strADC_cfg->ADC_No]->ADC_CR2,ADC_CR2_ADCON);
    }


    return Loc_enuADC_Error_Status;
}