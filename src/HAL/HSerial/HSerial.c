#include "HSerial.h"
#include "rcc.h"
#include "GPIO.h"
#include "UART.h"
#include "SPI.h"
#include "NVIC.h"
#include "DMA.h"

typedef enum
{
    Idle,
    Busy
} State_t;

typedef struct
{
    HSerial_inst_t pub;
    HSerial_cfg_t cfg;
    volatile ptr2fun TXcbfun;
    volatile ptr2fun RXcbfun;
    volatile State_t TX_State;
    volatile State_t RX_State;
    volatile u64 TX_Index;
    volatile u64 RX_Index;
    volatile HSerial_Buffer_t TX_Buffer;
    volatile HSerial_Buffer_t RX_Buffer;
} HSerial_Internal_t;

static HSerial_Error_Status_t HSerial_enuSendBuffer(const HSerial_inst_t *Ref_strHSerialInst, HSerial_Buffer_t *Ref_strHSerialBuffer);
static HSerial_Error_Status_t HSerial_enuRecvBuffer(const HSerial_inst_t *Ref_strHSerialInst, HSerial_Buffer_t *Ref_strHSerialBuffer);
static HSerial_Error_Status_t HSerial_enuSetCbf(const HSerial_inst_t *HSerialInst, ptr2fun cbf, HSerial_Cbf_Type Cbf_Type);
static HSerial_Error_Status_t SendBufferDMA(const HSerial_inst_t *Ref_strHSerialInst, HSerial_Buffer_t *Ref_strHSerialBuffer);
static HSerial_Error_Status_t RecvBufferDMA(const HSerial_inst_t *Ref_strHSerialInst, HSerial_Buffer_t *Ref_strHSerialBuffer);

static HSerial_Internal_t HSerial_Pool[UART_Count + SPI_Count] = {
    [0 ...(UART_Count + SPI_Count - 1)] =
        {.pub = {.SendBuffer = HSerial_enuSendBuffer,
                 .RecvBuffer = HSerial_enuRecvBuffer,
                 .SetCbf = HSerial_enuSetCbf,
                 .SendBufferDMA = SendBufferDMA,
                 .RecvBufferDMA = RecvBufferDMA}}};
static const Peripheral_t Pheripheral_Busses[UART_Count + SPI_Count] =
    {Peripheral_USART1,
     Peripheral_USART2,
     Peripheral_USART6,
     Peripheral_SPI1,
     Peripheral_SPI2,
     Peripheral_SPI3,
     Peripheral_SPI4};
typedef struct
{
    GPIO_Port_t port;
    GPIO_PIN_Number_t pin;
    GPIO_PIN_Alernative_Func_t af;
    u8 bus_idx;
} HSerial_PinInfo_t;

static const Peripheral_t GPIO_RCC_Clocks[GPIO_Count] =
    {
        [GPIO_PORTA] = Peripheral_GPIOA,
        [GPIO_PORTB] = Peripheral_GPIOB,
        [GPIO_PORTC] = Peripheral_GPIOC,
        [GPIO_PORTD] = Peripheral_GPIOD,
        [GPIO_PORTE] = Peripheral_GPIOE,
        [GPIO_PORTH] = Peripheral_GPIOH};

static const HSerial_PinInfo_t UART_TX_Map[UART_TX_Count] =
    {
        [UART1_TX_PA9] = {GPIO_PORTA, PIN9, AF7, UART1},
        [UART1_TX_PB6] = {GPIO_PORTB, PIN6, AF7, UART1},
        [UART2_TX_PA2] = {GPIO_PORTA, PIN2, AF7, UART2},
        [UART2_TX_PD5] = {GPIO_PORTD, PIN5, AF7, UART2},
        [UART6_TX_PA11] = {GPIO_PORTA, PIN11, AF8, UART6},
        [UART6_TX_PC6] = {GPIO_PORTC, PIN6, AF8, UART6}};

static const HSerial_PinInfo_t UART_RX_Map[UART_RX_Count] =
    {
        [UART1_RX_PA10] = {GPIO_PORTA, PIN10, AF7, UART1},
        [UART1_RX_PB7] = {GPIO_PORTB, PIN7, AF7, UART1},
        [UART2_RX_PA3] = {GPIO_PORTA, PIN3, AF7, UART2},
        [UART2_RX_PD6] = {GPIO_PORTD, PIN6, AF7, UART2},
        [UART6_RX_PA12] = {GPIO_PORTA, PIN12, AF8, UART6},
        [UART6_RX_PC7] = {GPIO_PORTC, PIN7, AF8, UART6}};

static const HSerial_PinInfo_t SPI_SCK_Map[SPI_SCK_Count] =
    {
        [SPI1_SCK_PA5] = {GPIO_PORTA, PIN5, AF5, UART_Count + SPI_1},
        [SPI1_SCK_PB3] = {GPIO_PORTB, PIN3, AF5, UART_Count + SPI_1},
        [SPI2_SCK_PB10] = {GPIO_PORTB, PIN10, AF5, UART_Count + SPI_2},
        [SPI2_SCK_PB13] = {GPIO_PORTB, PIN13, AF5, UART_Count + SPI_2},
        [SPI2_SCK_PD3] = {GPIO_PORTD, PIN3, AF5, UART_Count + SPI_2},
        [SPI3_SCK_PB3] = {GPIO_PORTB, PIN3, AF6, UART_Count + SPI_3},
        [SPI3_SCK_PC10] = {GPIO_PORTC, PIN10, AF6, UART_Count + SPI_3},
        [SPI4_SCK_PE2] = {GPIO_PORTE, PIN2, AF5, UART_Count + SPI_4},
        [SPI4_SCK_PE12] = {GPIO_PORTE, PIN12, AF5, UART_Count + SPI_4}};

static const HSerial_PinInfo_t SPI_MISO_Map[SPI_MISO_Count] =
    {
        [SPI1_MISO_PA6] = {GPIO_PORTA, PIN6, AF5, UART_Count + SPI_1},
        [SPI1_MISO_PB4] = {GPIO_PORTB, PIN4, AF5, UART_Count + SPI_1},
        [SPI2_MISO_PB14] = {GPIO_PORTB, PIN14, AF5, UART_Count + SPI_2},
        [SPI2_MISO_PC2] = {GPIO_PORTC, PIN2, AF5, UART_Count + SPI_2},
        [SPI3_MISO_PB4] = {GPIO_PORTB, PIN4, AF6, UART_Count + SPI_3},
        [SPI3_MISO_PC11] = {GPIO_PORTC, PIN11, AF6, UART_Count + SPI_3},
        [SPI4_MISO_PE5] = {GPIO_PORTE, PIN5, AF5, UART_Count + SPI_4},
        [SPI4_MISO_PE13] = {GPIO_PORTE, PIN13, AF5, UART_Count + SPI_4}};

static const HSerial_PinInfo_t SPI_MOSI_Map[SPI_MOSI_Count] =
    {
        [SPI1_MOSI_PA7] = {GPIO_PORTA, PIN7, AF5, UART_Count + SPI_1},
        [SPI1_MOSI_PB5] = {GPIO_PORTB, PIN5, AF5, UART_Count + SPI_1},
        [SPI2_MOSI_PB15] = {GPIO_PORTB, PIN15, AF5, UART_Count + SPI_2},
        [SPI2_MOSI_PC3] = {GPIO_PORTC, PIN3, AF5, UART_Count + SPI_2},
        [SPI3_MOSI_PB5] = {GPIO_PORTB, PIN5, AF6, UART_Count + SPI_3},
        [SPI3_MOSI_PC12] = {GPIO_PORTC, PIN12, AF6, UART_Count + SPI_3},
        [SPI3_MOSI_PD6] = {GPIO_PORTD, PIN6, AF5, UART_Count + SPI_3},
        [SPI4_MOSI_PE6] = {GPIO_PORTE, PIN6, AF5, UART_Count + SPI_4},
        [SPI4_MOSI_PE14] = {GPIO_PORTE, PIN14, AF5, UART_Count + SPI_4}};

static const HSerial_PinInfo_t SPI_NSS_Map[SPI_NSS_Count] =
    {
        [SPI1_NSS_PA4] = {GPIO_PORTA, PIN4, AF5, UART_Count + SPI_1},
        [SPI1_NSS_PA15] = {GPIO_PORTA, PIN15, AF5, UART_Count + SPI_1},
        [SPI2_NSS_PB9] = {GPIO_PORTB, PIN9, AF5, UART_Count + SPI_2},
        [SPI2_NSS_PB12] = {GPIO_PORTB, PIN12, AF5, UART_Count + SPI_2},
        [SPI3_NSS_PA4] = {GPIO_PORTA, PIN4, AF6, UART_Count + SPI_3},
        [SPI3_NSS_PA15] = {GPIO_PORTA, PIN15, AF6, UART_Count + SPI_3},
        [SPI4_NSS_PE4] = {GPIO_PORTE, PIN4, AF5, UART_Count + SPI_4},
        [SPI4_NSS_PE11] = {GPIO_PORTE, PIN11, AF5, UART_Count + SPI_4}};
