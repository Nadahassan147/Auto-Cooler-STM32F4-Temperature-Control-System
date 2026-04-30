#include "Lcd1602.h"

#include "../Gpio/Gpio.h"
#include "../Rcc/Rcc.h"
#include "../Timer/Timer.h"

static char LcdShadow[2][16];
static volatile uint8 LcdDelayDone = 0U;

static void Lcd_OnDelayDone(void)
{
    LcdDelayDone = 1U;
}

static void Lcd_DelayUs(uint32 us)
{
    LcdDelayDone = 0U;
    Timer_DelayUsAsync(TIMER5, us, Lcd_OnDelayDone);
    while (LcdDelayDone == 0U)
    {
        /* busy wait on timer ISR */
    }
}

static void Lcd_DelayMs(uint32 ms)
{
    while (ms-- != 0U)
    {
        Lcd_DelayUs(1000U);
    }
}

static void Lcd_SetDataNibble(uint8 nibble)
{
    Gpio_WritePin(LCD_PORT, LCD_D4_PIN, (nibble >> 0) & 0x1U);
    Gpio_WritePin(LCD_PORT, LCD_D5_PIN, (nibble >> 1) & 0x1U);
    Gpio_WritePin(LCD_PORT, LCD_D6_PIN, (nibble >> 2) & 0x1U);
    Gpio_WritePin(LCD_PORT, LCD_D7_PIN, (nibble >> 3) & 0x1U);
}

static void Lcd_PulseEnable(void)
{
    Gpio_WritePin(LCD_PORT, LCD_EN_PIN, HIGH);
    Lcd_DelayUs(2U);
    Gpio_WritePin(LCD_PORT, LCD_EN_PIN, LOW);
    Lcd_DelayUs(50U);
}

static void Lcd_WriteNibble(uint8 nibble)
{
    Lcd_SetDataNibble((uint8)(nibble & 0x0FU));
    Lcd_PulseEnable();
}

static void Lcd_WriteByte(uint8 isData, uint8 value)
{
    Gpio_WritePin(LCD_PORT, LCD_RS_PIN, isData ? HIGH : LOW);
    Lcd_WriteNibble((uint8)(value >> 4));
    Lcd_WriteNibble((uint8)(value & 0x0FU));
}

static void Lcd_Command(uint8 cmd)
{
    Lcd_WriteByte(0U, cmd);

    if ((cmd == 0x01U) || (cmd == 0x02U))
    {
        Lcd_DelayMs(2U);
    }
}

static void Lcd_SetCursor(uint8 row, uint8 col)
{
    uint8 address = (row == 0U) ? col : (uint8)(0x40U + col);
    Lcd_Command((uint8)(0x80U | address));
}

void Lcd1602_Init(void)
{
    uint8 i;

    Rcc_EnableClock(RCC_BUS_APB1, RCC_APB1_TIM5EN_BIT);

    for (i = 0U; i < 16U; i++)
    {
        LcdShadow[0][i] = ' ';
        LcdShadow[1][i] = ' ';
    }

    Lcd_DelayMs(40U);

    Gpio_WritePin(LCD_PORT, LCD_RS_PIN, LOW);
    Lcd_WriteNibble(0x03U);
    Lcd_DelayMs(5U);
    Lcd_WriteNibble(0x03U);
    Lcd_DelayUs(150U);
    Lcd_WriteNibble(0x03U);
    Lcd_DelayUs(150U);
    Lcd_WriteNibble(0x02U);

    Lcd_Command(0x28U);
    Lcd_Command(0x0CU);
    Lcd_Command(0x06U);
    Lcd_Command(0x01U);
}

void Lcd1602_WriteLine(uint8 Row, const char *Text)
{
    uint8 i;
    char padded[16];

    if (Row > 1U)
    {
        return;
    }

    for (i = 0U; i < 16U; i++)
    {
        char c = Text[i];
        if (c == '\0')
        {
            break;
        }
        padded[i] = c;
    }

    while (i < 16U)
    {
        padded[i] = ' ';
        i++;
    }

    for (i = 0U; i < 16U; i++)
    {
        if (padded[i] != LcdShadow[Row][i])
        {
            Lcd_SetCursor(Row, i);
            Lcd_WriteByte(1U, (uint8)padded[i]);
            LcdShadow[Row][i] = padded[i];
        }
    }
}