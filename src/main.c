#include "HSerial.h"
#include "GPIO.h"
#include "rcc.h"

static volatile u8 g_uart_tx_done = 0;
static volatile u8 g_uart_rx_done = 0;
static volatile u8 g_spi_tx_done  = 0;
static volatile u8 g_spi_rx_done  = 0;

static void UART_TxDone(void) { g_uart_tx_done = 1; }
static void UART_RxDone(void) { g_uart_rx_done = 1; }
static void SPI_TxDone(void)  { g_spi_tx_done  = 1; }
static void SPI_RxDone(void)  { g_spi_rx_done  = 1; }

static void LED_Init(void)
{
    RCC_enuCTRLPeripheral(Peripheral_GPIOC, Peripheral_Enable);
    PIN_PORT_Conf_t led = {
        .PORT      = GPIO_PORTC,
        .PIN       = PIN13,
        .PIN_State = PIN_HIGH, /* Off initially (active LOW) */
        .PIN_Speed = Low_Speed,
        .PIN_PUPD  = No_pull_up_pull_down,
        .PIN_Mode  = Mode_General_Purpose_Output,
        .PIN_Type  = Push_Pull,
        .PIN_AF    = AF0
    };
    GPIO_enuPinInit(&led);
}

static void LED_Set(u8 on)
{
    GPIO_enuPinWrite(GPIO_PORTC, PIN13, on ? PIN_LOW : PIN_HIGH);
}

static u8 WaitFlag(volatile u8 *flag)
{
    u32 timeout = 2000000UL;
    while ((*flag == 0) && (timeout > 0))
    {
        timeout--;
    }
    return *flag;
}

static void ClearBuf(u16 *buf, u64 size)
{
    for (u64 i = 0; i < size; i++) buf[i] = 0;
}

static u8 CompareBuf(const u16 *a, const u16 *b, u64 size)
{
    for (u64 i = 0; i < size; i++)
    {
        if (a[i] != b[i]) return 0;
    }
    return 1;
}

volatile u8 uart_it_ok  = 0;
volatile u8 uart_dma_ok = 0;
volatile u8 spi_it_ok   = 0;
volatile u8 spi_dma_ok  = 0;