static const NVIC_IRQ_t Peripheral_IRQs[UART_Count + SPI_Count] =
    {
        NVIC_IRQ_USART1,
        NVIC_IRQ_USART2,
        NVIC_IRQ_USART6,
        NVIC_IRQ_SPI1,
        NVIC_IRQ_SPI2,
        NVIC_IRQ_SPI3,
        NVIC_IRQ_SPI4};

typedef struct
{
    DMA_No_t DMA_No;
    Stream_No_t Stream_No;
    DMA_Channel_No_t Channel_No;
    NVIC_IRQ_t NVIC_IRQ;
    u8 bus_idx;
} HSerial_DMA_Conf_t;

static const HSerial_DMA_Conf_t UART_DMA_TX[UART_TX_DMA_Count] =
    {
        [UART1_TX_DMA2_S7_C4] = {.DMA_No = DMA_2, .Stream_No = Stream_7, .Channel_No = DMA_Channel_4, .NVIC_IRQ = NVIC_IRQ_DMA2_Stream7, .bus_idx = UART1},
        [UART2_TX_DMA1_S6_C4] = {.DMA_No = DMA_1, .Stream_No = Stream_6, .Channel_No = DMA_Channel_4, .NVIC_IRQ = NVIC_IRQ_DMA1_Stream6, .bus_idx = UART2},
        [UART6_TX_DMA2_S6_C5] = {.DMA_No = DMA_2, .Stream_No = Stream_6, .Channel_No = DMA_Channel_5, .NVIC_IRQ = NVIC_IRQ_DMA2_Stream6, .bus_idx = UART6},
        [UART6_TX_DMA2_S7_C5] = {.DMA_No = DMA_2, .Stream_No = Stream_7, .Channel_No = DMA_Channel_5, .NVIC_IRQ = NVIC_IRQ_DMA2_Stream7, .bus_idx = UART6}};

static const HSerial_DMA_Conf_t UART_DMA_RX[UART_RX_DMA_Count] =
    {
        [UART1_RX_DMA2_S2_C4] = {.DMA_No = DMA_2, .Stream_No = Stream_2, .Channel_No = DMA_Channel_4, .NVIC_IRQ = NVIC_IRQ_DMA2_Stream2, .bus_idx = UART1},
        [UART1_RX_DMA2_S5_C4] = {.DMA_No = DMA_2, .Stream_No = Stream_5, .Channel_No = DMA_Channel_4, .NVIC_IRQ = NVIC_IRQ_DMA2_Stream5, .bus_idx = UART1},
        [UART2_RX_DMA1_S5_C4] = {.DMA_No = DMA_1, .Stream_No = Stream_5, .Channel_No = DMA_Channel_4, .NVIC_IRQ = NVIC_IRQ_DMA1_Stream5, .bus_idx = UART2},
        [UART6_RX_DMA2_S1_C5] = {.DMA_No = DMA_2, .Stream_No = Stream_1, .Channel_No = DMA_Channel_5, .NVIC_IRQ = NVIC_IRQ_DMA2_Stream1, .bus_idx = UART6},
        [UART6_RX_DMA2_S2_C5] = {.DMA_No = DMA_2, .Stream_No = Stream_2, .Channel_No = DMA_Channel_5, .NVIC_IRQ = NVIC_IRQ_DMA2_Stream2, .bus_idx = UART6}};

static const HSerial_DMA_Conf_t SPI_DMA_TX[SPI_TX_DMA_Count] =
    {
        [SPI1_TX_DMA2_S3_C3] = {.DMA_No = DMA_2, .Stream_No = Stream_3, .Channel_No = DMA_Channel_3, .NVIC_IRQ = NVIC_IRQ_DMA2_Stream3, .bus_idx = UART_Count + SPI_1},
        [SPI1_TX_DMA2_S5_C3] = {.DMA_No = DMA_2, .Stream_No = Stream_5, .Channel_No = DMA_Channel_3, .NVIC_IRQ = NVIC_IRQ_DMA2_Stream5, .bus_idx = UART_Count + SPI_1},
        [SPI2_TX_DMA1_S4_C0] = {.DMA_No = DMA_1, .Stream_No = Stream_4, .Channel_No = DMA_Channel_0, .NVIC_IRQ = NVIC_IRQ_DMA1_Stream4, .bus_idx = UART_Count + SPI_2},
        [SPI3_TX_DMA1_S5_C0] = {.DMA_No = DMA_1, .Stream_No = Stream_5, .Channel_No = DMA_Channel_0, .NVIC_IRQ = NVIC_IRQ_DMA1_Stream5, .bus_idx = UART_Count + SPI_3},
        [SPI3_TX_DMA1_S7_C0] = {.DMA_No = DMA_1, .Stream_No = Stream_7, .Channel_No = DMA_Channel_0, .NVIC_IRQ = NVIC_IRQ_DMA1_Stream7, .bus_idx = UART_Count + SPI_3},
        [SPI4_TX_DMA2_S1_C4] = {.DMA_No = DMA_2, .Stream_No = Stream_1, .Channel_No = DMA_Channel_4, .NVIC_IRQ = NVIC_IRQ_DMA2_Stream1, .bus_idx = UART_Count + SPI_4},
        [SPI4_TX_DMA2_S4_C5] = {.DMA_No = DMA_2, .Stream_No = Stream_4, .Channel_No = DMA_Channel_5, .NVIC_IRQ = NVIC_IRQ_DMA2_Stream4, .bus_idx = UART_Count + SPI_4}};

static const HSerial_DMA_Conf_t SPI_DMA_RX[SPI_RX_DMA_Count] =
    {
        [SPI1_RX_DMA2_S0_C3] = {.DMA_No = DMA_2, .Stream_No = Stream_0, .Channel_No = DMA_Channel_3, .NVIC_IRQ = NVIC_IRQ_DMA2_Stream0, .bus_idx = UART_Count + SPI_1},
        [SPI1_RX_DMA2_S2_C3] = {.DMA_No = DMA_2, .Stream_No = Stream_2, .Channel_No = DMA_Channel_3, .NVIC_IRQ = NVIC_IRQ_DMA2_Stream2, .bus_idx = UART_Count + SPI_1},
        [SPI2_RX_DMA1_S3_C0] = {.DMA_No = DMA_1, .Stream_No = Stream_3, .Channel_No = DMA_Channel_0, .NVIC_IRQ = NVIC_IRQ_DMA1_Stream3, .bus_idx = UART_Count + SPI_2},
        [SPI3_RX_DMA1_S0_C0] = {.DMA_No = DMA_1, .Stream_No = Stream_0, .Channel_No = DMA_Channel_0, .NVIC_IRQ = NVIC_IRQ_DMA1_Stream0, .bus_idx = UART_Count + SPI_3},
        [SPI3_RX_DMA1_S2_C0] = {.DMA_No = DMA_1, .Stream_No = Stream_2, .Channel_No = DMA_Channel_0, .NVIC_IRQ = NVIC_IRQ_DMA1_Stream2, .bus_idx = UART_Count + SPI_3},
        [SPI4_RX_DMA2_S0_C4] = {.DMA_No = DMA_2, .Stream_No = Stream_0, .Channel_No = DMA_Channel_4, .NVIC_IRQ = NVIC_IRQ_DMA2_Stream0, .bus_idx = UART_Count + SPI_4},
        [SPI4_RX_DMA2_S3_C5] = {.DMA_No = DMA_2, .Stream_No = Stream_3, .Channel_No = DMA_Channel_5, .NVIC_IRQ = NVIC_IRQ_DMA2_Stream3, .bus_idx = UART_Count + SPI_4}};

static inline HSerial_Error_Status_t check_BUS(Bus_t Copy_enuBUS)
{
    HSerial_Error_Status_t Loc_enuHSerial_Error_Status = HSerial_OK;
    switch (Copy_enuBUS)
    {
    case BUS_UART ... BUS_Count - 1:
        break;
    default:
        Loc_enuHSerial_Error_Status = HSerial_InvalidBus;
        break;
    }
    return Loc_enuHSerial_Error_Status;
}

