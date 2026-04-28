/*
 * AppSm.h
 */

#ifndef APP_SM_H
#define APP_SM_H

#include <stdint.h>

typedef uint8_t  uint8;
typedef uint16_t uint16;

/* ── Alarm LED pin (example: PB5) ── */
#define ALARM_LED_PORT   GPIO_D
#define ALARM_LED_PIN    8U


/* ── States ── */
typedef enum
{
    APP_STATE_IDLE     = 0U,
    APP_STATE_COOLING  = 1U,
    APP_STATE_OVERHEAT = 2U
} AppSm_State;

/* ── Events (inputs to the Mealy machine) ── */
typedef enum
{
    APP_EVT_TEMP_BELOW_25  = 0U,   /* T < 25 °C  */
    APP_EVT_TEMP_25_TO_40  = 1U,   /* 25 ≤ T < 40 °C */
    APP_EVT_TEMP_ABOVE_40  = 2U    /* T ≥ 40 °C  */
} AppSm_Event;

/* ── Public API ── */
void         AppSm_Init   (void);
void         AppSm_Process(uint16 tempC );   /* call on every new ADC sample */
AppSm_State  AppSm_GetState(void);

#endif /* APP_SM_H */