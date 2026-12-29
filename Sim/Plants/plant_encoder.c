#include "sim_plant.h"
#include "mock_gpio.h"
#include "mock_qei.h"
#include "sim_servo.h"

#include <math.h>
#include <stdbool.h>
#include <stdint.h>

#define PLANT_ENC_CPR        4096.0f
#define PLANT_TWO_PI         6.28318530717958647692f
#define PLANT_MOVING_VEL_RPM 1.0f

static bool    s_freeze_fault  = false;
static uint8_t s_dither_phase  = 0U;

void Plant_Init(void) {
    MockGPIO_Reset();
    MockQEI_Reset();
    SimServo_Reset();

    (void)MockGPIO_BindOutput(GPIOC, GPIO_PIN_13, "led_0");   /* green: active */
    (void)MockGPIO_BindOutput(GPIOA, GPIO_PIN_1,  "led_1");   /* red: encoder watchdog */
    (void)MockGPIO_BindInput(GPIOB,  GPIO_PIN_0,  "btn_0");   /* mode / cycle / clear */
}

void Plant_Reset(void) {
    SimServo_Reset();
    MockQEI_Reset();
    s_freeze_fault = false;
    s_dither_phase = 0U;
}

void Plant_OnStepIn(const SimProto_StepIn_t* in) {
    if (!in) return;

    if (in->has_in_mask) {
        /* Only expose bit 0 (btn_0) to GPIO; bit 1 (btn_1) freezes the encoder */
        MockGPIO_ApplyInputMask(in->in_mask & 0x01U);
        s_freeze_fault = ((in->in_mask & 0x02U) != 0U);
    }

    if (!s_freeze_fault && in->joint_count > 0U && in->joints[0].id == 0U) {
        static const int32_t k_dither[4] = { 0, 1, 0, -1 };
        int32_t jitter = 0;

        if (fabsf(in->joints[0].vel) > PLANT_MOVING_VEL_RPM) {
            jitter = k_dither[s_dither_phase++ & 0x03U];
        }

        float   ticks_f = (in->joints[0].pos / PLANT_TWO_PI) * PLANT_ENC_CPR;
        int32_t ticks_i = (int32_t)lroundf(ticks_f) + jitter;
        MockQEI_SetCount(TIM3, (uint16_t)ticks_i);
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