static inline HSerial_Error_Status_t UART_to_HSerial_Error(UART_Error_Status_t Copy_enuUART_Error_Status)
{
    HSerial_Error_Status_t Loc_enuHSerial_Error_Status;
    switch (Copy_enuUART_Error_Status)
    {
    case UART_OK:
        Loc_enuHSerial_Error_Status = HSerial_OK;
        break;
    case UART_InvalidParam:
        Loc_enuHSerial_Error_Status = HSerial_UART_InvalidParam;
        break;
    case UART_InvalidUART_NO:
        Loc_enuHSerial_Error_Status = HSerial_UART_InvalidUART_NO;
        break;
    case UART_InvalidParity:
        Loc_enuHSerial_Error_Status = HSerial_UART_InvalidParity;
        break;
    case UART_InvalidDataSize:
        Loc_enuHSerial_Error_Status = HSerial_UART_InvalidDataSize;
        break;
    case UART_InvalidOverSampling:
        Loc_enuHSerial_Error_Status = HSerial_UART_InvalidOverSampling;
        break;
    case UART_InvalidReciever:
        Loc_enuHSerial_Error_Status = HSerial_UART_InvalidReciever;
        break;
    case UART_InvalidTransmitter:
        Loc_enuHSerial_Error_Status = HSerial_UART_InvalidTransmitter;
        break;
    case UART_InvalidStopBit:
        Loc_enuHSerial_Error_Status = HSerial_UART_InvalidStopBit;
        break;
    case UART_InvalidZeroBaudRate:
        Loc_enuHSerial_Error_Status = HSerial_UART_InvalidZeroBaudRate;
        break;
    case UART_InvalidPtr:
        Loc_enuHSerial_Error_Status = HSerial_UART_InvalidPtr;
        break;
    case UART_InvalidInterruptFlags:
        Loc_enuHSerial_Error_Status = HSerial_UART_InvalidInterruptFlags;
        break;
    case UART_InvalidDMAState:
        Loc_enuHSerial_Error_Status = HSerial_UART_InvalidDMAState;
        break;
    case UART_AlreadyDMATEnabled:
        Loc_enuHSerial_Error_Status = HSerial_UART_AlreadyDMATEnabled;
        break;
    case UART_AlreadyDMATDisabled:
        Loc_enuHSerial_Error_Status = HSerial_UART_AlreadyDMATDisabled;
        break;
    case UART_AlreadyDMAREnabled:
        Loc_enuHSerial_Error_Status = HSerial_UART_AlreadyDMAREnabled;
        break;
    case UART_AlreadyDMARDisabled:
        Loc_enuHSerial_Error_Status = HSerial_UART_AlreadyDMARDisabled;
        break;
    case UART_Invalidcbf_Type:
        Loc_enuHSerial_Error_Status = HSerial_UART_Invalidcbf_Type;
        break;
    case UART_Busy:
        Loc_enuHSerial_Error_Status = HSerial_UART_Busy;
        break;
    default:
        Loc_enuHSerial_Error_Status = HSerial_UART_NO_DATA;
        break;
    }
    return Loc_enuHSerial_Error_Status;
}

static inline HSerial_Error_Status_t SPI_to_HSerial_Error(SPI_Error_Status_t Copy_enuSPI_Error_Status)
{
    HSerial_Error_Status_t Loc_enuHSerial_Error_Status;
    switch (Copy_enuSPI_Error_Status)
    {
    case SPI_OK:
        Loc_enuHSerial_Error_Status = HSerial_OK;
        break;
    case SPI_Busy:
        Loc_enuHSerial_Error_Status = HSerial_SPI_Busy;
        break;
    case SPI_InvalidSPINo:
        Loc_enuHSerial_Error_Status = HSerial_SPI_InvalidSPINo;
        break;
    case SPI_InvalidPtr:
        Loc_enuHSerial_Error_Status = HSerial_SPI_InvalidPtr;
        break;
    case SPI_InvalidMasterSlaveMode:
        Loc_enuHSerial_Error_Status = HSerial_SPI_InvalidMasterSlaveMode;
        break;
    case SPI_InvalidDFF:
        Loc_enuHSerial_Error_Status = HSerial_SPI_InvalidDFF;
        break;
    case SPI_InvalidCPHA:
        Loc_enuHSerial_Error_Status = HSerial_SPI_InvalidCPHA;
        break;
    case SPI_InvalidCPOL:
        Loc_enuHSerial_Error_Status = HSerial_SPI_InvalidCPOL;
        break;
    case SPI_InvalidBR:
        Loc_enuHSerial_Error_Status = HSerial_SPI_InvalidBR;
        break;
    case SPI_InvalidLSBFIRST:
        Loc_enuHSerial_Error_Status = HSerial_SPI_InvalidLSBFIRST;
        break;
    case SPI_InvalidCRC:
        Loc_enuHSerial_Error_Status = HSerial_SPI_InvalidCRC;
        break;
    case SPI_InvalidSPI_NSS_Mode:
        Loc_enuHSerial_Error_Status = HSerial_SPI_InvalidSPI_NSS_Mode;
        break;
    case SPI_InvalidTransmiteData:
        Loc_enuHSerial_Error_Status = HSerial_SPI_InvalidTransmiteData;
        break;
    case SPI_InvalidDMAState:
        Loc_enuHSerial_Error_Status = HSerial_SPI_InvalidDMAState;
        break;
    case SPI_AlreadyDMATEnabled:
        Loc_enuHSerial_Error_Status = HSerial_SPI_AlreadyDMATEnabled;
        break;
    case SPI_AlreadyDMATDisabled:
        Loc_enuHSerial_Error_Status = HSerial_SPI_AlreadyDMATDisabled;
        break;
    case SPI_AlreadyDMAREnabled:
        Loc_enuHSerial_Error_Status = HSerial_SPI_AlreadyDMAREnabled;
        break;
    default:
        Loc_enuHSerial_Error_Status = HSerial_SPI_AlreadyDMARDisabled;
        break;
    }
    return Loc_enuHSerial_Error_Status;
}

static inline HSerial_Error_Status_t RCC_to_HSerial_Error(RCC_Error_Status_t Copy_enuRCC_Error_Status)
{
    HSerial_Error_Status_t Loc_enuHSerial_Error_Status;
    switch (Copy_enuRCC_Error_Status)
    {
    case RCC_OK:
        Loc_enuHSerial_Error_Status = HSerial_OK;
        break;
    case RCC_Timeout:
        Loc_enuHSerial_Error_Status = HSerial_RCC_Timeout;
        break;
    case RCC_InvalidParam:
        Loc_enuHSerial_Error_Status = HSerial_RCC_InvalidParam;
        break;
    case RCC_ClockInUse:
        Loc_enuHSerial_Error_Status = HSerial_RCC_ClockInUse;
        break;
    case RCC_CLKDisabled:
        Loc_enuHSerial_Error_Status = HSerial_RCC_CLKDisabled;
        break;
    case RCC_PLLEnabled:
        Loc_enuHSerial_Error_Status = HSerial_RCC_PLLEnabled;
        break;
    case RCC_InvalidPLLDivisiors:
        Loc_enuHSerial_Error_Status = HSerial_RCC_InvalidPLLDivisiors;
        break;
    case RCC_PLLSRCDisabled:
        Loc_enuHSerial_Error_Status = HSerial_RCC_PLLSRCDisabled;
        break;
    default:
        Loc_enuHSerial_Error_Status = HSerial_RCC_InvalidPtr;
        break;
    }
    return Loc_enuHSerial_Error_Status;
}

static inline HSerial_Error_Status_t HSerial_Check_PIN_Conf(HSerial_cfg_t *Ref_strcfg)
{
    HSerial_Error_Status_t Loc_enuHSerial_Error_Status = HSerial_OK;
    switch (Ref_strcfg->Bus)
    {
    case BUS_UART:
        if (Ref_strcfg->UART_PINs.TX > UART_TX_NotUsed || Ref_strcfg->UART_PINs.TX == UART_TX_Count)
        {
            Loc_enuHSerial_Error_Status = HSerial_InvalidPINConf;
            break;
        }
        if ((Ref_strcfg->UART_cfg.Transmitter == Transmitter_Enable && Ref_strcfg->UART_PINs.TX == UART_TX_NotUsed) ||
            (Ref_strcfg->UART_cfg.Transmitter == Transmitter_Disable && Ref_strcfg->UART_PINs.TX != UART_TX_NotUsed))
        {
            Loc_enuHSerial_Error_Status = HSerial_InvalidPINConf;
            break;
        }
        if (Ref_strcfg->UART_PINs.TX != UART_TX_NotUsed && UART_TX_Map[Ref_strcfg->UART_PINs.TX].bus_idx != Ref_strcfg->UART_No)
            Loc_enuHSerial_Error_Status = HSerial_InvalidPINConf;
        if (Ref_strcfg->UART_PINs.RX > UART_RX_NotUsed || Ref_strcfg->UART_PINs.RX == UART_RX_Count)
        {
            Loc_enuHSerial_Error_Status = HSerial_InvalidPINConf;
            break;
        }
        if ((Ref_strcfg->UART_cfg.Reciever == Reciever_Enable && Ref_strcfg->UART_PINs.RX == UART_RX_NotUsed) ||
            (Ref_strcfg->UART_cfg.Reciever == Reciever_Disable && Ref_strcfg->UART_PINs.RX != UART_RX_NotUsed))
        {
            Loc_enuHSerial_Error_Status = HSerial_InvalidPINConf;
            break;
        }
        if (Ref_strcfg->UART_PINs.RX != UART_RX_NotUsed && UART_RX_Map[Ref_strcfg->UART_PINs.RX].bus_idx != Ref_strcfg->UART_No)
            Loc_enuHSerial_Error_Status = HSerial_InvalidPINConf;
        break;
    default:
        if (Ref_strcfg->SPI_PINs.SCK >= SPI_SCK_Count)
        {
            Loc_enuHSerial_Error_Status = HSerial_InvalidPINConf;
            break;
        }
        if (SPI_SCK_Map[Ref_strcfg->SPI_PINs.SCK].bus_idx != (UART_Count + Ref_strcfg->SPI_No))
            Loc_enuHSerial_Error_Status = HSerial_InvalidPINConf;

        if (Ref_strcfg->SPI_PINs.MOSI > SPI_MOSI_NotUsed || Ref_strcfg->SPI_PINs.MOSI == SPI_MOSI_Count)
        {
            Loc_enuHSerial_Error_Status = HSerial_InvalidPINConf;
            break;
        }
        if (Ref_strcfg->SPI_PINs.MOSI != SPI_MOSI_NotUsed && SPI_MOSI_Map[Ref_strcfg->SPI_PINs.MOSI].bus_idx != (UART_Count + Ref_strcfg->SPI_No))
            Loc_enuHSerial_Error_Status = HSerial_InvalidPINConf;

        if (Ref_strcfg->SPI_PINs.MISO > SPI_MISO_NotUsed || Ref_strcfg->SPI_PINs.MISO == SPI_MISO_Count)
        {
            Loc_enuHSerial_Error_Status = HSerial_InvalidPINConf;
            break;
        }
        if (Ref_strcfg->SPI_PINs.MISO != SPI_MISO_NotUsed && SPI_MISO_Map[Ref_strcfg->SPI_PINs.MISO].bus_idx != (UART_Count + Ref_strcfg->SPI_No))
            Loc_enuHSerial_Error_Status = HSerial_InvalidPINConf;

        if (Ref_strcfg->SPI_PINs.NSS > SPI_NSS_NotUsed || Ref_strcfg->SPI_PINs.NSS == SPI_NSS_Count)
        {
            Loc_enuHSerial_Error_Status = HSerial_InvalidPINConf;
            break;
        }
        if (Ref_strcfg->SPI_PINs.NSS != SPI_NSS_NotUsed && SPI_NSS_Map[Ref_strcfg->SPI_PINs.NSS].bus_idx != (UART_Count + Ref_strcfg->SPI_No))
            Loc_enuHSerial_Error_Status = HSerial_InvalidPINConf;
    }
    return Loc_enuHSerial_Error_Status;
}

