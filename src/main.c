/*
 * main.c
 */

#include <stdio.h>
#include <sys/types.h>

#include "Adc.h"
#include "Gpio.h"
#include "Adc.h"
#include "Lcd1602.h"
#include "Pwm.h"
#include "Rcc.h"
#include "Timer.h"
#include "AppSm.h"

static volatile uint16 gAdcSample = 0U;
static volatile uint8 gNewSampleReady = 0U;

static void App_EnablePeripherals(void)
{
    Gpio_EnablePortClock(GPIO_A);
    Gpio_EnablePortClock(GPIO_D);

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
    Gpio_Init(GPIO_D, LCD_RS_PIN, GPIO_OUTPUT, GPIO_PUSH_PULL);  /* RS */
    Gpio_Init(GPIO_D, LCD_EN_PIN, GPIO_OUTPUT, GPIO_PUSH_PULL);  /* EN */
    Gpio_Init(GPIO_D, LCD_D4_PIN, GPIO_OUTPUT, GPIO_PUSH_PULL);  /* D4 */
    Gpio_Init(GPIO_D, LCD_D5_PIN, GPIO_OUTPUT, GPIO_PUSH_PULL); /* D5 */
    Gpio_Init(GPIO_D, LCD_D6_PIN, GPIO_OUTPUT, GPIO_PUSH_PULL); /* D6 */
    Gpio_Init(GPIO_D, LCD_D7_PIN, GPIO_OUTPUT, GPIO_PUSH_PULL); /* D7 */

}

static uint16 App_ConvertAdcToTempC (uint16 adc)
{
    /* LM35: 10mV/degC, ADC ref 3.3V, 12-bit full-scale 4096 */
    // return (uint16)(((uint32)adc * 3300UL) / 40960UL);
    return (uint16)(((uint32)adc * 330UL) / 4095UL);
}


static void App_OnAdcSample(uint16 sample)
{
    if (gNewSampleReady == 0U)   // ← only store if main has consumed last one
    {
        gAdcSample = sample;
        gNewSampleReady = 1U;
    }
}


int main(void)
{
    App_EnablePeripherals();
    App_ConfigPins();

    Lcd1602_Init();
    Lcd1602_WriteLine(0U, "Temp: --.-");
    Lcd1602_WriteLine(1U, "Fan:   0%");

    Pwm_Init(TIMER3, PWM_CHANNEL_1, 15U, 49U);
    Pwm_SetDutyPercent(TIMER3, PWM_CHANNEL_1, 0U);       // start with fan off
    Pwm_Start(TIMER3, PWM_CHANNEL_1);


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
            uint16 tempC = App_ConvertAdcToTempC(gAdcSample);
            AppSm_Process(tempC);
            Adc_ReenableInterrupt();  // ← add this
        }
    }

    return 0;
}

/* Stub for embedded systems without dynamic memory heap */
extern char end; /* Defined by the linker */

char *heap_end = 0;

/* sbrk - Increment the data segment pointer */
caddr_t _sbrk(int increment)
{
    char *prev_heap_end = heap_end;

    if (heap_end == 0) {
        heap_end = &end;
    }

    heap_end += increment;

    return (caddr_t)prev_heap_end;
}





// /*
//  * main.c
//  */

// #include <stdio.h>
// #include <sys/types.h>

// #include "Adc.h"
// #include "Gpio.h"
// #include "Lcd1602.h"
// #include "Pwm.h"
// #include "Rcc.h"
// #include "Timer.h"
// #include "AppSm.h"

// static volatile uint16 gAdcSample = 0U;
// static volatile uint8 gNewSampleReady = 0U;

// static void App_EnablePeripherals(void)
// {
//     Gpio_EnablePortClock(GPIO_A);
//     Gpio_EnablePortClock(GPIO_D);

//     Rcc_EnableClock(RCC_BUS_APB2, RCC_APB2_ADC1EN_BIT);
//     Rcc_EnableClock(RCC_BUS_APB1, RCC_APB1_TIM3EN_BIT);
// }

