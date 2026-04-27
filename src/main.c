/*
 * main.c
 */

#include <stdio.h>

#include "../drivers/Adc/Adc.h"
#include "../drivers/Gpio/Gpio.h"
#include "../drivers/Lcd1602/Lcd1602.h"
#include "../drivers/Pwm/Pwm.h"
#include "../drivers/Timer/Timer.h"

static volatile uint16 gAdcSample = 0U;
static volatile uint8 gNewSampleReady = 0U;

static void App_EnablePeripherals(void)
{
    Gpio_EnablePortClock(GPIO_A);
    Gpio_EnablePortClock(GPIO_B);

    /* RCC APB2ENR ADC1EN bit */
    (*(volatile uint32 *)0x40023844UL) |= (1UL << 8U);
    /* RCC APB1ENR TIM3EN bit */
    (*(volatile uint32 *)0x40023840UL) |= (1UL << 1U);
}

static void App_ConfigPins(void)
{
    /* PA0 -> ADC input (LM35) */
    Gpio_Init(GPIO_A, 0U, GPIO_ANALOG, GPIO_NO_PULL_DOWN);

    /* PA6 -> TIM3_CH1 AF2 (fan PWM) */
    Gpio_Init(GPIO_A, 6U, GPIO_AF, GPIO_PUSH_PULL);
    Gpio_SetPinSpeed(GPIO_A, 6U, 0x03U);
    Gpio_SetAltFunction(GPIO_A, 6U, 2U);

    /* LCD pins on GPIOB */
    Gpio_Init(GPIO_B, 0U, GPIO_OUTPUT, GPIO_PUSH_PULL);  /* RS */
    Gpio_Init(GPIO_B, 1U, GPIO_OUTPUT, GPIO_PUSH_PULL);  /* EN */
    Gpio_Init(GPIO_B, 2U, GPIO_OUTPUT, GPIO_PUSH_PULL);  /* D4 */
    Gpio_Init(GPIO_B, 10U, GPIO_OUTPUT, GPIO_PUSH_PULL); /* D5 */
    Gpio_Init(GPIO_B, 12U, GPIO_OUTPUT, GPIO_PUSH_PULL); /* D6 */
    Gpio_Init(GPIO_B, 13U, GPIO_OUTPUT, GPIO_PUSH_PULL); /* D7 */
}

static uint16 App_ConvertAdcToTempCentiC(uint16 adc)
{
    /* LM35: 10mV/degC, ADC ref 3.3V, 12-bit full-scale 4095 */
    return (uint16)(((uint32)adc * 33000UL) / 4095UL);
}

static uint8 App_MapTempToDuty(uint16 tempCentiC)
{
    if (tempCentiC < 2500U)
    {
        return 0U;
    }
    if (tempCentiC < 3000U)
    {
        return 33U;
    }
    if (tempCentiC < 3500U)
    {
        return 66U;
    }

    return 100U;
}

static void App_OnAdcSample(uint16 sample)
{
    gAdcSample = sample;
    gNewSampleReady = 1U;
}


int main(void) {

    uint16 tempCentiC;
    uint8 fanDuty;
    char line1[17];
    char line2[17];

    App_EnablePeripherals();
    App_ConfigPins();

    /* TIM3 PWM frequency = 16MHz / ((15+1)*(49+1)) = 20kHz */
    Pwm_Init(TIMER3, PWM_CHANNEL_1, 15U, 49U);
    Pwm_SetDutyPercent(TIMER3, PWM_CHANNEL_1, 0U);
    Pwm_Start(TIMER3, PWM_CHANNEL_1);

    Lcd1602_Init();
    Lcd1602_WriteLine(0U, "Temp: --.-");
    Lcd1602_WriteLine(1U, "Fan:   0%");

    Adc_Init(ADC_RES_12BIT);
    Adc_ConfigSingleChannel_Continuous(ADC_CHANNEL_0);
    Adc_ReadSingleChannelAsync(App_OnAdcSample);
    Adc_StartConversion();

    while(1) {
        if (gNewSampleReady != 0U)
        {
            gNewSampleReady = 0U;

            tempCentiC = App_ConvertAdcToTempCentiC(gAdcSample);
            fanDuty = App_MapTempToDuty(tempCentiC);

            Pwm_SetDutyPercent(TIMER3, PWM_CHANNEL_1, fanDuty);

            (void)snprintf(line1, sizeof(line1), "Temp: %2u.%u%cC",
                           (unsigned int)(tempCentiC / 100U),
                           (unsigned int)((tempCentiC % 100U) / 10U),
                           (char)0xDF);
            (void)snprintf(line2, sizeof(line2), "Fan: %3u%%", (unsigned int)fanDuty);

            Lcd1602_WriteLine(0U, line1);
            Lcd1602_WriteLine(1U, line2);
        }

    }

    return 0;
}
