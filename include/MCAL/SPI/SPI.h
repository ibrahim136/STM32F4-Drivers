#ifndef SPI_H
#define SPI_H
#include "STD_types.h"
#include "SPI_types.h"


SPI_Error_Status_t SPI_enuInit(SPI_No_t Copy_enuSPI_No, SPI_cfg_t * Ref_strSPI_cfg);
SPI_Error_Status_t SPI_enuSetCbf(SPI_No_t Copy_enuSPI_No, ptr2fun Ref_SPICbf);
SPI_Error_Status_t SPI_enuSendRecieve(SPI_No_t Copy_enuSPI_No, u16 Copy_u16TxData, u16 *Ref_u16RxData);

SPI_Error_Status_t SPI_enuDMACtrl(SPI_No_t Copy_enuSPI_NO,SPI_DMA_State_t Copy_enuDMAState);
SPI_Error_Status_t SPI_enuDRAddress(SPI_No_t Copy_enuSPI_NO,u32** Ref_u32DR);


#endif