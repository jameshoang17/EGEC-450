#ifndef LAB_MAIN_H
#define LAB_MAIN_H
#include <stdbool.h>
#include <stdint.h>
void LabSetup(void);
bool LabReadTemperature(bool celsius, int32_t *temperature10);
#endif
