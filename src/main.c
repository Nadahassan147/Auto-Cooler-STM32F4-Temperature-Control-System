/*
 * main.c
 */

#include <stdio.h>

#include "../drivers/Adc/Adc.h"
#include "../drivers/Gpio/Gpio.h"
#include "../drivers/Lcd1602/Lcd1602.h"
#include "../drivers/Pwm/Pwm.h"
#include "../drivers/Rcc/Rcc.h"
#include "../drivers/Timer/Timer.h"
#include "../AppSm/AppSm.h"   

static volatile uint16 gAdcSample = 0U;
static volatile uint8 gNewSampleReady = 0U;

static void App_EnablePeripherals(void)
{
    Gpio_EnablePortClock(GPIO_A);
    Gpio_EnablePortClock(GPIO_B);

    Rcc_EnableClock(RCC_BUS_APB2, RCC_APB2_ADC1EN_BIT);
    Rcc_EnableClock(RCC_BUS_APB1, RCC_APB1_TIM3EN_BIT);
}

static void App_ConfigPins(void)
{
    /* PA0 -> ADC input (LM35) */
    Gpio_Init(GPIO_A, 0U, GPIO_ANALOG, GPIO_NO_PULL_DOWN);

    /* PA6 -> TIM3_CH1 AF2 (fan PWM) */
    Gpio_Init(GPIO_A, 6U, GPIO_AF, GPIO_PUSH_PULL);
    Gpio_SetPinSpeed(GPIO_A, 6U, 0x03U);
    Gpio_SetAltFunction(GPIO_A, 6U, 2U);    // AF2 for TIM3_CH1 PIN6

    /* LCD pins on GPIOB */
    Gpio_Init(GPIO_B, 0U, GPIO_OUTPUT, GPIO_PUSH_PULL);  /* RS */
    Gpio_Init(GPIO_B, 1U, GPIO_OUTPUT, GPIO_PUSH_PULL);  /* EN */
    Gpio_Init(GPIO_B, 2U, GPIO_OUTPUT, GPIO_PUSH_PULL);  /* D4 */
    Gpio_Init(GPIO_B, 10U, GPIO_OUTPUT, GPIO_PUSH_PULL); /* D5 */
    Gpio_Init(GPIO_B, 12U, GPIO_OUTPUT, GPIO_PUSH_PULL); /* D6 */
    Gpio_Init(GPIO_B, 13U, GPIO_OUTPUT, GPIO_PUSH_PULL); /* D7 */

    Gpio_Init(GPIO_B, 5U, GPIO_OUTPUT, GPIO_PUSH_PULL); 
}

static uint16 App_ConvertAdcToTempC (uint16 adc)
{
    /* LM35: 10mV/degC, ADC ref 3.3V, 12-bit full-scale 4096 */
    return (uint16)(((uint32)adc * 3300UL) / 40960UL);
}

static uint8 App_MapTempToDuty(uint16 tempC )          // increase fan duty (speed) in steps with temperature
{
    if (tempC  < 25U)  { return 0U;   }
    if (tempC  < 30U)  { return 33U;  }
    if (tempC  < 35U)  { return 66U;  }
    return 100U;
}

static void App_OnAdcSample(uint16 sample)
{
    gAdcSample = sample;
    gNewSampleReady = 1U;
}


int main(void)
{
    App_EnablePeripherals();
    App_ConfigPins();

    Pwm_Init(TIMER3, PWM_CHANNEL_1, 15U, 49U);
    Pwm_SetDutyPercent(TIMER3, PWM_CHANNEL_1, 0U);       // start with fan off
    Pwm_Start(TIMER3, PWM_CHANNEL_1);

    Lcd1602_Init();
    Lcd1602_WriteLine(0U, "Temp: --.-");
    Lcd1602_WriteLine(1U, "Fan:   0%");

    Adc_Init(ADC_RES_12BIT);
    Adc_ConfigSingleChannel_Continuous(ADC_CHANNEL_0);
    Adc_ReadSingleChannelAsync(App_OnAdcSample);
    Adc_StartConversion();

    AppSm_Init();

    while(1)
    {
        if (gNewSampleReady != 0U)
        {
            gNewSampleReady = 0U;
            uint16 tempC  = App_ConvertAdcToTempC (gAdcSample);
            AppSm_Process(tempC );
        }
    }

    return 0;
}