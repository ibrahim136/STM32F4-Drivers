#ifndef ADC_Priv_H
#define ADC_Priv_H
#include "STD_types.h"
#include "Bit_math.h"

typedef struct{
    volatile u32 ADC_SR;
    volatile u32 ADC_CR1;
    volatile u32 ADC_CR2;
    volatile u32 ADC_SMPR1;
    volatile u32 ADC_SMPR2;
    volatile u32 ADC_JOFR1;
    volatile u32 ADC_JOFR2;
    volatile u32 ADC_JOFR3;
    volatile u32 ADC_JOFR4;
    volatile u32 ADC_HTR;
    volatile u32 ADC_LTR;
    volatile u32 ADC_SQR1;
    volatile u32 ADC_SQR2;
    volatile u32 ADC_SQR3;
    volatile u32 ADC_JSQR;
    volatile u32 ADC_JDR1;
    volatile u32 ADC_JDR2;
    volatile u32 ADC_JDR3;
    volatile u32 ADC_JDR4;
    volatile u32 ADC_DR;
}ADC_reg_t;

#define ADC1_BASE ((volatile u32* )0x40012000)
#define ADC1_reg ((volatile ADC_reg_t*)ADC1_BASE)
#define ADC_CCR ((volatile u32*)(0x40012000+0x304))

// ADC_CR1 bits
#define ADC_CR1_RES 24
#define ADC_CR1_EOCIE 5
// ADC_CR1 Masks
#define ADC_CR1_RES_MASK (0x3UL<<ADC_CR1_RES)
#define ADC_CR1_MASK (0x7C0FFE0UL)



// ADC_CR2 bits
#define ADC_CR2_ADCON 0
#define ADC_CR2_CONT 1
#define ADC_CR2_ALIGN 11
// ADC_CR2 Masks
#define ADC_CR2_MASK (0x7F7F0F03UL)


// ADC_CCR bits
#define ADC_CCR_ADCPRE 16
#define ADC_CCR_TSVREFE 23
// ADC_CCR Masks
#define ADC_CCR_ADCPRE_MASK (0x3UL<<ADC_CCR_ADCPRE)
#define ADC_CCR_MASK (0xC30000UL)


// ADC_SR bits
#define ADC_SR_EOC 1
// ADC_SR Masks
#define ADC_SR_MASK (0x3FUL)

#endif