// static void App_ConfigPins(void)
// {
//     /* PA0 -> ADC input (LM35) */
//     Gpio_Init(GPIO_A, 0U, GPIO_ANALOG, GPIO_NO_PULL_DOWN);

//     /* PA6 -> TIM3_CH1 AF2 (fan PWM) */
//     Gpio_Init(GPIO_A, 6U, GPIO_AF, GPIO_PUSH_PULL);
//     Gpio_SetPinSpeed(GPIO_A, 6U, 0x03U);
//     Gpio_SetAltFunction(GPIO_A, 6U, 2U);    // AF2 for TIM3_CH1 PIN6

//     /* LCD pins on GPIOB */
//     Gpio_Init(GPIO_D, LCD_RS_PIN, GPIO_OUTPUT, GPIO_PUSH_PULL);  /* RS */
//     Gpio_Init(GPIO_D, LCD_EN_PIN, GPIO_OUTPUT, GPIO_PUSH_PULL);  /* EN */
//     Gpio_Init(GPIO_D, LCD_D4_PIN, GPIO_OUTPUT, GPIO_PUSH_PULL);  /* D4 */
//     Gpio_Init(GPIO_D, LCD_D5_PIN, GPIO_OUTPUT, GPIO_PUSH_PULL); /* D5 */
//     Gpio_Init(GPIO_D, LCD_D6_PIN, GPIO_OUTPUT, GPIO_PUSH_PULL); /* D6 */
//     Gpio_Init(GPIO_D, LCD_D7_PIN, GPIO_OUTPUT, GPIO_PUSH_PULL); /* D7 */

//     Gpio_Init(GPIO_D, ALARM_LED_PIN, GPIO_OUTPUT, GPIO_PUSH_PULL); 
// }

// static uint16 App_ConvertAdcToTempC (uint16 adc)
// {
//     /* LM35: 10mV/degC, ADC ref 3.3V, 12-bit full-scale 4095
//        Returns integer degrees Celsius (e.g. 25) */
//     return (uint16)(((uint32)adc * 330UL) / 4095UL);
// }


// static void App_OnAdcSample(uint16 sample)
// {
//     gAdcSample = sample;
//     gNewSampleReady = 1U;

//     /* Debug: indicate ADC callback fired by turning on alarm LED briefly */
//     Gpio_WritePin(ALARM_LED_PORT, ALARM_LED_PIN, 1U);
// }


// int main(void)
// {
//     App_EnablePeripherals();
//     App_ConfigPins();

//     Pwm_Init(TIMER3, PWM_CHANNEL_1, 15U, 49U);
//     Pwm_SetDutyPercent(TIMER3, PWM_CHANNEL_1, 0U);       // start with fan off
//     Pwm_Start(TIMER3, PWM_CHANNEL_1);
//     /* TEMP TEST: force 50% duty to verify PWM output/motor wiring in Proteus */
//     Pwm_SetDutyPercent(TIMER3, PWM_CHANNEL_1, 50U);

//     Lcd1602_Init();
//     Lcd1602_WriteLine(0U, "Temp: --.-");
//     Lcd1602_WriteLine(1U, "Fan:   0%");

//     Adc_Init(ADC_RES_12BIT);
//     Adc_ConfigSingleChannel_Continuous(ADC_CHANNEL_0);
//     Adc_ReadSingleChannelAsync(App_OnAdcSample);
//     Adc_StartConversion();

//     AppSm_Init();

//     while(1)
//     {
//         if (gNewSampleReady != 0U)
//         {
//             gNewSampleReady = 0U;
//             uint16 tempC  = App_ConvertAdcToTempC (gAdcSample);
//             AppSm_Process(tempC );
//         }
//     }

//     return 0;
// }

// /* Stub for embedded systems without dynamic memory heap */
// extern char end; /* Defined by the linker */

// char *heap_end = 0;

// /* sbrk - Increment the data segment pointer */
// caddr_t _sbrk(int increment)
// {
//     char *prev_heap_end = heap_end;

//     if (heap_end == 0) {
//         heap_end = &end;
//     }

//     heap_end += increment;

//     return (caddr_t)prev_heap_end;
// }