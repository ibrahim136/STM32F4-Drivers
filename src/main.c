#include "STD_types.h"
#include "rcc.h"
#include "GPIO.h"
#include "NVIC.h"
#include "DMA.h"

#define ARR_SIZE 10

u32 Src_Arr[ARR_SIZE] = {10, 20, 30, 40, 50, 60, 70, 80, 90, 100};
u32 Des_Arr[ARR_SIZE] = {0};

PIN_PORT_Conf_t Led_Pin = {
    .PORT      = GPIO_PORTC,
    .PIN       = PIN13,
    .PIN_Mode  = Mode_General_Purpose_Output,
    .PIN_Type  = Push_Pull,
    .PIN_Speed = Low_Speed,
    .PIN_PUPD  = No_pull_up_pull_down,
    .PIN_AF    = AF0,
    .PIN_State = PIN_HIGH 
};

void DMA_TransferComplete_Cbf(void)
{
    u8 match = 1;
    for (u8 i = 0; i < ARR_SIZE; i++)
    {
        if (Des_Arr[i] != Src_Arr[i])
        {
            match = 0;
            break;
        }
    }

    if (match == 1)
    {
        GPIO_enuPinWrite(GPIO_PORTC, PIN13, PIN_LOW);
    }
}

int main(void)
{

    RCC_enuCTRLPeripheral(Peripheral_GPIOC, Peripheral_Enable);
    RCC_enuCTRLPeripheral(Peripheral_DMA2, Peripheral_Enable);


    GPIO_enuPinInit(&Led_Pin);


    Stream_cfg_t Stream0_Cfg = {
        .Stream_No  = Stream_0,
        .Channel_No = Channel_0,
        .TCIE       = Transfer_complete_interrupt_enable,
        .DIR        = Memory_to_memory,
        .PFCTRL     = DMA,
        .PINC       = Prepheral_incremental, 
        .MINC       = Memory_incremental,    
        .PSIZE      = P_Word,                
        .MSIZE      = M_Word,                
        .PL         = High
    };

    DMA_cfg_t DMA2_Cfg = {
        .Streams_cfg = {&Stream0_Cfg, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}
    };


    DMA_Configure(DMA_2, &DMA2_Cfg);
    DMA_SefCbf(DMA_2, Stream_0, DMA_TransferComplete_Cbf);

    NVIC_enuEnableIRQ(NVIC_IRQ_DMA2_Stream0);

    DMA_MemCpy(DMA_2, Stream_0, Des_Arr, Src_Arr, ARR_SIZE);
    DMA_Enable(DMA_2, Stream_0);

    while (1)
    {
    }
}