static inline HSerial_Error_Status_t HSerial_Check_DMA_Conf(HSerial_cfg_t *Ref_strcfg)
{
    HSerial_Error_Status_t Loc_enuHSerial_Error_Status = HSerial_OK;
    switch (Ref_strcfg->Bus)
    {
    case BUS_UART:
        if (Ref_strcfg->UART_DMA.TX > UART_TX_DMA_NotUsed || Ref_strcfg->UART_DMA.TX == UART_TX_DMA_Count)
        {
            Loc_enuHSerial_Error_Status = HSerial_InvalidDMAConf;
            break;
        }
        if (Ref_strcfg->UART_DMA.TX != UART_TX_DMA_NotUsed && UART_DMA_TX[Ref_strcfg->UART_DMA.TX].bus_idx != Ref_strcfg->UART_No)
            Loc_enuHSerial_Error_Status = HSerial_InvalidDMAConf;
        if (Ref_strcfg->UART_DMA.RX > UART_RX_DMA_NotUsed || Ref_strcfg->UART_DMA.RX == UART_RX_DMA_Count)
        {
            Loc_enuHSerial_Error_Status = HSerial_InvalidDMAConf;
            break;
        }
        if (Ref_strcfg->UART_DMA.RX != UART_RX_DMA_NotUsed && UART_DMA_RX[Ref_strcfg->UART_DMA.RX].bus_idx != Ref_strcfg->UART_No)
            Loc_enuHSerial_Error_Status = HSerial_InvalidDMAConf;
        break;
    default:
        if (Ref_strcfg->SPI_DMA.TX > SPI_TX_DMA_NotUsed || Ref_strcfg->SPI_DMA.TX == SPI_TX_DMA_Count)
        {
            Loc_enuHSerial_Error_Status = HSerial_InvalidDMAConf;
            break;
        }
        if (Ref_strcfg->SPI_DMA.TX != SPI_TX_DMA_NotUsed && SPI_DMA_TX[Ref_strcfg->SPI_DMA.TX].bus_idx != UART_Count + Ref_strcfg->SPI_No)
            Loc_enuHSerial_Error_Status = HSerial_InvalidDMAConf;
        if (Ref_strcfg->SPI_DMA.RX > SPI_RX_DMA_NotUsed || Ref_strcfg->SPI_DMA.RX == SPI_RX_DMA_Count)
        {
            Loc_enuHSerial_Error_Status = HSerial_InvalidDMAConf;
            break;
        }
        if (Ref_strcfg->SPI_DMA.RX != SPI_RX_DMA_NotUsed && SPI_DMA_RX[Ref_strcfg->SPI_DMA.RX].bus_idx != UART_Count + Ref_strcfg->SPI_No)
            Loc_enuHSerial_Error_Status = HSerial_InvalidDMAConf;
        break;
    }
    return Loc_enuHSerial_Error_Status;
}

static inline void HSerial_InitPin(HSerial_cfg_t *Ref_strcfg)
{
    PIN_PORT_Conf_t temp;
    temp.PIN_Mode = Mode_Alternate_Function;
    temp.PIN_Type = Push_Pull;
    temp.PIN_Speed = High_Speed;
    temp.PIN_PUPD = No_pull_up_pull_down;
    temp.PIN_State = PIN_LOW;

    switch (Ref_strcfg->Bus)
    {

    case BUS_UART:
        if (Ref_strcfg->UART_PINs.TX != UART_TX_NotUsed)
        {
            temp.PORT = UART_TX_Map[Ref_strcfg->UART_PINs.TX].port;
            temp.PIN = UART_TX_Map[Ref_strcfg->UART_PINs.TX].pin;
            temp.PIN_AF = UART_TX_Map[Ref_strcfg->UART_PINs.TX].af;
            RCC_enuCTRLPeripheral(GPIO_RCC_Clocks[temp.PORT], Peripheral_Enable);
            GPIO_enuPinInit(&temp);
        }
        if (Ref_strcfg->UART_PINs.RX != UART_RX_NotUsed)
        {
            temp.PORT = UART_RX_Map[Ref_strcfg->UART_PINs.RX].port;
            temp.PIN = UART_RX_Map[Ref_strcfg->UART_PINs.RX].pin;
            temp.PIN_AF = UART_RX_Map[Ref_strcfg->UART_PINs.RX].af;
            RCC_enuCTRLPeripheral(GPIO_RCC_Clocks[temp.PORT], Peripheral_Enable);
            GPIO_enuPinInit(&temp);
        }
        break;
    default:
        temp.PORT = SPI_SCK_Map[Ref_strcfg->SPI_PINs.SCK].port;
        temp.PIN = SPI_SCK_Map[Ref_strcfg->SPI_PINs.SCK].pin;
        temp.PIN_AF = SPI_SCK_Map[Ref_strcfg->SPI_PINs.SCK].af;
        RCC_enuCTRLPeripheral(GPIO_RCC_Clocks[temp.PORT], Peripheral_Enable);
        GPIO_enuPinInit(&temp);
        if (Ref_strcfg->SPI_PINs.MOSI != SPI_MOSI_NotUsed)
        {
            temp.PORT = SPI_MOSI_Map[Ref_strcfg->SPI_PINs.MOSI].port;
            temp.PIN = SPI_MOSI_Map[Ref_strcfg->SPI_PINs.MOSI].pin;
            temp.PIN_AF = SPI_MOSI_Map[Ref_strcfg->SPI_PINs.MOSI].af;
            RCC_enuCTRLPeripheral(GPIO_RCC_Clocks[temp.PORT], Peripheral_Enable);
            GPIO_enuPinInit(&temp);
        }
        if (Ref_strcfg->SPI_PINs.MISO != SPI_MISO_NotUsed)
        {
            temp.PORT = SPI_MISO_Map[Ref_strcfg->SPI_PINs.MISO].port;
            temp.PIN = SPI_MISO_Map[Ref_strcfg->SPI_PINs.MISO].pin;
            temp.PIN_AF = SPI_MISO_Map[Ref_strcfg->SPI_PINs.MISO].af;
            RCC_enuCTRLPeripheral(GPIO_RCC_Clocks[temp.PORT], Peripheral_Enable);
            GPIO_enuPinInit(&temp);
        }
        if (Ref_strcfg->SPI_PINs.NSS != SPI_NSS_NotUsed)
        {
            temp.PORT = SPI_NSS_Map[Ref_strcfg->SPI_PINs.NSS].port;
            temp.PIN = SPI_NSS_Map[Ref_strcfg->SPI_PINs.NSS].pin;
            temp.PIN_AF = SPI_NSS_Map[Ref_strcfg->SPI_PINs.NSS].af;
            RCC_enuCTRLPeripheral(GPIO_RCC_Clocks[temp.PORT], Peripheral_Enable);
            GPIO_enuPinInit(&temp);
        }
        break;
    }
}

