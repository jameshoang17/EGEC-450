#ifndef LAB_ADC_H
#define LAB_ADC_H
#include <stdint.h>
#define ADC_ERROR UINT32_MAX
void ADC_Init(void);
uint32_t ADC_Sample(void);
int32_t ADC_ToMillivolts(uint32_t raw);
#endif
