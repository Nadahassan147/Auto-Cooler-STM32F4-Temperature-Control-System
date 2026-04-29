/*
 * main.c
 */

#include <stdio.h>
#include <sys/types.h>

#include "Adc.h"
#include "Gpio.h"
#include "Lcd1602.h"
#include "Pwm.h"
#include "Rcc.h"
#include "Timer.h"
#include "AppSm.h"


static volatile uint8  App_AdcReady = 0U;
static volatile uint16 App_RawAdc   = 0U;


static void App_EnablePeripherals(void)
{
    Gpio_EnablePortClock(GPIO_A);
    Gpio_EnablePortClock(GPIO_D);

    Rcc_EnableClock(RCC_BUS_APB2, RCC_APB2_ADC1EN_BIT);
    Rcc_EnableClock(RCC_BUS_APB1, RCC_APB1_TIM3EN_BIT);
    Rcc_EnableClock(RCC_BUS_APB1, RCC_APB1_TIM2EN_BIT);
}

static void App_ConfigPins(void)
{
    /* PA0 -> ADC input (LM35) */
    Gpio_Init(GPIO_A, 0U, GPIO_ANALOG, GPIO_NO_PULL_DOWN);

    /* PA6 -> TIM3_CH1 AF2 (fan PWM) */
    Gpio_Init(GPIO_A, 6U, GPIO_AF, GPIO_PUSH_PULL);
    Gpio_SetPinSpeed(GPIO_A, 6U, 0x03U);
    Gpio_SetAltFunction(GPIO_A, 6U, 2U);

    /* LCD pins on GPIOD */
    Gpio_Init(GPIO_D, LCD_RS_PIN, GPIO_OUTPUT, GPIO_PUSH_PULL);
    Gpio_Init(GPIO_D, LCD_EN_PIN, GPIO_OUTPUT, GPIO_PUSH_PULL);
    Gpio_Init(GPIO_D, LCD_D4_PIN, GPIO_OUTPUT, GPIO_PUSH_PULL);
    Gpio_Init(GPIO_D, LCD_D5_PIN, GPIO_OUTPUT, GPIO_PUSH_PULL);
    Gpio_Init(GPIO_D, LCD_D6_PIN, GPIO_OUTPUT, GPIO_PUSH_PULL);
    Gpio_Init(GPIO_D, LCD_D7_PIN, GPIO_OUTPUT, GPIO_PUSH_PULL);
}

static uint16 App_ConvertAdcToTempC(uint16 adc)
{
    /* LM35: 10 mV/°C, Vref = 3.3 V, 12-bit → 4095 counts
       Result in tenths of °C  (e.g. 253 = 25.3 °C) */
    return (uint16)(((uint32)adc * 3300UL) / 4095UL);
}

static void App_AdcCallback(uint16 result)
{
    App_RawAdc   = result;
    App_AdcReady = 1U;
}

int main(void)
{
    App_EnablePeripherals();
    App_ConfigPins();

    Lcd1602_Init();
    Lcd1602_WriteLine(0U, "Temp: --.-");
    Lcd1602_WriteLine(1U, "Fan:   0%");

    Pwm_Init(TIMER3, PWM_CHANNEL_1, 15U, 49U);
    Pwm_SetDutyPercent(TIMER3, PWM_CHANNEL_1, 0U);
    Pwm_Start(TIMER3, PWM_CHANNEL_1);

    Adc_Init(ADC_RES_12BIT);
    Adc_ConfigSingleChannel_OneShot(ADC_CHANNEL_0);
    AppSm_Init();

    /* Kick off the first conversion */
    Adc_ReadSingleChannelAsync(App_AdcCallback);
    Adc_StartConversion();

    while (1)
    {
        if (App_AdcReady)
        {
            App_AdcReady = 0U;

            uint16 tempTenth = App_ConvertAdcToTempC(App_RawAdc);
            AppSm_Process(tempTenth);

            /* Wait 100 ms then schedule the next one-shot conversion */
            Timer_DelayMs(TIMER2, 100U);
            Adc_ReadSingleChannelAsync(App_AdcCallback);
            Adc_StartConversion();
        }
    }

    return 0;
}

/* ── Newlib heap stub ── */
extern char  end;
char        *heap_end = 0;

caddr_t _sbrk(int increment)
{
    char *prev_heap_end = heap_end;
    if (heap_end == 0) { heap_end = &end; }
    heap_end += increment;
    return (caddr_t)prev_heap_end;
}