#ifndef LCD1602_H
#define LCD1602_H

#include "Std_Types.h"

#define LCD_PORT GPIO_D

#define LCD_RS_PIN  0U
#define LCD_EN_PIN  1U
#define LCD_D4_PIN  4U
#define LCD_D5_PIN  5U
#define LCD_D6_PIN  6U
#define LCD_D7_PIN  7U

void Lcd1602_Init(void);
void Lcd1602_WriteLine(uint8 Row, const char *Text);

#endif /* LCD1602_H */
