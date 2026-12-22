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
#define ADCCLK_MAX_freq (36000000UL)


// ADC_CR1 bits
#define ADC_CR1_RES 24
#define ADC_CR1_EOCIE 5
#define ADC_CR1_JEOCIE 7
#define ADC_CR1_SCAN 8
#define ADC_CR1_DISCEN 11
#define ADC_CR1_DISCNUM 13
#define ADC_CR1_JAUTO 10
// ADC_CR1 Masks
#define ADC_CR1_RES_MASK (0x3UL<<ADC_CR1_RES)
#define ADC_CR1_DISCNUM_MASK (0x7UL<<ADC_CR1_DISCNUM)
#define ADC_CR1_MASK (0x7C0FFE0UL)



// ADC_CR2 bits
#define ADC_CR2_ADCON 0
#define ADC_CR2_CONT 1
#define ADC_CR2_ALIGN 11
#define ADC_CR2_DMA 8
#define ADC_CR2_DDS 9
#define ADC_CR2_EOCS 10
#define ADC_CR2_SWSTART  30
#define ADC_CR2_JSWSTART 22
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
#define ADC_SR_JEOC 2
// ADC_SR Masks
#define ADC_SR_MASK (0x3FUL)

//ADC_SMPR1/2 Masks
#define ADC_SMPR1_2_SMPx_MASK (0x7UL)
#define ADC_SMPR1_2_SMPx_bit_size (3)

//ADC_SQR1 bits
#define ADC_SQR1_L (20)
#define ADC_SQR1_L_MASK (0xFUL)

//ADC_SQRx Masks
#define ADC_SQRx_SQ_MASK (0x1FUL)
#define ADC_SQRx_SQ_bit_size (5)


//ADC_JSQR bits
#define ADC_JSQR_JL (20)
#define ADC_JSQR_JL_MASK (0x3UL)
//ADC_JSQR Masks
#define ADC_JSQR_JSQ_MASK (0x1FUL)
#define ADC_JSQR_JSQ_bit_size (5)

#define Left_Shift(reg,value) ((reg)>>= 4+value*2)

#endif