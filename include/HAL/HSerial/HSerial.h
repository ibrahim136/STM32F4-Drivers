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
    HSerial_InvalidPINConf,
    HSerial_InvalidDMAConf,
    

    HSerial_TransmitterNotUsed,
    HSerial_ReceiverNotUsed,

    HSerial_DMA_TransmitterNotUsed,
    HSerial_DMA_ReceiverNotUsed,

    HSerial_InvalidCbf_Type,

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

typedef enum
{
    UART1_TX_PA9,
    UART1_TX_PB6,
    UART2_TX_PA2,
    UART2_TX_PD5,
    UART6_TX_PA11,
    UART6_TX_PC6,
    UART_TX_Count,
    UART_TX_NotUsed
} UART_TX_Pin_t;

typedef enum
{
    UART1_RX_PA10,
    UART1_RX_PB7,
    UART2_RX_PA3,
    UART2_RX_PD6,
    UART6_RX_PA12,
    UART6_RX_PC7,
    UART_RX_Count,
    UART_RX_NotUsed
} UART_RX_Pin_t;

typedef enum
{
    SPI1_SCK_PA5,
    SPI1_SCK_PB3,
    SPI2_SCK_PB10,
    SPI2_SCK_PB13,
    SPI2_SCK_PD3,
    SPI3_SCK_PB3,
    SPI3_SCK_PC10,
    SPI4_SCK_PE2,
    SPI4_SCK_PE12,
    SPI_SCK_Count
} SPI_SCK_Pin_t;

typedef enum
{
    SPI1_MISO_PA6,
    SPI1_MISO_PB4,
    SPI2_MISO_PB14,
    SPI2_MISO_PC2,
    SPI3_MISO_PB4,
    SPI3_MISO_PC11,
    SPI4_MISO_PE5,
    SPI4_MISO_PE13,
    SPI_MISO_Count,
    SPI_MISO_NotUsed
} SPI_MISO_Pin_t;

typedef enum
{
    SPI1_MOSI_PA7,
    SPI1_MOSI_PB5,
    SPI2_MOSI_PB15,
    SPI2_MOSI_PC3,
    SPI3_MOSI_PB5,
    SPI3_MOSI_PC12,
    SPI3_MOSI_PD6,
    SPI4_MOSI_PE6,
    SPI4_MOSI_PE14,
    SPI_MOSI_Count,
    SPI_MOSI_NotUsed
} SPI_MOSI_Pin_t;

typedef enum
{
    SPI1_NSS_PA4,
    SPI1_NSS_PA15,
    SPI2_NSS_PB9,
    SPI2_NSS_PB12,
    SPI3_NSS_PA4,
    SPI3_NSS_PA15,
    SPI4_NSS_PE4,
    SPI4_NSS_PE11,
    SPI_NSS_Count,
    SPI_NSS_NotUsed
} SPI_NSS_Pin_t;

typedef struct{
    UART_TX_Pin_t TX;
    UART_RX_Pin_t RX;
}UART_PIN_Config_t;

typedef struct{
    SPI_MOSI_Pin_t MOSI;
    SPI_MISO_Pin_t MISO;
    SPI_SCK_Pin_t SCK;
    SPI_NSS_Pin_t NSS;

}SPI_PIN_Config_t;
///////////////////////
typedef enum{
    UART1_TX_DMA2_S7_C4,
    UART2_TX_DMA1_S6_C4,
    UART6_TX_DMA2_S6_C5,
    UART6_TX_DMA2_S7_C5,
    UART_TX_DMA_Count,
    UART_TX_DMA_NotUsed

}UART_DMA_TX_t;

typedef enum{
    UART1_RX_DMA2_S2_C4,
    UART1_RX_DMA2_S5_C4,
    UART2_RX_DMA1_S5_C4,
    UART6_RX_DMA2_S1_C5,
    UART6_RX_DMA2_S2_C5,
    UART_RX_DMA_Count,
    UART_RX_DMA_NotUsed
}UART_DMA_RX_t;

typedef enum{
    SPI1_TX_DMA2_S3_C3,
    SPI1_TX_DMA2_S5_C3,
    SPI2_TX_DMA1_S4_C0,
    SPI3_TX_DMA1_S5_C0,
    SPI3_TX_DMA1_S7_C0,
    SPI4_TX_DMA2_S1_C4,
    SPI4_TX_DMA2_S4_C5,
    SPI_TX_DMA_Count,
    SPI_TX_DMA_NotUsed,
}SPI_DMA_TX_t;

typedef enum{
    SPI1_RX_DMA2_S0_C3,
    SPI1_RX_DMA2_S2_C3,
    SPI2_RX_DMA1_S3_C0,
    SPI3_RX_DMA1_S0_C0,
    SPI3_RX_DMA1_S2_C0,
    SPI4_RX_DMA2_S0_C4,
    SPI4_RX_DMA2_S3_C5,
    SPI_RX_DMA_Count,
    SPI_RX_DMA_NotUsed
    
}SPI_DMA_RX_t;

typedef struct{
    UART_DMA_TX_t TX;
    UART_DMA_RX_t RX;
}UART_DMA_Config_t;

typedef struct{
    SPI_DMA_TX_t TX;
    SPI_DMA_RX_t RX;
}SPI_DMA_Config_t;

typedef struct
{
    Bus_t Bus;
    union{
        UART_NO_t UART_No;
        SPI_No_t SPI_No;
    };
    union{
        UART_PIN_Config_t UART_PINs;
        SPI_PIN_Config_t SPI_PINs;
    };
    union{
        UART_DMA_Config_t UART_DMA;
        SPI_DMA_Config_t SPI_DMA;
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

typedef enum{
    HSerial_TXCbf,
    HSerial_RXCbf
}HSerial_Cbf_Type;

typedef struct HSerial_inst_s HSerial_inst_t;

typedef HSerial_Error_Status_t (*SendRecievePtr2fun)
(const HSerial_inst_t *HSerialInst, HSerial_Buffer_t *Buff);

typedef HSerial_Error_Status_t (*SetCbfPtr2fun)
(const HSerial_inst_t *HSerialInst, ptr2fun cbf,HSerial_Cbf_Type Cbf_Type);

struct HSerial_inst_s
{
    const SendRecievePtr2fun SendBuffer;
    const SendRecievePtr2fun RecvBuffer;
    const SendRecievePtr2fun SendBufferDMA;
    const SendRecievePtr2fun RecvBufferDMA;
    const SetCbfPtr2fun SetCbf;  
};


HSerial_Error_Status_t HSerial_Init_CreateInstance(HSerial_cfg_t *cfg, const HSerial_inst_t **inst);


#endif