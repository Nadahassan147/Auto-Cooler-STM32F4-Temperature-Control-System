/*
 * AppSm.c
 */

#include "AppSm.h"
#include "Pwm.h"
#include "Timer.h"
#include "Lcd1602.h"
#include "Gpio.h"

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

static void App_UpdateDisplay(uint16 tempTenthC, uint8 duty, uint8 overheat)
{
    char line1[17];
    char line2[17];
    uint8 whole = (uint8)(tempTenthC / 10U);
    uint8 frac  = (uint8)(tempTenthC % 10U);

    /* "Temp: XX.X C" (suppress leading zero for <10C) */
    line1[0]  = 'T'; line1[1]  = 'e'; line1[2]  = 'm';
    line1[3]  = 'p'; line1[4]  = ':'; line1[5]  = ' ';
    line1[6]  = (whole >= 10U) ? (char)('0' + (whole / 10U)) : ' ';
    line1[7]  = (char)('0' + (whole % 10U));
    line1[8]  = '.';
    line1[9]  = (char)('0' + frac);
    line1[10] = (char)0xDF;   /* degree symbol */
    line1[11] = 'C';
    line1[12] = '\0';

    if (overheat)
    {
        line2[0]='!'; line2[1]='!'; line2[2]=' ';
        line2[3]='O'; line2[4]='V'; line2[5]='E';
        line2[6]='R'; line2[7]='H'; line2[8]='E';
        line2[9]='A'; line2[10]='T'; line2[11]=' ';
        line2[12]='!'; line2[13]='!'; line2[14]='\0';
    }
    else
    {
        /* "Fan: XXX%" (avoid leading zeroes) */
        line2[0]='F'; line2[1]='a'; line2[2]='n';
        line2[3]=':'; line2[4]=' ';
        line2[5] = (duty >= 100U) ? (char)('0' + (duty / 100U)) : ' ';
        line2[6] = (duty >= 10U) ? (char)('0' + ((duty % 100U) / 10U)) : ' ';
        line2[7] = (char)('0' + (duty % 10U));
        line2[8] = '%';
        line2[9] = '\0';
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
            Pwm_Stop(TIMER3, PWM_CHANNEL_1);
            App_UpdateDisplay(tempTenthC , 0U, 0U);
            return APP_STATE_IDLE;          /* stay */

        case APP_EVT_TEMP_25_TO_40:
        {
            uint8 duty = App_MapTempToDuty(tempTenthC);
            Pwm_SetDutyPercent(TIMER3, PWM_CHANNEL_1, duty);
            Pwm_Start(TIMER3, PWM_CHANNEL_1);
            App_UpdateDisplay(tempTenthC, duty, 0U);
            return APP_STATE_COOLING;
        }
        

        case APP_EVT_TEMP_ABOVE_40:
            /* Output: full fan, overheat warning */
            Pwm_SetDutyPercent(TIMER3, PWM_CHANNEL_1, 100U);
            Pwm_Start(TIMER3, PWM_CHANNEL_1);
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
            Pwm_Stop(TIMER3, PWM_CHANNEL_1);
            App_UpdateDisplay(tempTenthC , 0U, 0U);
            return APP_STATE_IDLE;          /* transition */

        case APP_EVT_TEMP_25_TO_40:
        {
            /* Output: recalculate duty, update LCD */
            uint8 duty = App_MapTempToDuty(tempTenthC );
            Pwm_SetDutyPercent(TIMER3, PWM_CHANNEL_1, duty);
            if (duty > 0U) Pwm_Start(TIMER3, PWM_CHANNEL_1);
            App_UpdateDisplay(tempTenthC , duty, 0U);
            return APP_STATE_COOLING;       /* stay */
        }

        case APP_EVT_TEMP_ABOVE_40:
            /* Output: 100% PWM, alarm LED on, OVERHEAT on LCD */
            Pwm_SetDutyPercent(TIMER3, PWM_CHANNEL_1, 100U);
            Pwm_Start(TIMER3, PWM_CHANNEL_1);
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
            Pwm_Start(TIMER3, PWM_CHANNEL_1);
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
            if (duty > 0U) Pwm_Start(TIMER3, PWM_CHANNEL_1);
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
    /* Immediate safety: if temperature is below 25.0°C, force fan OFF
     * and return to IDLE state. This prevents the fan from sticking on
     * after a transient overheat or sensor noise. */
    if (tempC < 250U)
    {
        Pwm_SetDutyPercent(TIMER3, PWM_CHANNEL_1, 0U);  // clears CCxE
        Pwm_Stop(TIMER3, PWM_CHANNEL_1);                 // also zeros CCR
        Gpio_WritePin(ALARM_LED_PORT, ALARM_LED_PIN, 0U);
        App_UpdateDisplay(tempC, 0U, 0U);
        gCurrentState = APP_STATE_IDLE;
        return;
    }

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