static inline void HSerial_InitDMA(const HSerial_DMA_Conf_t *Ref_strcfg, DIR_t Copy_enuDIR)
{
    switch (Ref_strcfg->DMA_No)
    {
    case DMA_1:
        RCC_enuCTRLPeripheral(Peripheral_DMA1, Peripheral_Enable);
        break;
    default:
        RCC_enuCTRLPeripheral(Peripheral_DMA2, Peripheral_Enable);
        break;
    }
    Stream_cfg_t Loc_Stream_cfg = {
        .Stream_No = Ref_strcfg->Stream_No,
        .Channel_No = Ref_strcfg->Channel_No,
        .TCIE = Transfer_complete_interrupt_enable,
        .DIR = Copy_enuDIR,
        .PFCTRL = DMA,
        .PINC = Prepheral_fixed,
        .MINC = Memory_incremental,
        .PSIZE = P_Half_word,
        .MSIZE = M_Half_word,
        .PL = Medium,
        .CIRC = CIRC_Disable};
    DMA_cfg_t Loc_DMA_cfg = {0};
    Loc_DMA_cfg.Streams_cfg[0] = &Loc_Stream_cfg;
    DMA_Configure(Ref_strcfg->DMA_No, &Loc_DMA_cfg);
    NVIC_enuEnableIRQ(Ref_strcfg->NVIC_IRQ);
}

HSerial_Error_Status_t HSerial_Init_CreateInstance(HSerial_cfg_t *Ref_strcfg, const HSerial_inst_t **Ref_strinst)
{
    HSerial_Error_Status_t Loc_enuHSerial_Error_Status = HSerial_OK;
    if (Ref_strcfg == nullptr || Ref_strinst == nullptr)
    {
        Loc_enuHSerial_Error_Status = HSerial_InvalidPtr;
    }
    if (Loc_enuHSerial_Error_Status == HSerial_OK)
    {

        Loc_enuHSerial_Error_Status = check_BUS(Ref_strcfg->Bus);
    }
    if (Loc_enuHSerial_Error_Status == HSerial_OK && Ref_strcfg->Bus == BUS_UART && Ref_strcfg->UART_No >= UART_Count)
    {
        Loc_enuHSerial_Error_Status = UART_to_HSerial_Error(UART_InvalidUART_NO);
    }
    if (Loc_enuHSerial_Error_Status == HSerial_OK && Ref_strcfg->Bus == BUS_SPI && Ref_strcfg->SPI_No >= SPI_Count)
    {
        Loc_enuHSerial_Error_Status = SPI_to_HSerial_Error(SPI_InvalidSPINo);
    }
    if (Loc_enuHSerial_Error_Status == HSerial_OK)
    {
        Loc_enuHSerial_Error_Status = HSerial_Check_PIN_Conf(Ref_strcfg);
    }
    if (Loc_enuHSerial_Error_Status == HSerial_OK)
    {
        Loc_enuHSerial_Error_Status = HSerial_Check_DMA_Conf(Ref_strcfg);
    }
    if (Loc_enuHSerial_Error_Status == HSerial_OK)
    {
        switch (Ref_strcfg->Bus)
        {
        case BUS_UART:
            if (HSerial_Pool[Ref_strcfg->UART_No].TX_State == Busy || HSerial_Pool[Ref_strcfg->UART_No].RX_State == Busy)
            {
                Loc_enuHSerial_Error_Status = UART_to_HSerial_Error(UART_Busy);
            }
            break;
        default:
            if (HSerial_Pool[UART_Count + Ref_strcfg->SPI_No].TX_State == Busy || HSerial_Pool[UART_Count + Ref_strcfg->SPI_No].RX_State == Busy)
            {
                Loc_enuHSerial_Error_Status = SPI_to_HSerial_Error(SPI_Busy);
            }

            break;
        }
    }
    if (Loc_enuHSerial_Error_Status == HSerial_OK)
    {
        switch (Ref_strcfg->Bus)
        {
        case BUS_UART:
            Loc_enuHSerial_Error_Status = RCC_to_HSerial_Error(RCC_enuCTRLPeripheral(Pheripheral_Busses[Ref_strcfg->UART_No], Peripheral_Enable));
            break;
        default:
            Loc_enuHSerial_Error_Status = RCC_to_HSerial_Error(RCC_enuCTRLPeripheral(Pheripheral_Busses[UART_Count + Ref_strcfg->SPI_No], Peripheral_Enable));
            break;
        }
    }
    if (Loc_enuHSerial_Error_Status == HSerial_OK)
    {
        switch (Ref_strcfg->Bus)
        {
        case BUS_UART:
            Loc_enuHSerial_Error_Status = UART_to_HSerial_Error(UART_enuInit(Ref_strcfg->UART_No, &Ref_strcfg->UART_cfg));
            break;
        default:
            Loc_enuHSerial_Error_Status = SPI_to_HSerial_Error(SPI_enuInit(Ref_strcfg->SPI_No, &Ref_strcfg->SPI_cfg));
            break;
        }
        if (Loc_enuHSerial_Error_Status != HSerial_OK)
        {
            switch (Ref_strcfg->Bus)
            {
            case BUS_UART:
                RCC_enuCTRLPeripheral(Pheripheral_Busses[Ref_strcfg->UART_No], Peripheral_Disable);
                break;
            default:
                RCC_enuCTRLPeripheral(Pheripheral_Busses[UART_Count + Ref_strcfg->SPI_No], Peripheral_Disable);
                break;
            }
        }
    }
    if (Loc_enuHSerial_Error_Status == HSerial_OK)
    {
        HSerial_InitPin(Ref_strcfg);
    }
    if (Loc_enuHSerial_Error_Status == HSerial_OK)
    {
        switch (Ref_strcfg->Bus)
        {
        case BUS_UART:
            NVIC_enuEnableIRQ(Peripheral_IRQs[Ref_strcfg->UART_No]);
            break;
        default:
            NVIC_enuEnableIRQ(Peripheral_IRQs[UART_Count + Ref_strcfg->SPI_No]);
            break;
        }
    }
    if (Loc_enuHSerial_Error_Status == HSerial_OK)
    {
        switch (Ref_strcfg->Bus)
        {
        case BUS_UART:
            HSerial_Pool[Ref_strcfg->UART_No].cfg = *Ref_strcfg;
            *Ref_strinst = &HSerial_Pool[Ref_strcfg->UART_No].pub;
            break;
        default:
            HSerial_Pool[UART_Count + Ref_strcfg->SPI_No].cfg = *Ref_strcfg;
            *Ref_strinst = &HSerial_Pool[UART_Count + Ref_strcfg->SPI_No].pub;
            break;
        }
    }

    return Loc_enuHSerial_Error_Status;
}

static inline HSerial_Error_Status_t HSerial_enuSendBufferHelper(HSerial_Internal_t *Ref_strHSerial_Internal, HSerial_Buffer_t *Ref_strHSerialBuffer);

static HSerial_Error_Status_t HSerial_enuSendBuffer(const HSerial_inst_t *Ref_strHSerialInst, HSerial_Buffer_t *Ref_strHSerialBuffer)
{
    HSerial_Error_Status_t Loc_enuHSerial_Error_Status = HSerial_OK;
    if (Ref_strHSerialInst == nullptr || Ref_strHSerialBuffer == nullptr || Ref_strHSerialBuffer->buffer == nullptr || Ref_strHSerialBuffer->size == 0)
    {
        Loc_enuHSerial_Error_Status = HSerial_InvalidPtr;
    }
    HSerial_Internal_t *Loc_strHSerial_Internal = (HSerial_Internal_t *)Ref_strHSerialInst;
    if (Loc_enuHSerial_Error_Status == HSerial_OK)
    {
        switch (Loc_strHSerial_Internal->cfg.Bus)
        {
        case BUS_UART:
            if (Loc_strHSerial_Internal->cfg.UART_PINs.TX == UART_TX_NotUsed)
            {
                Loc_enuHSerial_Error_Status = HSerial_TransmitterNotUsed;
            }
            break;
        default:
            if (Loc_strHSerial_Internal->cfg.SPI_cfg.MSTR == Master_Mode && Loc_strHSerial_Internal->cfg.SPI_PINs.MOSI == SPI_MOSI_NotUsed)
            {
                Loc_enuHSerial_Error_Status = HSerial_TransmitterNotUsed;
            }
            if (Loc_strHSerial_Internal->cfg.SPI_cfg.MSTR == Slave_Mode && Loc_strHSerial_Internal->cfg.SPI_PINs.MISO == SPI_MISO_NotUsed)
            {
                Loc_enuHSerial_Error_Status = HSerial_TransmitterNotUsed;
            }
        }
    }
    if (Loc_enuHSerial_Error_Status == HSerial_OK)
    {
        Loc_enuHSerial_Error_Status = HSerial_enuSendBufferHelper(Loc_strHSerial_Internal, Ref_strHSerialBuffer);
    }
    return Loc_enuHSerial_Error_Status;
}

