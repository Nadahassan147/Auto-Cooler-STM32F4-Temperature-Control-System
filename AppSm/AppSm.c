/*
 * AppSm.c
 */

#include "AppSm.h"
#include "Pwm.h"
#include "Timer.h"
#include "Lcd1602.h"
#include "Gpio.h"

#include <stdio.h>


/* ── Static state ── */
static AppSm_State gCurrentState = APP_STATE_IDLE;

/* ──────────────────────────────────────────
 *  Internal helpers
 * ────────────────────────────────────────── */

static uint8 App_MapTempToDuty(uint16 tempTenthC )        // increase fan duty (speed) in steps with temperature
{
    if (tempTenthC < 250U)  { return 0U;   }
    if (tempTenthC < 300U)  { return 33U;  }
    if (tempTenthC < 350U)  { return 66U;  }
    return 100U;
}

static void App_UpdateDisplay(uint16 tempTenthC , uint8 duty, uint8 overheat)
{
    char line1[17];
    char line2[17];
    uint16 whole = (uint16)(tempTenthC / 10U);
    uint16 frac = (uint16)(tempTenthC % 10U);

    (void)snprintf(line1, sizeof(line1), "Temp: %2u.%u%cC",
                (unsigned int)whole,
                (unsigned int)frac,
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

static AppSm_Event App_ClassifyTemp(uint16 tempTenthC )
{
    if (tempTenthC >= 400U) { return APP_EVT_TEMP_ABOVE_40; }
    if (tempTenthC >= 250U) { return APP_EVT_TEMP_25_TO_40; }
    return APP_EVT_TEMP_BELOW_25;
}

/* ──────────────────────────────────────────
 *  State handlers  (Mealy: output depends on
 *  current state + current event)
 * ────────────────────────────────────────── */

static AppSm_State App_HandleIdle(AppSm_Event evt, uint16 tempTenthC )
{
    switch (evt)
    {
        case APP_EVT_TEMP_BELOW_25:
            /* Output: fan OFF, show temp */
            Pwm_SetDutyPercent(TIMER3, PWM_CHANNEL_1, 0U);
            App_UpdateDisplay(tempTenthC , 0U, 0U);
            return APP_STATE_IDLE;          /* stay */

        case APP_EVT_TEMP_25_TO_40:
        {
            /* Output: start fan, show temp+duty */
            uint8 duty = App_MapTempToDuty(tempTenthC );
            Pwm_SetDutyPercent(TIMER3, PWM_CHANNEL_1, duty);
            App_UpdateDisplay(tempTenthC , duty, 0U);
            return APP_STATE_COOLING;       /* transition */
        }

        case APP_EVT_TEMP_ABOVE_40:
            /* Output: full fan, overheat warning */
            Pwm_SetDutyPercent(TIMER3, PWM_CHANNEL_1, 100U);
            Gpio_WritePin(ALARM_LED_PORT, ALARM_LED_PIN, 1U);
            App_UpdateDisplay(tempTenthC , 100U, 1U);
            return APP_STATE_OVERHEAT;

        default:
            return APP_STATE_IDLE;
    }
}

static AppSm_State App_HandleCooling(AppSm_Event evt, uint16 tempTenthC )
{
    switch (evt)
    {
        case APP_EVT_TEMP_BELOW_25:
            /* Output: fan OFF, back to idle */
            Pwm_SetDutyPercent(TIMER3, PWM_CHANNEL_1, 0U);
            App_UpdateDisplay(tempTenthC , 0U, 0U);
            return APP_STATE_IDLE;          /* transition */

        case APP_EVT_TEMP_25_TO_40:
        {
            /* Output: recalculate duty, update LCD */
            uint8 duty = App_MapTempToDuty(tempTenthC );
            Pwm_SetDutyPercent(TIMER3, PWM_CHANNEL_1, duty);
            App_UpdateDisplay(tempTenthC , duty, 0U);
            return APP_STATE_COOLING;       /* stay */
        }

        case APP_EVT_TEMP_ABOVE_40:
            /* Output: 100% PWM, alarm LED on, OVERHEAT on LCD */
            Pwm_SetDutyPercent(TIMER3, PWM_CHANNEL_1, 100U);
            Gpio_WritePin(ALARM_LED_PORT, ALARM_LED_PIN, 1U);
            App_UpdateDisplay(tempTenthC , 100U, 1U);
            return APP_STATE_OVERHEAT;      /* transition */

        default:
            return APP_STATE_COOLING;
    }
}

static AppSm_State App_HandleOverheat(AppSm_Event evt, uint16 tempTenthC )
{
    switch (evt)
    {
        case APP_EVT_TEMP_ABOVE_40:
            /* Output: stay locked at 100%, keep alarm */
            Pwm_SetDutyPercent(TIMER3, PWM_CHANNEL_1, 100U);
            Gpio_WritePin(ALARM_LED_PORT, ALARM_LED_PIN, 1U);
            App_UpdateDisplay(tempTenthC , 100U, 1U);
            return APP_STATE_OVERHEAT;      /* stay */

        case APP_EVT_TEMP_BELOW_25:
        case APP_EVT_TEMP_25_TO_40:
        {
            /* Output: clear alarm, resume normal fan */
            uint8 duty = App_MapTempToDuty(tempTenthC );
            Gpio_WritePin(ALARM_LED_PORT, ALARM_LED_PIN, 0U);
            Pwm_SetDutyPercent(TIMER3, PWM_CHANNEL_1, duty);
            App_UpdateDisplay(tempTenthC , duty, 0U);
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

void AppSm_Process(uint16 tempC )
{
    AppSm_Event evt = App_ClassifyTemp(tempC );

    switch (gCurrentState)
    {
        case APP_STATE_IDLE:
            gCurrentState = App_HandleIdle(evt, tempC );
            break;

        case APP_STATE_COOLING:
            gCurrentState = App_HandleCooling(evt, tempC );
            break;

        case APP_STATE_OVERHEAT:
            gCurrentState = App_HandleOverheat(evt, tempC );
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