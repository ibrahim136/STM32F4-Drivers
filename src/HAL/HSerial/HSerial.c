#include "HSerial.h"
#include "rcc.h"
#include "GPIO.h"
#include "UART.h"
#include "SPI.h"
#include "NVIC.h"
#include "DMA.h"

typedef struct
{
    HSerial_inst_t pub;
    HSerial_cfg_t cfg;
} HSerial_Internal_t;

static HSerial_Internal_t HSerial_Pool[UART_Count + SPI_Count];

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

HSerial_Error_Status_t HSerial_Init_CreateInstance(HSerial_cfg_t *cfg, const HSerial_inst_t **inst)
{
    HSerial_Error_Status_t Loc_enuHSerial_Error_Status = check_BUS(cfg->Bus);
    if (Loc_enuHSerial_Error_Status == HSerial_OK)
    {
        switch (cfg->Bus)
        {
        case BUS_UART:
            Loc_enuHSerial_Error_Status = UART_to_HSerial_Error(UART_enuInit(cfg->UART_No, &cfg->UART_cfg));
            break;
        default:
            Loc_enuHSerial_Error_Status = SPI_to_HSerial_Error(SPI_enuInit(cfg->SPI_No, &cfg->SPI_cfg));
            break;
        }
    }
    if (Loc_enuHSerial_Error_Status == HSerial_OK)
    {
        switch (cfg->Bus)
        {
        case BUS_UART:
            HSerial_Pool[cfg->UART_No].cfg = *cfg;
            break;
        default:
            HSerial_Pool[UART_Count + cfg->SPI_No].cfg = *cfg;
            break;
        }
    }

    return Loc_enuHSerial_Error_Status;
}