static inline void SendBuffer_Handler(u8 Copy_enuBUS_NO)
{
    HSerial_Internal_t *me = &HSerial_Pool[Copy_enuBUS_NO];
    HSerial_Error_Status_t Loc_enuHSerial_Error_Status = HSerial_OK;

    if (me->TX_State == Busy)
    {
        me->TX_Index++;
        if (me->TX_Index < me->TX_Buffer.size)
        {
            switch (me->cfg.Bus)
            {
            case BUS_UART:
                Loc_enuHSerial_Error_Status = UART_to_HSerial_Error(UART_enuSendByte(me->cfg.UART_No, me->TX_Buffer.buffer[me->TX_Index]));
                if (Loc_enuHSerial_Error_Status != HSerial_OK)
                {
                    me->TX_State = Idle;
                    me->TX_Index = 0;
                }
                break;
            default:
                Loc_enuHSerial_Error_Status = SPI_to_HSerial_Error(SPI_enuSendRecieve(me->cfg.SPI_No, me->TX_Buffer.buffer[me->TX_Index], nullptr));
                if (Loc_enuHSerial_Error_Status != HSerial_OK)
                {
                    me->TX_State = Idle;
                    me->TX_Index = 0;
                }
                break;
            }
        }
        else
        {
            me->TX_State = Idle;
            me->TX_Index = 0;
            if (me->TXcbfun != nullptr)
            {
                me->TXcbfun();
            }
        }
    }
}

static void UART1_SendBuffer_Wrapper(void) { SendBuffer_Handler(UART1); }
static void UART2_SendBuffer_Wrapper(void) { SendBuffer_Handler(UART2); }
static void UART6_SendBuffer_Wrapper(void) { SendBuffer_Handler(UART6); }
static void SPI1_SendBuffer_Wrapper(void) { SendBuffer_Handler(UART_Count + SPI_1); }
static void SPI2_SendBuffer_Wrapper(void) { SendBuffer_Handler(UART_Count + SPI_2); }
static void SPI3_SendBuffer_Wrapper(void) { SendBuffer_Handler(UART_Count + SPI_3); }
static void SPI4_SendBuffer_Wrapper(void) { SendBuffer_Handler(UART_Count + SPI_4); }

static const ptr2fun SendBuffer_Handlers[UART_Count + SPI_Count] =
    {
        UART1_SendBuffer_Wrapper,
        UART2_SendBuffer_Wrapper,
        UART6_SendBuffer_Wrapper,
        SPI1_SendBuffer_Wrapper,
        SPI2_SendBuffer_Wrapper,
        SPI3_SendBuffer_Wrapper,
        SPI4_SendBuffer_Wrapper};

static inline HSerial_Error_Status_t HSerial_enuSendBufferHelper(HSerial_Internal_t *Ref_strHSerial_Internal, HSerial_Buffer_t *Ref_strHSerialBuffer)
{
    HSerial_Error_Status_t Loc_enuHSerial_Error_Status = HSerial_OK;
    if (Ref_strHSerial_Internal->TX_State == Busy)
    {
        switch (Ref_strHSerial_Internal->cfg.Bus)
        {
        case BUS_UART:
            Loc_enuHSerial_Error_Status = UART_to_HSerial_Error(UART_Busy);
            break;
        default:
            Loc_enuHSerial_Error_Status = SPI_to_HSerial_Error(SPI_Busy);
            break;
        }
    }
    if (Loc_enuHSerial_Error_Status == HSerial_OK)
    {
        Ref_strHSerial_Internal->TX_Buffer = *Ref_strHSerialBuffer;
        Ref_strHSerial_Internal->TX_Index = 0;
        Ref_strHSerial_Internal->TX_State = Busy;
        switch (Ref_strHSerial_Internal->cfg.Bus)
        {
        case BUS_UART:
            UART_enuSetcbf(Ref_strHSerial_Internal->cfg.UART_No,
                           SendBuffer_Handlers[Ref_strHSerial_Internal->cfg.UART_No], UART_Txcbf);
            Loc_enuHSerial_Error_Status =

                UART_to_HSerial_Error(UART_enuSendByte(Ref_strHSerial_Internal->cfg.UART_No,
                                                       Ref_strHSerial_Internal->TX_Buffer.buffer[Ref_strHSerial_Internal->TX_Index]));
            break;
        default:
            SPI_enuSetCbf(Ref_strHSerial_Internal->cfg.SPI_No, SendBuffer_Handlers[UART_Count + Ref_strHSerial_Internal->cfg.SPI_No]);
            Loc_enuHSerial_Error_Status =
                SPI_to_HSerial_Error(SPI_enuSendRecieve(Ref_strHSerial_Internal->cfg.SPI_No, Ref_strHSerial_Internal->TX_Buffer.buffer[Ref_strHSerial_Internal->TX_Index], nullptr));
        }
        if (Loc_enuHSerial_Error_Status != HSerial_OK)
        {
            Ref_strHSerial_Internal->TX_State = Idle;
        }
    }
    return Loc_enuHSerial_Error_Status;
}

static inline HSerial_Error_Status_t HSerial_enuRecvBufferHelper(HSerial_Internal_t *Ref_strHSerial_Internal, HSerial_Buffer_t *Ref_strHSerialBuffer);

static HSerial_Error_Status_t HSerial_enuRecvBuffer(const HSerial_inst_t *Ref_strHSerialInst, HSerial_Buffer_t *Ref_strHSerialBuffer)
{
    HSerial_Error_Status_t Loc_enuHSerial_Error_Status = HSerial_OK;
    if (Ref_strHSerialInst == nullptr || Ref_strHSerialBuffer == nullptr || Ref_strHSerialBuffer->buffer == nullptr || Ref_strHSerialBuffer->size == 0)
    {
        Loc_enuHSerial_Error_Status = HSerial_InvalidPtr;
    }
    HSerial_Internal_t *Loc_strHSerial_Internal = (HSerial_Internal_t *)Ref_strHSerialInst;
    if (Loc_enuHSerial_Error_Status == HSerial_OK)
    {
        switch (Loc_strHSerial_Internal->cfg.Bus)
        {
        case BUS_UART:
            if (Loc_strHSerial_Internal->cfg.UART_PINs.RX == UART_RX_NotUsed)
            {
                Loc_enuHSerial_Error_Status = HSerial_ReceiverNotUsed;
            }
            break;
        default:
            if (Loc_strHSerial_Internal->cfg.SPI_cfg.MSTR == Master_Mode && Loc_strHSerial_Internal->cfg.SPI_PINs.MISO == SPI_MISO_NotUsed)
            {
                Loc_enuHSerial_Error_Status = HSerial_ReceiverNotUsed;
            }
            if (Loc_strHSerial_Internal->cfg.SPI_cfg.MSTR == Slave_Mode && Loc_strHSerial_Internal->cfg.SPI_PINs.MOSI == SPI_MOSI_NotUsed)
            {
                Loc_enuHSerial_Error_Status = HSerial_ReceiverNotUsed;
            }
        }
    }
    if (Loc_enuHSerial_Error_Status == HSerial_OK)
    {
        Loc_enuHSerial_Error_Status = HSerial_enuRecvBufferHelper(Loc_strHSerial_Internal, Ref_strHSerialBuffer);
    }
    return Loc_enuHSerial_Error_Status;
}

static inline void RecvBuffer_Handler(u8 Copy_enuBUS_NO)
{
    HSerial_Internal_t *me = &HSerial_Pool[Copy_enuBUS_NO];
    HSerial_Error_Status_t Loc_enuHSerial_Error_Status = HSerial_OK;

    if (me->RX_State == Busy)
    {
        switch (me->cfg.Bus)
        {
        case BUS_UART:
            Loc_enuHSerial_Error_Status = UART_to_HSerial_Error(UART_enuReceiveByte(me->cfg.UART_No, &me->RX_Buffer.buffer[me->RX_Index]));
            me->RX_Index++;
            if (Loc_enuHSerial_Error_Status != HSerial_OK || me->RX_Index == me->RX_Buffer.size)
            {
                me->RX_State = Idle;
                me->RX_Index = 0;
                UART_enuSetcbf(me->cfg.UART_No, nullptr, UART_Rxcbf);
                if (me->RXcbfun != nullptr)
                {
                    me->RXcbfun();
                }
            }
            break;
        default:
            me->RX_Index++;
            if (me->RX_Index == me->RX_Buffer.size)
            {
                me->RX_State = Idle;
                me->RX_Index = 0;
                SPI_enuSetCbf(me->cfg.SPI_No, nullptr);
                if (me->RXcbfun != nullptr)
                {
                    me->RXcbfun();
                }
            }
            else
            {
                Loc_enuHSerial_Error_Status = SPI_to_HSerial_Error(SPI_enuSendRecieve(me->cfg.SPI_No, 0xFF, &me->RX_Buffer.buffer[me->RX_Index]));
                if (Loc_enuHSerial_Error_Status != HSerial_OK)
                {
                    me->RX_State = Idle;
                    me->RX_Index = 0;
                    SPI_enuSetCbf(me->cfg.SPI_No, nullptr);
                    if (me->RXcbfun != nullptr)
                    {
                        me->RXcbfun();
                    }
                }
            }
            break;
        }
    }
}

