#include "mock_gpio.h"
#include "FreeRTOS.h"
#include "task.h"
#include <string.h>

#define MOCK_GPIO_PORT_COUNT 4U

typedef struct {
    GPIO_TypeDef* port;
    uint16_t      pin_mask;
    const char*   name;
    bool          used;
} MockGPIO_Bind_t;

static uint16_t        s_ext_in[MOCK_GPIO_PORT_COUNT];
static uint16_t        s_out[MOCK_GPIO_PORT_COUNT];
static MockGPIO_Bind_t s_in_binds[MOCK_GPIO_MAX_BINDS];
static uint8_t         s_in_count = 0U;
static MockGPIO_Bind_t s_out_binds[MOCK_GPIO_MAX_BINDS];
static uint8_t         s_out_count = 0U;

static int port_idx(const GPIO_TypeDef* port) {
    for (uint8_t i = 0U; i < MOCK_GPIO_PORT_COUNT; ++i) {
        if (port == &mock_gpio_ports[i]) {
            return (int)i;
        }
    }
    return -1;
}

static bool is_single_pin(uint16_t pin_mask) {
    return (pin_mask != 0U) && ((pin_mask & (uint16_t)(pin_mask - 1U)) == 0U);
}

static int8_t bind_pin(MockGPIO_Bind_t* table, uint8_t* count,
                       GPIO_TypeDef* port, uint16_t pin_mask, const char* name) {
    if (port_idx(port) < 0 || !is_single_pin(pin_mask)) {
        return -1;
    }
    taskENTER_CRITICAL();
    if (*count >= MOCK_GPIO_MAX_BINDS) {
        taskEXIT_CRITICAL();
        return -1;
    }
    uint8_t slot = (*count)++;
    table[slot] = (MockGPIO_Bind_t){
        .port     = port,
        .pin_mask = pin_mask,
        .name     = name,
        .used     = true,
    };
    taskEXIT_CRITICAL();
    return (int8_t)slot;
}

void MockGPIO_Reset(void) {
    taskENTER_CRITICAL();
    memset(s_ext_in, 0, sizeof(s_ext_in));
    memset(s_out, 0, sizeof(s_out));
    memset(s_in_binds, 0, sizeof(s_in_binds));
    memset(s_out_binds, 0, sizeof(s_out_binds));
    s_in_count  = 0U;
    s_out_count = 0U;
    taskEXIT_CRITICAL();
}

void MockGPIO_SetOutput(GPIO_TypeDef* port, uint16_t pin_mask) {
    int p = port_idx(port);
    if (p < 0) return;
    taskENTER_CRITICAL();
    s_out[p] |= pin_mask;
    taskEXIT_CRITICAL();
}

void MockGPIO_ClearOutput(GPIO_TypeDef* port, uint16_t pin_mask) {
    int p = port_idx(port);
    if (p < 0) return;
    taskENTER_CRITICAL();
    s_out[p] &= (uint16_t)~pin_mask;
    taskEXIT_CRITICAL();
}

void MockGPIO_ToggleOutput(GPIO_TypeDef* port, uint16_t pin_mask) {
    int p = port_idx(port);
    if (p < 0) return;
    taskENTER_CRITICAL();
    s_out[p] ^= pin_mask;
    taskEXIT_CRITICAL();
}

uint8_t MockGPIO_ReadPin(const GPIO_TypeDef* port, uint16_t pin_mask) {
    int p = port_idx(port);
    if (p < 0 || pin_mask == 0U) return 0U;
    taskENTER_CRITICAL();
    uint8_t val = (((s_ext_in[p] | s_out[p]) & pin_mask) != 0U) ? 1U : 0U;
    taskEXIT_CRITICAL();
    return val;
}

void MockGPIO_SetExternal(GPIO_TypeDef* port, uint16_t pin_mask, bool high) {
    int p = port_idx(port);
    if (p < 0 || pin_mask == 0U) return;
    taskENTER_CRITICAL();
    if (high) s_ext_in[p] |= pin_mask;
    else      s_ext_in[p] &= (uint16_t)~pin_mask;
    taskEXIT_CRITICAL();
}

int8_t MockGPIO_BindInput(GPIO_TypeDef* port, uint16_t pin_mask, const char* name) {
    return bind_pin(s_in_binds, &s_in_count, port, pin_mask, name);
}

int8_t MockGPIO_BindOutput(GPIO_TypeDef* port, uint16_t pin_mask, const char* name) {
    return bind_pin(s_out_binds, &s_out_count, port, pin_mask, name);
}

void MockGPIO_ApplyInputMask(uint32_t mask) {
    taskENTER_CRITICAL();
    for (uint8_t i = 0U; i < s_in_count; ++i) {
        if (!s_in_binds[i].used) continue;
        int p = port_idx(s_in_binds[i].port);
        if (p < 0) continue;
        if ((mask & (1U << i)) != 0U) s_ext_in[p] |= s_in_binds[i].pin_mask;
        else                          s_ext_in[p] &= (uint16_t)~s_in_binds[i].pin_mask;
    }
    taskEXIT_CRITICAL();
}

uint32_t MockGPIO_ReadOutputMask(void) {
    uint32_t mask = 0U;
    taskENTER_CRITICAL();
    for (uint8_t i = 0U; i < s_out_count; ++i) {
        if (!s_out_binds[i].used) continue;
        int p = port_idx(s_out_binds[i].port);
        if (p >= 0 && (s_out[p] & s_out_binds[i].pin_mask) != 0U) {
            mask |= (1U << i);
        }
    }
    taskEXIT_CRITICAL();
    return mask;
}