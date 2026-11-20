#ifndef DAC_H
#define DAC_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

void DAC_Init(void);
void DAC_Out(uint8_t value);

#ifdef __cplusplus
}
#endif
#endif
