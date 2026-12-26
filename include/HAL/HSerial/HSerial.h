#ifndef HSerial_H
#define HSerial_H
#include "STD_types.h"
#include "UART_types.h"
#include "SPI_types.h"



typedef enum
{
    BUS_UART,
    BUS_SPI,
    BUS_Count
} Bus_t;

typedef enum
{
    HSerial_OK,
    HSerial_InvalidBus,
    HSerial_InvalidPtr,

    HSerial_UART_InvalidParam,
    HSerial_UART_InvalidUART_NO,
    HSerial_UART_InvalidParity,
    HSerial_UART_InvalidDataSize,
    HSerial_UART_InvalidOverSampling,
    HSerial_UART_InvalidBreak,
    HSerial_UART_InvalidReciever,
    HSerial_UART_InvalidTransmitter,
    HSerial_UART_InvalidStopBit,
    HSerial_UART_InvalidZeroBaudRate,
    HSerial_UART_InvalidPtr,
    HSerial_UART_InvalidInterruptFlags,

    HSerial_UART_InvalidDMAState,
    HSerial_UART_AlreadyDMATEnabled,
    HSerial_UART_AlreadyDMATDisabled,
    HSerial_UART_AlreadyDMAREnabled,
    HSerial_UART_AlreadyDMARDisabled,

    HSerial_UART_Invalidcbf_Type,

    HSerial_UART_Busy,
    HSerial_UART_NO_DATA,
    HSerial_UART_Invalidcbf,

    HSerial_SPI_Busy,

    HSerial_SPI_InvalidSPINo,
    HSerial_SPI_InvalidPtr,
    HSerial_SPI_InvalidMasterSlaveMode,
    HSerial_SPI_InvalidDFF,
    HSerial_SPI_InvalidCPHA,
    HSerial_SPI_InvalidCPOL,
    HSerial_SPI_InvalidBR,
    HSerial_SPI_InvalidLSBFIRST,
    HSerial_SPI_InvalidCRC,
    HSerial_SPI_InvalidSPI_NSS_Mode,
    HSerial_SPI_InvalidTransmiteData,

    HSerial_SPI_InvalidDMAState,
    HSerial_SPI_AlreadyDMATEnabled,
    HSerial_SPI_AlreadyDMATDisabled,
    HSerial_SPI_AlreadyDMAREnabled,
    HSerial_SPI_AlreadyDMARDisabled,


    HSerial_RCC_Timeout,
    HSerial_RCC_InvalidParam,
    HSerial_RCC_ClockInUse,
    HSerial_RCC_CLKDisabled,
    HSerial_RCC_PLLEnabled,
    HSerial_RCC_InvalidPLLDivisiors,
    HSerial_RCC_PLLSRCDisabled,
    HSerial_RCC_InvalidPtr
} HSerial_Error_Status_t;

typedef struct
{
    Bus_t Bus;
    union{
        UART_NO_t UART_No;
        SPI_No_t SPI_No;
    };
    union
    {
        UART_cfg_t UART_cfg;
        SPI_cfg_t SPI_cfg;
    };
} HSerial_cfg_t;


typedef struct
{
    u16 *buffer;
    u64 size;
}HSerial_Buffer_t;


typedef struct HSerial_inst_s HSerial_inst_t;

typedef HSerial_Error_Status_t (*SendRecievePtr2fun)
(const HSerial_inst_t *HSerialInst, HSerial_Buffer_t *Buff);

struct HSerial_inst_s
{
    const SendRecievePtr2fun SendBuffer;
    const SendRecievePtr2fun RecvBuffer;
    const SendRecievePtr2fun SendBufferDMA;
    const SendRecievePtr2fun RecvBufferDMA;
    const ptr2fun SetCbf;  
};


HSerial_Error_Status_t HSerial_Init_CreateInstance(HSerial_cfg_t *cfg, const HSerial_inst_t **inst);

#endif