static void UART1_RecvBuffer_Wrapper(void) { RecvBuffer_Handler(UART1); }
static void UART2_RecvBuffer_Wrapper(void) { RecvBuffer_Handler(UART2); }
static void UART6_RecvBuffer_Wrapper(void) { RecvBuffer_Handler(UART6); }
static void SPI1_RecvBuffer_Wrapper(void) { RecvBuffer_Handler(UART_Count + SPI_1); }
static void SPI2_RecvBuffer_Wrapper(void) { RecvBuffer_Handler(UART_Count + SPI_2); }
static void SPI3_RecvBuffer_Wrapper(void) { RecvBuffer_Handler(UART_Count + SPI_3); }
static void SPI4_RecvBuffer_Wrapper(void) { RecvBuffer_Handler(UART_Count + SPI_4); }

static const ptr2fun RecvBuffer_Handlers[UART_Count + SPI_Count] =
    {
        UART1_RecvBuffer_Wrapper,
        UART2_RecvBuffer_Wrapper,
        UART6_RecvBuffer_Wrapper,
        SPI1_RecvBuffer_Wrapper,
        SPI2_RecvBuffer_Wrapper,
        SPI3_RecvBuffer_Wrapper,
        SPI4_RecvBuffer_Wrapper};

static inline HSerial_Error_Status_t HSerial_enuRecvBufferHelper(HSerial_Internal_t *Ref_strHSerial_Internal, HSerial_Buffer_t *Ref_strHSerialBuffer)
{
    HSerial_Error_Status_t Loc_enuHSerial_Error_Status = HSerial_OK;
    if (Ref_strHSerial_Internal->RX_State == Busy)
    {
        switch (Ref_strHSerial_Internal->cfg.Bus)
        {
        case BUS_UART:
            Loc_enuHSerial_Error_Status = UART_to_HSerial_Error(UART_Busy);
            break;
        default:
            Loc_enuHSerial_Error_Status = SPI_to_HSerial_Error(SPI_Busy);
            break;
        }
    }
    if (Loc_enuHSerial_Error_Status == HSerial_OK)
    {
        Ref_strHSerial_Internal->RX_Buffer = *Ref_strHSerialBuffer;
        Ref_strHSerial_Internal->RX_Index = 0;
        Ref_strHSerial_Internal->RX_State = Busy;
        switch (Ref_strHSerial_Internal->cfg.Bus)
        {
        case BUS_UART:
            UART_enuSetcbf(Ref_strHSerial_Internal->cfg.UART_No,
                           RecvBuffer_Handlers[Ref_strHSerial_Internal->cfg.UART_No], UART_Rxcbf);
            break;
        default:
            SPI_enuSetCbf(Ref_strHSerial_Internal->cfg.SPI_No, RecvBuffer_Handlers[UART_Count + Ref_strHSerial_Internal->cfg.SPI_No]);
            Loc_enuHSerial_Error_Status =
                SPI_to_HSerial_Error(SPI_enuSendRecieve(Ref_strHSerial_Internal->cfg.SPI_No, 0xFF, &Ref_strHSerial_Internal->RX_Buffer.buffer[Ref_strHSerial_Internal->RX_Index]));
        }
        if (Loc_enuHSerial_Error_Status != HSerial_OK)
        {
            Ref_strHSerial_Internal->RX_State = Idle;
        }
    }
    return Loc_enuHSerial_Error_Status;
}

static inline HSerial_Error_Status_t Check_Cbf_Type(HSerial_Cbf_Type Copy_enuCbf_Type)
{
    HSerial_Error_Status_t Loc_enuHSerial_Error_Status = HSerial_OK;
    switch (Copy_enuCbf_Type)
    {
    case HSerial_TXCbf ... HSerial_RXCbf:
        break;
    default:
        Loc_enuHSerial_Error_Status = HSerial_InvalidCbf_Type;
        break;
    }
    return Loc_enuHSerial_Error_Status;
}

static HSerial_Error_Status_t HSerial_enuSetCbf(const HSerial_inst_t *Ref_strHSerialInst, ptr2fun cbf, HSerial_Cbf_Type Copy_enuCbf_Type)
{
    HSerial_Error_Status_t Loc_enuHSerial_Error_Status = HSerial_OK;
    if (Ref_strHSerialInst == nullptr)
    {
        Loc_enuHSerial_Error_Status = HSerial_InvalidPtr;
    }
    if (Loc_enuHSerial_Error_Status == HSerial_OK)
    {
        Loc_enuHSerial_Error_Status = Check_Cbf_Type(Copy_enuCbf_Type);
    }
    if (Loc_enuHSerial_Error_Status == HSerial_OK)
    {
        HSerial_Internal_t *Loc_strHSerial_Internal = (HSerial_Internal_t *)Ref_strHSerialInst;
        switch (Copy_enuCbf_Type)
        {
        case HSerial_TXCbf:
            Loc_strHSerial_Internal->TXcbfun = cbf;
            break;
        default:
            Loc_strHSerial_Internal->RXcbfun = cbf;
            break;
        }
    }
    return Loc_enuHSerial_Error_Status;
}

static inline void DMA_TX_Handler(u8 bus_idx)
{
    HSerial_Internal_t *Loc_Inst = &HSerial_Pool[bus_idx];
    switch (Loc_Inst->cfg.Bus)
    {
    case BUS_UART:
        UART_enuDMACtrl(Loc_Inst->cfg.UART_No, UART_DMAT_Disable);
        break;
    default:
        SPI_enuDMACtrl(Loc_Inst->cfg.SPI_No, SPI_DMAT_Disable);
        break;
    }
    Loc_Inst->TX_State = Idle;
    if (Loc_Inst->TXcbfun != nullptr)
    {
        Loc_Inst->TXcbfun();
    }
}

static void UART1_DMA_TX_Wrapper(void) { DMA_TX_Handler(UART1); }
static void UART2_DMA_TX_Wrapper(void) { DMA_TX_Handler(UART2); }
static void UART6_DMA_TX_Wrapper(void) { DMA_TX_Handler(UART6); }
static void SPI1_DMA_TX_Wrapper(void) { DMA_TX_Handler(UART_Count + SPI_1); }
static void SPI2_DMA_TX_Wrapper(void) { DMA_TX_Handler(UART_Count + SPI_2); }
static void SPI3_DMA_TX_Wrapper(void) { DMA_TX_Handler(UART_Count + SPI_3); }
static void SPI4_DMA_TX_Wrapper(void) { DMA_TX_Handler(UART_Count + SPI_4); }

static const ptr2fun DMA_TX_Handlers[UART_Count + SPI_Count] = {
    UART1_DMA_TX_Wrapper,
    UART2_DMA_TX_Wrapper,
    UART6_DMA_TX_Wrapper,
    SPI1_DMA_TX_Wrapper,
    SPI2_DMA_TX_Wrapper,
    SPI3_DMA_TX_Wrapper,
    SPI4_DMA_TX_Wrapper};

