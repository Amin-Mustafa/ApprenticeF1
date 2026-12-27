#include "sim_plant.h"
#include "mock_gpio.h"
#include "sim_servo.h"
#include <math.h>

#define PLANT_LIMIT_SWITCH_RAD 1.04719755f /* +/-60 deg orange markers */

void Plant_Init(void) {
    MockGPIO_Reset();
    SimServo_Reset();

    (void)MockGPIO_BindOutput(GPIOC, GPIO_PIN_13, "led_0");   /* green: active */
    (void)MockGPIO_BindOutput(GPIOA, GPIO_PIN_1,  "led_1");   /* red: safety/fault */
    (void)MockGPIO_BindInput(GPIOB,  GPIO_PIN_0,  "btn_0");   /* cycle target (cli tap 0) */
}

void Plant_Reset(void) {
    /* Keep pin bindings intact across R resets */
    SimServo_Reset();
    MockGPIO_SetExternal(GPIOB, GPIO_PIN_1, false);
}

void Plant_OnStepIn(const SimProto_StepIn_t* in) {
    if (!in) return;

    if (in->has_in_mask) {
        MockGPIO_ApplyInputMask(in->in_mask);
    }

    if (in->joint_count > 0U && in->joints[0].id == 0U) {
        bool limit_hit = (fabsf(in->joints[0].pos) >= PLANT_LIMIT_SWITCH_RAD);
        MockGPIO_SetExternal(GPIOB, GPIO_PIN_1, limit_hit);
    }
}

void Plant_OnStepOut(SimProto_StepOut_t* out) {
    if (!out) return;
    out->has_out_mask = true;
    out->out_mask     = MockGPIO_ReadOutputMask();

    if (SimServo_GetCmd(&out->cmds[0])) {
        out->cmd_count = 1U;
    }
}