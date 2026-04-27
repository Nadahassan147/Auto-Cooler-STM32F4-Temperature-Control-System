/*
 * AppSm.c
 */

#include "AppSm.h"
#include "../Pwm/Pwm.h"
#include "../Timer/Timer.h"
#include "../Lcd1602/Lcd1602.h"
#include "../Gpio/Gpio.h"

#include <stdio.h>

/* ── Alarm LED pin (example: PB5) ── */
#define ALARM_LED_PORT   GPIO_B
#define ALARM_LED_PIN    5U

/* ── Static state ── */
static AppSm_State gCurrentState = APP_STATE_IDLE;

/* ──────────────────────────────────────────
 *  Internal helpers
 * ────────────────────────────────────────── */

static uint8 App_MapTempToDuty(uint16 tempCentiC)
{
    if (tempCentiC < 2500U) { return 0U;   }
    if (tempCentiC < 3000U) { return 33U;  }
    if (tempCentiC < 3500U) { return 66U;  }
    return 100U;
}

static void App_UpdateDisplay(uint16 tempCentiC, uint8 duty, uint8 overheat)
{
    char line1[17];
    char line2[17];

    (void)snprintf(line1, sizeof(line1), "Temp: %2u.%u%cC",
                   (unsigned int)(tempCentiC / 100U),
                   (unsigned int)((tempCentiC % 100U) / 10U),
                   (char)0xDF);

    if (overheat)
    {
        (void)snprintf(line2, sizeof(line2), "!! OVERHEAT !!");
    }
    else
    {
        (void)snprintf(line2, sizeof(line2), "Fan: %3u%%", (unsigned int)duty);
    }

    Lcd1602_WriteLine(0U, line1);
    Lcd1602_WriteLine(1U, line2);
}

static AppSm_Event App_ClassifyTemp(uint16 tempCentiC)
{
    if (tempCentiC >= 4000U) { return APP_EVT_TEMP_ABOVE_40; }
    if (tempCentiC >= 2500U) { return APP_EVT_TEMP_25_TO_40; }
    return APP_EVT_TEMP_BELOW_25;
}

/* ──────────────────────────────────────────
 *  State handlers  (Mealy: output depends on
 *  current state + current event)
 * ────────────────────────────────────────── */

static AppSm_State App_HandleIdle(AppSm_Event evt, uint16 tempCentiC)
{
    switch (evt)
    {
        case APP_EVT_TEMP_BELOW_25:
            /* Output: fan OFF, show temp */
            Pwm_SetDutyPercent(TIMER3, PWM_CHANNEL_1, 0U);
            App_UpdateDisplay(tempCentiC, 0U, 0U);
            return APP_STATE_IDLE;          /* stay */

        case APP_EVT_TEMP_25_TO_40:
        case APP_EVT_TEMP_ABOVE_40:
        {
            /* Output: start fan, show temp+duty */
            uint8 duty = App_MapTempToDuty(tempCentiC);
            Pwm_SetDutyPercent(TIMER3, PWM_CHANNEL_1, duty);
            App_UpdateDisplay(tempCentiC, duty, 0U);
            return APP_STATE_COOLING;       /* transition */
        }

        default:
            return APP_STATE_IDLE;
    }
}

static AppSm_State App_HandleCooling(AppSm_Event evt, uint16 tempCentiC)
{
    switch (evt)
    {
        case APP_EVT_TEMP_BELOW_25:
            /* Output: fan OFF, back to idle */
            Pwm_SetDutyPercent(TIMER3, PWM_CHANNEL_1, 0U);
            App_UpdateDisplay(tempCentiC, 0U, 0U);
            return APP_STATE_IDLE;          /* transition */

        case APP_EVT_TEMP_25_TO_40:
        {
            /* Output: recalculate duty, update LCD */
            uint8 duty = App_MapTempToDuty(tempCentiC);
            Pwm_SetDutyPercent(TIMER3, PWM_CHANNEL_1, duty);
            App_UpdateDisplay(tempCentiC, duty, 0U);
            return APP_STATE_COOLING;       /* stay */
        }

        case APP_EVT_TEMP_ABOVE_40:
            /* Output: 100% PWM, alarm LED on, OVERHEAT on LCD */
            Pwm_SetDutyPercent(TIMER3, PWM_CHANNEL_1, 100U);
            Gpio_WritePin(ALARM_LED_PORT, ALARM_LED_PIN, 1U);
            App_UpdateDisplay(tempCentiC, 100U, 1U);
            return APP_STATE_OVERHEAT;      /* transition */

        default:
            return APP_STATE_COOLING;
    }
}

static AppSm_State App_HandleOverheat(AppSm_Event evt, uint16 tempCentiC)
{
    switch (evt)
    {
        case APP_EVT_TEMP_ABOVE_40:
            /* Output: stay locked at 100%, keep alarm */
            Pwm_SetDutyPercent(TIMER3, PWM_CHANNEL_1, 100U);
            Gpio_WritePin(ALARM_LED_PORT, ALARM_LED_PIN, 1U);
            App_UpdateDisplay(tempCentiC, 100U, 1U);
            return APP_STATE_OVERHEAT;      /* stay */

        case APP_EVT_TEMP_BELOW_25:
        case APP_EVT_TEMP_25_TO_40:
        {
            /* Output: clear alarm, resume normal fan */
            uint8 duty = App_MapTempToDuty(tempCentiC);
            Gpio_WritePin(ALARM_LED_PORT, ALARM_LED_PIN, 0U);
            Pwm_SetDutyPercent(TIMER3, PWM_CHANNEL_1, duty);
            App_UpdateDisplay(tempCentiC, duty, 0U);
            return APP_STATE_COOLING;       /* transition */
        }

        default:
            return APP_STATE_OVERHEAT;
    }
}

/* ──────────────────────────────────────────
 *  Public API
 * ────────────────────────────────────────── */

void AppSm_Init(void)
{
    /* Alarm LED pin as output */
    Gpio_Init(ALARM_LED_PORT, ALARM_LED_PIN, GPIO_OUTPUT, GPIO_PUSH_PULL);
    Gpio_WritePin(ALARM_LED_PORT, ALARM_LED_PIN, 0U);

    gCurrentState = APP_STATE_IDLE;
}

void AppSm_Process(uint16 tempCentiC)
{
    AppSm_Event evt = App_ClassifyTemp(tempCentiC);

    switch (gCurrentState)
    {
        case APP_STATE_IDLE:
            gCurrentState = App_HandleIdle(evt, tempCentiC);
            break;

        case APP_STATE_COOLING:
            gCurrentState = App_HandleCooling(evt, tempCentiC);
            break;

        case APP_STATE_OVERHEAT:
            gCurrentState = App_HandleOverheat(evt, tempCentiC);
            break;

        default:
            gCurrentState = APP_STATE_IDLE;
            break;
    }
}

AppSm_State AppSm_GetState(void)
{
    return gCurrentState;
}