static HSerial_Error_Status_t SendBufferDMA(const HSerial_inst_t *Ref_strHSerialInst, HSerial_Buffer_t *Ref_strHSerialBuffer)
{
    HSerial_Error_Status_t Loc_enuHSerial_Error_Status = HSerial_OK;
    if (Ref_strHSerialInst == nullptr || Ref_strHSerialBuffer == nullptr ||
        Ref_strHSerialBuffer->buffer == nullptr || Ref_strHSerialBuffer->size == 0)
    {
        return HSerial_InvalidPtr;
    }

    HSerial_Internal_t *Loc_Inst = (HSerial_Internal_t *)Ref_strHSerialInst;
    const HSerial_DMA_Conf_t *Loc_DMAConf = nullptr;
    u32 *Loc_u32DR = nullptr;

    switch (Loc_Inst->cfg.Bus)
    {
    case BUS_UART:
        if (Loc_Inst->cfg.UART_PINs.TX == UART_TX_NotUsed)
            Loc_enuHSerial_Error_Status = HSerial_TransmitterNotUsed;
        else if (Loc_Inst->cfg.UART_DMA.TX == UART_TX_DMA_NotUsed)
            Loc_enuHSerial_Error_Status = HSerial_DMA_TransmitterNotUsed;
        else if (Loc_Inst->TX_State == Busy)
            Loc_enuHSerial_Error_Status = UART_to_HSerial_Error(UART_Busy);
        else
        {
            Loc_DMAConf = &UART_DMA_TX[Loc_Inst->cfg.UART_DMA.TX];
            Loc_enuHSerial_Error_Status = UART_to_HSerial_Error(UART_enuDRAddress(Loc_Inst->cfg.UART_No, &Loc_u32DR));
        }
        break;
    default:
        if ((Loc_Inst->cfg.SPI_cfg.MSTR == Master_Mode && Loc_Inst->cfg.SPI_PINs.MOSI == SPI_MOSI_NotUsed) ||
            (Loc_Inst->cfg.SPI_cfg.MSTR == Slave_Mode && Loc_Inst->cfg.SPI_PINs.MISO == SPI_MISO_NotUsed))
            Loc_enuHSerial_Error_Status = HSerial_TransmitterNotUsed;
        else if (Loc_Inst->cfg.SPI_DMA.TX == SPI_TX_DMA_NotUsed)
            Loc_enuHSerial_Error_Status = HSerial_DMA_TransmitterNotUsed;
        else if (Loc_Inst->TX_State == Busy)
            Loc_enuHSerial_Error_Status = SPI_to_HSerial_Error(SPI_Busy);
        else
        {
            Loc_DMAConf = &SPI_DMA_TX[Loc_Inst->cfg.SPI_DMA.TX];
            Loc_enuHSerial_Error_Status = SPI_to_HSerial_Error(SPI_enuDRAddress(Loc_Inst->cfg.SPI_No, &Loc_u32DR));
        }
        break;
    }

    if (Loc_enuHSerial_Error_Status == HSerial_OK)
    {
        Loc_Inst->TX_Buffer = *Ref_strHSerialBuffer;
        Loc_Inst->TX_State = Busy;

        HSerial_InitDMA(Loc_DMAConf, Memory_to_peripheral);
        DMA_SetCbf(Loc_DMAConf->DMA_No, Loc_DMAConf->Stream_No, DMA_TX_Handlers[Loc_DMAConf->bus_idx]);
        DMA_MemCpy(Loc_DMAConf->DMA_No, Loc_DMAConf->Stream_No,
                   Loc_u32DR, (u32 *)Ref_strHSerialBuffer->buffer, (u16)Ref_strHSerialBuffer->size);

        switch (Loc_Inst->cfg.Bus)
        {
        case BUS_UART:
            UART_enuDMACtrl(Loc_Inst->cfg.UART_No, UART_DMAT_Enable);
            break;
        default:
            SPI_enuDMACtrl(Loc_Inst->cfg.SPI_No, SPI_DMAT_Enable);
            break;
        }

        if (DMA_Enable(Loc_DMAConf->DMA_No, Loc_DMAConf->Stream_No) != DMA_OK)
        {
            switch (Loc_Inst->cfg.Bus)
            {
            case BUS_UART:
                UART_enuDMACtrl(Loc_Inst->cfg.UART_No, UART_DMAT_Disable);
                break;
            default:
                SPI_enuDMACtrl(Loc_Inst->cfg.SPI_No, SPI_DMAT_Disable);
                break;
            }
            Loc_Inst->TX_State = Idle;
        }
    }
    return Loc_enuHSerial_Error_Status;
}

static inline void DMA_RX_Handler(u8 bus_idx)
{
    HSerial_Internal_t *Loc_Inst = &HSerial_Pool[bus_idx];
    switch (Loc_Inst->cfg.Bus)
    {
    case BUS_UART:
        UART_enuDMACtrl(Loc_Inst->cfg.UART_No, UART_DMAR_Disable);
        break;
    default:
        SPI_enuDMACtrl(Loc_Inst->cfg.SPI_No, SPI_DMAR_Disable);
        break;
    }
    Loc_Inst->RX_State = Idle;
    if (Loc_Inst->RXcbfun != nullptr)
    {
        Loc_Inst->RXcbfun();
    }
}

static void UART1_DMA_RX_Wrapper(void) { DMA_RX_Handler(UART1); }
static void UART2_DMA_RX_Wrapper(void) { DMA_RX_Handler(UART2); }
static void UART6_DMA_RX_Wrapper(void) { DMA_RX_Handler(UART6); }
static void SPI1_DMA_RX_Wrapper(void) { DMA_RX_Handler(UART_Count + SPI_1); }
static void SPI2_DMA_RX_Wrapper(void) { DMA_RX_Handler(UART_Count + SPI_2); }
static void SPI3_DMA_RX_Wrapper(void) { DMA_RX_Handler(UART_Count + SPI_3); }
static void SPI4_DMA_RX_Wrapper(void) { DMA_RX_Handler(UART_Count + SPI_4); }

static const ptr2fun DMA_RX_Handlers[UART_Count + SPI_Count] = {
    UART1_DMA_RX_Wrapper,
    UART2_DMA_RX_Wrapper,
    UART6_DMA_RX_Wrapper,
    SPI1_DMA_RX_Wrapper,
    SPI2_DMA_RX_Wrapper,
    SPI3_DMA_RX_Wrapper,
    SPI4_DMA_RX_Wrapper};

static HSerial_Error_Status_t RecvBufferDMA(const HSerial_inst_t *Ref_strHSerialInst, HSerial_Buffer_t *Ref_strHSerialBuffer)
{
    HSerial_Error_Status_t Loc_enuHSerial_Error_Status = HSerial_OK;
    if (Ref_strHSerialInst == nullptr || Ref_strHSerialBuffer == nullptr ||
        Ref_strHSerialBuffer->buffer == nullptr || Ref_strHSerialBuffer->size == 0)
    {
        return HSerial_InvalidPtr;
    }

    HSerial_Internal_t *Loc_Inst = (HSerial_Internal_t *)Ref_strHSerialInst;
    const HSerial_DMA_Conf_t *Loc_DMAConf = nullptr;
    u32 *Loc_u32DR = nullptr;

    switch (Loc_Inst->cfg.Bus)
    {
    case BUS_UART:
        if (Loc_Inst->cfg.UART_PINs.RX == UART_RX_NotUsed)
            Loc_enuHSerial_Error_Status = HSerial_ReceiverNotUsed;
        else if (Loc_Inst->cfg.UART_DMA.RX == UART_RX_DMA_NotUsed)
            Loc_enuHSerial_Error_Status = HSerial_DMA_ReceiverNotUsed;
        else if (Loc_Inst->RX_State == Busy)
            Loc_enuHSerial_Error_Status = UART_to_HSerial_Error(UART_Busy);
        else
        {
            Loc_DMAConf = &UART_DMA_RX[Loc_Inst->cfg.UART_DMA.RX];
            Loc_enuHSerial_Error_Status = UART_to_HSerial_Error(UART_enuDRAddress(Loc_Inst->cfg.UART_No, &Loc_u32DR));
        }
        break;
    default:
        if ((Loc_Inst->cfg.SPI_cfg.MSTR == Master_Mode && Loc_Inst->cfg.SPI_PINs.MISO == SPI_MISO_NotUsed) ||
            (Loc_Inst->cfg.SPI_cfg.MSTR == Slave_Mode && Loc_Inst->cfg.SPI_PINs.MOSI == SPI_MOSI_NotUsed))
            Loc_enuHSerial_Error_Status = HSerial_ReceiverNotUsed;
        else if (Loc_Inst->cfg.SPI_DMA.RX == SPI_RX_DMA_NotUsed)
            Loc_enuHSerial_Error_Status = HSerial_DMA_ReceiverNotUsed;
        else if (Loc_Inst->RX_State == Busy)
            Loc_enuHSerial_Error_Status = SPI_to_HSerial_Error(SPI_Busy);
        else
        {
            Loc_DMAConf = &SPI_DMA_RX[Loc_Inst->cfg.SPI_DMA.RX];
            Loc_enuHSerial_Error_Status = SPI_to_HSerial_Error(SPI_enuDRAddress(Loc_Inst->cfg.SPI_No, &Loc_u32DR));
        }
        break;
    }

    if (Loc_enuHSerial_Error_Status == HSerial_OK)
    {
        Loc_Inst->RX_Buffer = *Ref_strHSerialBuffer;
        Loc_Inst->RX_State = Busy;

        HSerial_InitDMA(Loc_DMAConf, Peripheral_to_memory);
        DMA_SetCbf(Loc_DMAConf->DMA_No, Loc_DMAConf->Stream_No, DMA_RX_Handlers[Loc_DMAConf->bus_idx]);
        DMA_MemCpy(Loc_DMAConf->DMA_No, Loc_DMAConf->Stream_No,
                   (u32 *)Ref_strHSerialBuffer->buffer, Loc_u32DR, (u16)Ref_strHSerialBuffer->size);

        switch (Loc_Inst->cfg.Bus)
        {
        case BUS_UART:
            UART_enuDMACtrl(Loc_Inst->cfg.UART_No, UART_DMAR_Enable);
            break;
        default:
            SPI_enuDMACtrl(Loc_Inst->cfg.SPI_No, SPI_DMAR_Enable);
            break;
        }

        if (DMA_Enable(Loc_DMAConf->DMA_No, Loc_DMAConf->Stream_No) != DMA_OK)
        {
            switch (Loc_Inst->cfg.Bus)
            {
            case BUS_UART:
                UART_enuDMACtrl(Loc_Inst->cfg.UART_No, UART_DMAR_Disable);
                break;
            default:
                SPI_enuDMACtrl(Loc_Inst->cfg.SPI_No, SPI_DMAR_Disable);
                break;
            }
            Loc_Inst->RX_State = Idle;
        }
    }
    return Loc_enuHSerial_Error_Status;
}