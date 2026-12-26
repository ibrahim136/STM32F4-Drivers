#ifndef UART_H
#define UART_H

#include "STD_types.h"

#include "UART_types.h"

UART_Error_Status_t UART_enuInit(UART_NO_t Copy_enuUART_NO, UART_cfg_t* Copy_strUART_cfg);
UART_Error_Status_t UART_enuSendByte(UART_NO_t Copy_enuUART_NO, u16 Copy_u16Byte);
UART_Error_Status_t UART_enuReceiveByte(UART_NO_t Copy_enuUART_NO, u16* Ref_u16Byte);
UART_Error_Status_t UART_enuSetcbf(UART_NO_t Copy_enuUART_NO,ptr2fun Ref_cbf,UART_cbf_Type Copy_enucbf_Type);

UART_Error_Status_t UART_enuDMACtrl(UART_NO_t Copy_enuUART_NO,UART_DMA_State_t Copy_enuDMAState);
UART_Error_Status_t UART_enuDRAddress(UART_NO_t Copy_enuUART_NO,u32** Ref_u32DR);


UART_Error_Status_t UART_enuSendBuffer(UART_NO_t Copy_enuUART_NO,UART_Buffer_t * Ref_strBuffer);
UART_Error_Status_t UART_enuReceiveBuffer(UART_NO_t Copy_enuUART_NO,UART_Buffer_t * Ref_strBuffer);

#endif