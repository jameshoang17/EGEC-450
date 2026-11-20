#ifndef PIANO_H
#define PIANO_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

void Piano_Init(void);
uint8_t Piano_In(void);

#ifdef __cplusplus
}
#endif
#endif
