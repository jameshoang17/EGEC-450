#ifndef LAB_DISPLAY_H
#define LAB_DISPLAY_H
#include <stdint.h>
#include <stdbool.h>
void Display_Init(void);
void Display_StartTimer(void);
void Display_Refresh(void);
void Display_SetFahrenheit(bool enabled);
void OutString(char *pt);
void OutUDec(uint32_t n);
void OutUFix(uint32_t number);
#endif
