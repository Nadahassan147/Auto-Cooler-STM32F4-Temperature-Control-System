#ifndef LCD1602_H
#define LCD1602_H

#include "Std_Types.h"

void Lcd1602_Init(void);
void Lcd1602_WriteLine(uint8 Row, const char *Text);

#endif /* LCD1602_H */