int main(void)
{
    LED_Init();

    const HSerial_inst_t *uart = nullptr;
    const HSerial_inst_t *spi  = nullptr;

    HSerial_cfg_t uart_cfg = {
        .Bus     = BUS_UART,
        .UART_No = UART1,
        .UART_PINs = {
            .TX = UART1_TX_PA9,
            .RX = UART1_RX_PA10
        },
        .UART_DMA = {
            .TX = UART1_TX_DMA2_S7_C4,
            .RX = UART1_RX_DMA2_S5_C4
        },
        .UART_cfg = {
            .BaudRate        = 9600,
            .Parity          = No_Parity,
            .Data_Size       = UART_8_bit,
            .Over_Sampling   = Over_16,
            .Reciever        = Reciever_Enable,
            .Transmitter     = Transmitter_Enable,
            .Interrupt_Flags = 0,
            .Stop_bit        = _1_Stop_bit
        }
    };

    HSerial_cfg_t spi_cfg = {
        .Bus    = BUS_SPI,
        .SPI_No = SPI_1,
        .SPI_PINs = {
            .SCK  = SPI1_SCK_PA5,
            .MISO = SPI1_MISO_PA6,
            .MOSI = SPI1_MOSI_PA7,
            .NSS  = SPI_NSS_NotUsed
        },
        .SPI_DMA = {
            .TX = SPI1_TX_DMA2_S3_C3,
            .RX = SPI1_RX_DMA2_S0_C3
        },
        .SPI_cfg = {
            .MSTR         = Master_Mode,
            .DFF          = SPI_8_bit,
            .CPHA         = read_at_first_transition,
            .CPOL         = low_when_idle,
            .BR           = fPCLK_16,
            .LSBFIRST     = MSB_transmitted_first,
            .CRC          = CRC_Disable,
            .SPI_NSS_Mode = SPI_NSS_Software
        }
    };

    if (HSerial_Init_CreateInstance(&uart_cfg, &uart) != HSerial_OK) while (1);
    if (HSerial_Init_CreateInstance(&spi_cfg,  &spi)  != HSerial_OK) while (1);

    uart->SetCbf(uart, UART_TxDone, HSerial_TXCbf);
    uart->SetCbf(uart, UART_RxDone, HSerial_RXCbf);
    spi->SetCbf(spi,   SPI_TxDone,  HSerial_TXCbf);
    spi->SetCbf(spi,   SPI_RxDone,  HSerial_RXCbf);

    u16 tx_data[5] = {0x11, 0x22, 0x33, 0x44, 0x55};
    u16 rx_data[5] = {0};
    HSerial_Buffer_t tx_buf = { .buffer = tx_data, .size = 5 };
    HSerial_Buffer_t rx_buf = { .buffer = rx_data, .size = 5 };

    /* 1) UART Send & Recv by IT (arm RX first for loopback) */
    g_uart_tx_done = 0; g_uart_rx_done = 0;
    ClearBuf(rx_data, 5);
    if (uart->RecvBuffer(uart, &rx_buf) == HSerial_OK &&
        uart->SendBuffer(uart, &tx_buf) == HSerial_OK &&
        WaitFlag(&g_uart_tx_done) && WaitFlag(&g_uart_rx_done) &&
        CompareBuf(tx_data, rx_data, 5))
    {
        uart_it_ok = 1;
    }

    /* 2) UART Send & Recv by DMA (arm RX first for loopback) */
    g_uart_tx_done = 0; g_uart_rx_done = 0;
    ClearBuf(rx_data, 5);
    if (uart->RecvBufferDMA(uart, &rx_buf) == HSerial_OK &&
        uart->SendBufferDMA(uart, &tx_buf) == HSerial_OK &&
        WaitFlag(&g_uart_tx_done) && WaitFlag(&g_uart_rx_done) &&
        CompareBuf(tx_data, rx_data, 5))
    {
        uart_dma_ok = 1;
    }

    /* 3) SPI Send & Recv by IT (separate because SPI shares 1 IRQ callback) */
    g_spi_tx_done = 0; g_spi_rx_done = 0;
    ClearBuf(rx_data, 5);
    u16 expected_dummy[5] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
    if (spi->SendBuffer(spi, &tx_buf) == HSerial_OK && WaitFlag(&g_spi_tx_done) &&
        spi->RecvBuffer(spi, &rx_buf) == HSerial_OK && WaitFlag(&g_spi_rx_done) &&
        CompareBuf(expected_dummy, rx_data, 5))
    {
        spi_it_ok = 1;
    }

    /* 4) SPI Send & Recv by DMA (separate streams -> full duplex loopback!) */
    g_spi_tx_done = 0; g_spi_rx_done = 0;
    ClearBuf(rx_data, 5);
    if (spi->RecvBufferDMA(spi, &rx_buf) == HSerial_OK &&
        spi->SendBufferDMA(spi, &tx_buf) == HSerial_OK &&
        WaitFlag(&g_spi_tx_done) && WaitFlag(&g_spi_rx_done) &&
        CompareBuf(tx_data, rx_data, 5))
    {
        spi_dma_ok = 1;
    }

    /* Result: PC13 solid ON if all 4 passed; blinking if any failed */
    if (uart_it_ok && uart_dma_ok && spi_it_ok && spi_dma_ok)
    {
        LED_Set(1);
        while (1);
    }
    else
    {
        while (1)
        {
            LED_Set(1);
            for (volatile u32 i = 0; i < 300000; i++);
            LED_Set(0);
            for (volatile u32 i = 0; i < 300000; i++);
        }
    }
}