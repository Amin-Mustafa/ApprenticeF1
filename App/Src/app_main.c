#include "app_main.h"
#include "cmsis_os2.h"

static const osThreadAttr_t s_heartbeat_attr = {
    .name       = "Heartbeat",
    .stack_size = 1024U,
    .priority   = osPriorityNormal,
};

static void HeartbeatTask(void* arg) {
    (void)arg;
    for (;;) {
        (void)osDelay(500U);
    }
}

void App_Init(void) {
    (void)osThreadNew(HeartbeatTask, NULL, &s_heartbeat_attr);
}