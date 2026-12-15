#include "STD_types.h"
#include "Bit_math.h"
#include "rcc.h"
#include "GPIO.h"
#include "NVIC.h"
#include "SPI.h"

static volatile u8 g_u8SpiDoneFlag = 0;

static void SPI1_Callback(void)
{
    g_u8SpiDoneFlag = 1;
}

int main(void)
{
    u16 Loc_u16TxByte = 0xA5;
    u16 Loc_u16RxByte = 0x00;

    /* 1. Enable Clocks for GPIOA, GPIOC, and SPI1 */
    RCC_enuCTRLPeripheral(Peripheral_GPIOA, Peripheral_Enable);
    RCC_enuCTRLPeripheral(Peripheral_GPIOC, Peripheral_Enable);
    RCC_enuCTRLPeripheral(Peripheral_SPI1, Peripheral_Enable);

    /* 2. Configure On-Board LED (PC13 - Active Low, initially OFF = HIGH) */
    PIN_PORT_Conf_t strLedPin = {
        .PORT      = GPIO_PORTC,
        .PIN       = PIN13,
        .PIN_Mode  = Mode_General_Purpose_Output,
        .PIN_Type  = Push_Pull,
        .PIN_Speed = Low_Speed,
        .PIN_PUPD  = No_pull_up_pull_down,
        .PIN_State = PIN_HIGH
    };
    GPIO_enuPinInit(&strLedPin);

    /* 3. Configure SPI1 Pins: PA5 (SCK), PA6 (MISO), PA7 (MOSI) -> AF5 */
    PIN_PORT_Conf_t strSpiPin = {
        .PORT      = GPIO_PORTA,
        .PIN_Mode  = Mode_Alternate_Function,
        .PIN_Type  = Push_Pull,
        .PIN_Speed = Very_High_Speed,
        .PIN_PUPD  = No_pull_up_pull_down,
        .PIN_AF    = AF5,
        .PIN_State = PIN_LOW
    };

    strSpiPin.PIN = PIN5; /* SCK */
    GPIO_enuPinInit(&strSpiPin);

    strSpiPin.PIN = PIN6; /* MISO */
    GPIO_enuPinInit(&strSpiPin);

    strSpiPin.PIN = PIN7; /* MOSI */
    GPIO_enuPinInit(&strSpiPin);

    /* 4. Configure SPI1 as Master, 8-bit, Software NSS */
    SPI_cfg_t strSpiCfg = {
        .MSTR         = Master_Mode,
        .DFF          = _8_bit,
        .CPHA         = read_at_first_transition,
        .CPOL         = low_when_idle,
        .BR           = fPCLK_16,
        .LSBFIRST     = MSB_transmitted_first,
        .CRC          = CRC_Disable,
        .SPI_NSS_Mode = SPI_NSS_Hardware_Output
    };
    SPI_enuInit(SPI_1, &strSpiCfg);

    /* 5. Register Callback & Enable SPI1 IRQ in NVIC */
    SPI_enuSetCbf(SPI_1, SPI1_Callback);
    NVIC_enuEnableIRQ(NVIC_IRQ_SPI1);

    /* 6. Send 0xA5 and Receive into Loc_u16RxByte */
    SPI_enuSendRecieve(SPI_1, Loc_u16TxByte, &Loc_u16RxByte);

    /* Wait until SPI1_IRQHandler finishes and fires SPI1_Callback */
    while (g_u8SpiDoneFlag == 0);

    /* 7. Verify: If Rx == Tx (0xA5), turn ON PC13 LED */
    if (Loc_u16RxByte == Loc_u16TxByte)
    {
        GPIO_enuPinWrite(GPIO_PORTC, PIN13, PIN_LOW);
    }

    while (1)
    {
    }
    return 0;
}