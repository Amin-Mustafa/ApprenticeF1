#ifndef SIM_SERVO_H
#define SIM_SERVO_H

#include "sim_proto.h"
#include <stdbool.h>

void SimServo_Reset(void);
bool SimServo_GetCmd(SimProto_ActuatorCmd_t* out);

#endif /* SIM_SERVO_H */