#ifndef SIM_PORT_H
#define SIM_PORT_H

#include <stdbool.h>
#include <stdint.h>

void   SimPort_SetTimeDilation(double factor);
double SimPort_GetTimeDilation(void);

void   SimPort_SetLockstep(bool enabled);
bool   SimPort_IsLockstep(void);
void   SimPort_ArmTicks(uint32_t ticks);

#endif /* SIM_PORT_H */