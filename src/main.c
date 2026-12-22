#include "STD_types.h"
#include "rcc.h"
#include "GPIO.h"
#include "NVIC.h"
#include "Sched.h"
#include "ADC.h"

static volatile u16 g_u16ADC_Val = 0;
static volatile u8  g_u8Duty     = 0;   /* 0 -> 10 */
static volatile u8  g_u8PwmCnt   = 0;   /* 0 -> 9  */

/* Runnable 1: بتسحب قراءة الـ ADC وتحوّلها لنسبة إضاءة */
static void App_UpdateDuty_Runnable(void)
{
    ADC_enuGetRegularData(ADC_1, Channel_0, (u16 *)&g_u16ADC_Val);
    g_u8Duty = (u8)((g_u16ADC_Val * 10UL) / 4095UL);
}

/* Runnable 2: Software PWM بتشتغل كل 1 ms (Active High لليد الخارجية) */
static void App_SoftPWM_Runnable(void)
{
    if (g_u8PwmCnt < g_u8Duty)
    {
        GPIO_enuPinWrite(GPIO_PORTA, PIN1, PIN_HIGH); /* تنوّر */
    }
    else
    {
        GPIO_enuPinWrite(GPIO_PORTA, PIN1, PIN_LOW);  /* تطفي */
    }

    g_u8PwmCnt++;
    if (g_u8PwmCnt >= 10)
    {
        g_u8PwmCnt = 0;
    }
}

int main(void)
{
    /* 1. تفعيل الـ Clocks للـ GPIOA و ADC1 */
    RCC_enuCTRLPeripheral(Peripheral_GPIOA, Peripheral_Enable);
    RCC_enuCTRLPeripheral(Peripheral_ADC1, Peripheral_Enable);

    /* 2. PA0 -> Analog (Potentiometer - Channel 0) */
    PIN_PORT_Conf_t Loc_strADCPin = {
        .PORT      = GPIO_PORTA,
        .PIN       = PIN0,
        .PIN_Mode  = Mode_Analog,
        .PIN_Speed = Low_Speed,
        .PIN_PUPD  = No_pull_up_pull_down,
        .PIN_Type  = Push_Pull,
        .PIN_AF    = AF0,
        .PIN_State = PIN_LOW
    };
    GPIO_enuPinInit(&Loc_strADCPin);

    /* 3. PA1 -> Output (External LED) */
    PIN_PORT_Conf_t Loc_strLEDPin = {
        .PORT      = GPIO_PORTA,
        .PIN       = PIN1,
        .PIN_Mode  = Mode_General_Purpose_Output,
        .PIN_Speed = Low_Speed,
        .PIN_PUPD  = No_pull_up_pull_down,
        .PIN_Type  = Push_Pull,
        .PIN_AF    = AF0,
        .PIN_State = PIN_LOW
    };
    GPIO_enuPinInit(&Loc_strLEDPin);

    /* 4. تهيئة ADC1 في وضع Runnable بقناة واحدة (Channel_0) */
    ADC_cfg_t Loc_strADC_cfg = {
        .ADC_No = ADC_1,
        .Resolution = _12_Bit_,
        .Data_Alignment = Right_Alignment,
        .Conversion_Mode = Single_conversion_mode,
        .ADCPRE = PCLK2_by_4,
        .ADC_Reading_MODE = ADC_MODE_Runnable,
        .Regular_Num_Of_Channels = 1,
        .Regular_Channels_cfg = {
            { .Channel_No = Channel_0, .Channel_Sampling_Time = _84_cycles }
        },
        .Injected_Num_Of_Channels = 0,
        .Injected_Auto = Injected_Auto_Disable
    };
    ADC_enuInit(&Loc_strADC_cfg);

    /* 5. تهيئة الـ Scheduler وتسجيل الـ Runnables */
    Sched_enuInit();

    Sched_Runnable_t Loc_strADCRunnable = {
        .p2f           = ADC_vRunnable,
        .CyclicTime_ms = 5,
        .periorty      = 0,
        .first_delay   = 0
    };
    Sched_Runnable_t Loc_strDutyRunnable = {
        .p2f           = App_UpdateDuty_Runnable,
        .CyclicTime_ms = 20,
        .periorty      = 1,
        .first_delay   = 5
    };
    Sched_Runnable_t Loc_strPwmRunnable = {
        .p2f           = App_SoftPWM_Runnable,
        .CyclicTime_ms = 1,
        .periorty      = 2,
        .first_delay   = 0
    };

    Sched_enuAddRunnable(&Loc_strADCRunnable);
    Sched_enuAddRunnable(&Loc_strDutyRunnable);
    Sched_enuAddRunnable(&Loc_strPwmRunnable);

    /* 6. ابدأ التحويل وشغّل الـ Scheduler */
    ADC_enuStartRegularConversion(ADC_1);
    Sched_Start();

    while (1)
    {
    }
}