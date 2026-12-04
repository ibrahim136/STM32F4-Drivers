#ifndef SPI_Priv_H
#define SPI_Priv_H

#include "STD_types.h"
#include "Bit_math.h"

typedef struct{
    volatile u32 SPI_CR1;
    volatile u32 SPI_CR2;
    volatile u32 SPI_SR;
    volatile u32 SPI_DR;
    volatile u32 SPI_CRCPR;
    volatile u32 SPI_RXCRCR;
    volatile u32 SPI_TXCRCR;
    volatile u32 SPI_I2SCFGR;
    volatile u32 SPI_I2SPR;
}SPI_reg_t;


#define SPI_1_BASE ((volatile u32 *)(0x40013000UL))
#define SPI_2_BASE ((volatile u32 *)(0x40003800UL))
#define SPI_3_BASE ((volatile u32 *)(0x40003C00UL))
#define SPI_4_BASE ((volatile u32 *)(0x40013400UL))

#define SPI_1_reg ((volatile SPI_reg_t*)(SPI_1_BASE))
#define SPI_2_reg ((volatile SPI_reg_t*)(SPI_2_BASE))
#define SPI_3_reg ((volatile SPI_reg_t*)(SPI_3_BASE))
#define SPI_4_reg ((volatile SPI_reg_t*)(SPI_4_BASE))


// SPI_CR1 bits
#define SPI_CR1_CPHA 0
#define SPI_CR1_CPOL 1
#define SPI_CR1_MSTR 2
#define SPI_CR1_BR 3
#define SPI_CR1_SPE 6
#define SPI_CR1_LSBFIRST 7
#define SPI_CR1_SSI 8
#define SPI_CR1_SSM 9
#define SPI_CR1_DFF 11
#define SPI_CR1_CRCEN 13

//SPI_CR1 Masks
#define SPI_CR1_BR_MASK (0x7UL<<SPI_CR1_BR)
#define SPI_CR1_MASK (0xFFFFUL)

//SPI_CR2 bits
#define SPI_CR2_RXDMAEN 0
#define SPI_CR2_TXDMAEN 1
#define SPI_CR2_SSOE 2
#define SPI_CR2_RXNEIE 6
#define SPI_CR2_TXEIE 7

//SPI_CR1 Masks
#define SPI_CR2_MASK (0xF7UL)

//SPI_SR bits
#define SPI_SR_RXNE 0
#define SPI_SR_TXE 1
#define SPI_SR_BSY 7




#define FULL_u8 (0xFFUL)
#define MSB_8Bits_Of16bit (0xFF00UL)

#endif