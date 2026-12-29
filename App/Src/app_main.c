#include "app_main.h"
#include "gpio_ext.h"
#include "profiler.h"
#include "qei.h"
#include "servo.h"
#include "telemetry.h"
#include "uart_tx.h"
#include "stm32f1xx_hal.h"
#include "cmsis_os2.h"

#include <stdbool.h>
#include <stdint.h>

#define LED_ACTIVE_PORT  GPIOC
#define LED_ACTIVE_PIN   GPIO_PIN_13   /* led_0 (green) */
#define LED_FAULT_PORT   GPIOA
#define LED_FAULT_PIN    GPIO_PIN_1    /* led_1 (red)   */

#define BTN_CYCLE_PORT   GPIOB
#define BTN_CYCLE_PIN    GPIO_PIN_0    /* btn 0: cycle waypoint */

#define CONTROL_PERIOD_MS 10U          /* 100 Hz */
#define BLINK_HALF_MS     250U         /*   2 Hz */
#define DEBOUNCE_MS       20U

#define ARM_MAX_RATE_DPS  60.0f
#define ENC_CPR           4096.0f

static const float k_waypoints_deg[] = { 0.0f, 45.0f, -45.0f };
#define NUM_WAYPOINTS (sizeof(k_waypoints_deg) / sizeof(k_waypoints_deg[0]))

static TIM_HandleTypeDef  s_htim2  = { .Instance = TIM2 };   /* servo */
static TIM_HandleTypeDef  s_htim3  = { .Instance = TIM3 };   /* QEI   */
static UART_HandleTypeDef s_huart1 = { .Instance = USART1 }; /* telemetry */
static Servo_t            s_arm;

typedef struct {
    bool     stable;
    bool     last_raw;
    uint32_t last_change_ms;
} Debounce_t;

static void Debounce_Init(Debounce_t* db, bool initial, uint32_t now_ms) {
    db->stable         = initial;
    db->last_raw       = initial;
    db->last_change_ms = now_ms;
}

static bool Debounce_Update(Debounce_t* db, bool raw, uint32_t now_ms) {
    bool prev_stable = db->stable;
    if (raw != db->last_raw) {
        db->last_raw       = raw;
        db->last_change_ms = now_ms;
    } else if ((now_ms - db->last_change_ms) >= DEBOUNCE_MS) {
        db->stable = raw;
    }
    return (!prev_stable && db->stable);
}

static void ControlTask(void* arg) {
    (void)arg;

    Profiler_t prof;
    Profiler_Init(&prof, 0.0f, ARM_MAX_RATE_DPS);

    uint32_t   next_tick  = osKernelGetTickCount();
    uint32_t   last_tick  = next_tick;
    uint32_t   last_blink = next_tick;
    uint8_t    step       = 0U;
    float      prev_angle = 0.0f;
    Debounce_t cycle_btn;

    Debounce_Init(&cycle_btn, false, next_tick);

    for (;;) {
        uint32_t now = osKernelGetTickCount();
        float    dt  = (float)(now - last_tick) / 1000.0f;
        last_tick    = now;

        if ((now - last_blink) >= BLINK_HALF_MS) {
            last_blink = now;
            GPIOExt_TogglePin(LED_ACTIVE_PORT, LED_ACTIVE_PIN);
        }

        bool raw_cycle = (GPIOExt_ReadPin(BTN_CYCLE_PORT, BTN_CYCLE_PIN) != 0U);
        if (Debounce_Update(&cycle_btn, raw_cycle, now)) {
            step = (uint8_t)((step + 1U) % NUM_WAYPOINTS);
            Profiler_SetTarget(&prof, k_waypoints_deg[step]);
        }

        float cmd_deg = Profiler_Update(&prof, dt);
        Servo_SetAngle(&s_arm, cmd_deg);

        /* Rough bench prototype:
         * 1. Naive uint16_t scaling breaks across 0 <-> 65535 (e.g. at -45 deg).
         * 2. Raw finite-difference velocity amplifies +/-1 tick quantization noise.
         * 3. No EMA filter and no frozen-encoder watchdog yet. */
        uint16_t raw_cnt   = QEI_GetCount(&s_htim3);
        float    angle_deg = ((float)raw_cnt / ENC_CPR) * 360.0f;
        float    raw_vel   = (dt > 0.0f) ? ((angle_deg - prev_angle) / dt) : 0.0f;
        float    ema_vel   = raw_vel;
        prev_angle         = angle_deg;

        /* Stream [angle, raw_vel, ema_vel] to PlotJuggler (via telemetry_bridge.py) */
        const float channels[3] = { angle_deg, raw_vel, ema_vel };
        uint8_t     frame[TELEMETRY_FRAME_SIZE(3)];
        size_t      frame_len = Telemetry_PackFrame(frame, sizeof(frame), now, channels, 3U);
        if (frame_len > 0U) {
            UART_SendBytes(&s_huart1, frame, (uint16_t)frame_len);
        }

        next_tick += CONTROL_PERIOD_MS;
        (void)osDelayUntil(next_tick);
    }
}

static const osThreadAttr_t s_ctrl_attr = {
    .name       = "ControlTask",
    .stack_size = 1024U,
    .priority   = osPriorityNormal,
};

void App_Init(void) {
    Servo_Init(&s_arm, &s_htim2, TIM_CHANNEL_1);
    QEI_Init(&s_htim3);
    GPIOExt_ClearPin(LED_ACTIVE_PORT, LED_ACTIVE_PIN);
    GPIOExt_ClearPin(LED_FAULT_PORT, LED_FAULT_PIN);

    (void)osThreadNew(ControlTask, NULL, &s_ctrl_attr);
}