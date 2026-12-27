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
    volatile ptr2fun Txcbfun;
    volatile ptr2fun Rxcbfun;
    volatile State_t Tx_State;
    volatile State_t Rx_State;
    volatile u64 TX_Index;
    volatile u64 Rx_Index;
    volatile HSerial_Buffer_t TX_Buffer;
    volatile HSerial_Buffer_t RX_Buffer;
} HSerial_Internal_t;

static HSerial_Error_Status_t HSerial_enuSendBuffer(const HSerial_inst_t *Ref_strHSerialInst, HSerial_Buffer_t *Ref_strHSerialBuffer);

static HSerial_Internal_t HSerial_Pool[UART_Count + SPI_Count] = {
    [0 ...(UART_Count + SPI_Count - 1)] =
        {
            .pub = {.SendBuffer = HSerial_enuSendBuffer}}};
static const Peripheral_t Pheripheral_Busses[UART_Count + SPI_Count] =
    {Peripheral_USART1,
     Peripheral_USART2,
     Peripheral_USART6,
     Peripheral_SPI1,
     Peripheral_SPI2,
     Peripheral_SPI3,
     Peripheral_SPI4};
static const NVIC_IRQ_t Peripheral_IRQs[UART_Count + SPI_Count] =
    {
        NVIC_IRQ_USART1,
        NVIC_IRQ_USART2,
        NVIC_IRQ_USART6,
        NVIC_IRQ_SPI1,
        NVIC_IRQ_SPI2,
        NVIC_IRQ_SPI3,
        NVIC_IRQ_SPI4};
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
    case UART_InvalidBreak:
        Loc_enuHSerial_Error_Status = HSerial_UART_InvalidBreak;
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
    case UART_NO_DATA:
        Loc_enuHSerial_Error_Status = HSerial_UART_NO_DATA;
        break;
    default:
        Loc_enuHSerial_Error_Status = HSerial_UART_Invalidcbf;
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
    if(Loc_enuHSerial_Error_Status == HSerial_OK)
    {
        switch (Ref_strcfg->Bus)
            {
            case BUS_UART:
                NVIC_enuEnableIRQ(Peripheral_IRQs[Ref_strcfg->UART_No]);
                break;
            default:
                NVIC_enuEnableIRQ(Peripheral_IRQs[UART_Count+Ref_strcfg->SPI_No]);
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
    if (Loc_enuHSerial_Error_Status == HSerial_OK)
    {
        HSerial_Internal_t *Loc_strHSerial_Internal = (HSerial_Internal_t *)Ref_strHSerialInst;
        Loc_enuHSerial_Error_Status = HSerial_enuSendBufferHelper(Loc_strHSerial_Internal, Ref_strHSerialBuffer);
    }
    return Loc_enuHSerial_Error_Status;
}

static inline void Tx_SendBuffer_Handler(u8 Copy_enuBUS_NO)
{
    HSerial_Internal_t *me = &HSerial_Pool[Copy_enuBUS_NO];
    if (me->Tx_State == Busy)
    {
        me->TX_Index++;
        if (me->TX_Index < me->TX_Buffer.size)
        {
            switch (me->cfg.Bus)
            {
            case BUS_UART:
                UART_enuSendByte(me->cfg.UART_No, me->TX_Buffer.buffer[me->TX_Index]);
                break;
            default:
                SPI_enuSendRecieve(me->cfg.SPI_No, me->TX_Buffer.buffer[me->TX_Index], nullptr);
                break;
            }
        }
        else
        {
            me->Tx_State = Idle;
            me->TX_Index = 0;
            if (me->Txcbfun != nullptr)
            {
                me->Txcbfun();
            }
        }
    }
}

static void UART1_Tx_SendBuffer_Wrapper(void) { Tx_SendBuffer_Handler(UART1); }
static void UART2_Tx_SendBuffer_Wrapper(void) { Tx_SendBuffer_Handler(UART2); }
static void UART6_Tx_SendBuffer_Wrapper(void) { Tx_SendBuffer_Handler(UART6); }
static void SPI1_Tx_SendBuffer_Wrapper(void) { Tx_SendBuffer_Handler(UART_Count + SPI_1); }
static void SPI2_Tx_SendBuffer_Wrapper(void) { Tx_SendBuffer_Handler(UART_Count + SPI_2); }
static void SPI3_Tx_SendBuffer_Wrapper(void) { Tx_SendBuffer_Handler(UART_Count + SPI_3); }
static void SPI4_Tx_SendBuffer_Wrapper(void) { Tx_SendBuffer_Handler(UART_Count + SPI_4); }

static const ptr2fun Tx_SendBuffer_Handlers[UART_Count + SPI_Count] =
    {
        UART1_Tx_SendBuffer_Wrapper,
        UART2_Tx_SendBuffer_Wrapper,
        UART6_Tx_SendBuffer_Wrapper,
        SPI1_Tx_SendBuffer_Wrapper,
        SPI2_Tx_SendBuffer_Wrapper,
        SPI3_Tx_SendBuffer_Wrapper,
        SPI4_Tx_SendBuffer_Wrapper};

static inline HSerial_Error_Status_t HSerial_enuSendBufferHelper(HSerial_Internal_t *Ref_strHSerial_Internal, HSerial_Buffer_t *Ref_strHSerialBuffer)
{
    HSerial_Error_Status_t Loc_enuHSerial_Error_Status = HSerial_OK;
    if (Ref_strHSerial_Internal->Tx_State == Busy)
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
        Ref_strHSerial_Internal->Tx_State = Busy;
        switch (Ref_strHSerial_Internal->cfg.Bus)
        {
        case BUS_UART:
            UART_enuSetcbf(Ref_strHSerial_Internal->cfg.UART_No,
                           Tx_SendBuffer_Handlers[Ref_strHSerial_Internal->cfg.UART_No], UART_Txcbf);
            Loc_enuHSerial_Error_Status =

                UART_to_HSerial_Error(UART_enuSendByte(Ref_strHSerial_Internal->cfg.UART_No,
                                                       Ref_strHSerial_Internal->TX_Buffer.buffer[Ref_strHSerial_Internal->TX_Index]));
            break;
        default:
            SPI_enuSetCbf(Ref_strHSerial_Internal->cfg.SPI_No, Tx_SendBuffer_Handlers[UART_Count + Ref_strHSerial_Internal->cfg.SPI_No]);
            Loc_enuHSerial_Error_Status =
                SPI_to_HSerial_Error(SPI_enuSendRecieve(Ref_strHSerial_Internal->cfg.SPI_No, Ref_strHSerial_Internal->TX_Buffer.buffer[Ref_strHSerial_Internal->TX_Index], nullptr));
        }
        if (Loc_enuHSerial_Error_Status != HSerial_OK)
        {
            Ref_strHSerial_Internal->Tx_State = Idle;
        }
    }
    return Loc_enuHSerial_Error_Status;
}