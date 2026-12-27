#include "gpio_ext.h"
#include "mock_gpio.h"

void GPIOExt_SetPin(GPIO_TypeDef* port, uint16_t pin_mask) {
    MockGPIO_SetOutput(port, pin_mask);
}

void GPIOExt_ClearPin(GPIO_TypeDef* port, uint16_t pin_mask) {
    MockGPIO_ClearOutput(port, pin_mask);
}

void GPIOExt_TogglePin(GPIO_TypeDef* port, uint16_t pin_mask) {
    MockGPIO_ToggleOutput(port, pin_mask);
}

uint8_t GPIOExt_ReadPin(GPIO_TypeDef* port, uint16_t pin_mask) {
    return MockGPIO_ReadPin(port, pin_mask);
}