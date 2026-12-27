#include "sim_servo.h"
#include "servo.h"
#include "FreeRTOS.h"
#include "task.h"
#include <math.h>

#define SIM_SERVO_DEG_TO_RAD (3.14159265358979323846f / 180.0f)
#define SIM_SERVO_EFF_LIM_NM 10.0f 

static SimProto_ActuatorCmd_t s_cmd = {
    .id      = 0U,
    .mode    = SIM_PROTO_MODE_IDLE,
    .target  = 0.0f,
    .eff_lim = SIM_SERVO_EFF_LIM_NM,
};
static bool s_active = false;

static float clamp_deg(float deg) {
    if (deg < SERVO_MIN_ANGLE_DEG) return SERVO_MIN_ANGLE_DEG;
    if (deg > SERVO_MAX_ANGLE_DEG) return SERVO_MAX_ANGLE_DEG;
    return deg;
}

void SimServo_Reset(void) {
    taskENTER_CRITICAL();
    s_cmd.id      = 0U;
    s_cmd.mode    = SIM_PROTO_MODE_IDLE;
    s_cmd.target  = 0.0f;
    s_cmd.eff_lim = SIM_SERVO_EFF_LIM_NM;
    s_active      = false;
    taskEXIT_CRITICAL();
}

bool SimServo_GetCmd(SimProto_ActuatorCmd_t* out) {
    if (!out) return false;
    taskENTER_CRITICAL();
    bool active = s_active;
    if (active) {
        *out = s_cmd;
    }
    taskEXIT_CRITICAL();
    return active;
}

void Servo_Init(Servo_t* servo, TIM_HandleTypeDef* htim, uint32_t channel) {
    if (!servo) return;
    servo->htim      = htim;
    servo->channel   = channel;
    servo->angle_deg = 0.0f;

    taskENTER_CRITICAL();
    s_cmd.id      = 0U;
    s_cmd.mode    = SIM_PROTO_MODE_POS;
    s_cmd.target  = 0.0f;
    s_cmd.eff_lim = SIM_SERVO_EFF_LIM_NM;
    s_active      = true;
    taskEXIT_CRITICAL();
}

void Servo_SetAngle(Servo_t* servo, float angle_deg) {
    if (!servo || !isfinite(angle_deg)) return;
    float clamped    = clamp_deg(angle_deg);
    servo->angle_deg = clamped;

    taskENTER_CRITICAL();
    s_cmd.id      = 0U;
    s_cmd.mode    = SIM_PROTO_MODE_POS;
    s_cmd.target  = clamped * SIM_SERVO_DEG_TO_RAD;
    s_cmd.eff_lim = SIM_SERVO_EFF_LIM_NM;
    s_active      = true;
    taskEXIT_CRITICAL();
}