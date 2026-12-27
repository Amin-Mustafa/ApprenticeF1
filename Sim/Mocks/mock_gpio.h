#ifndef MOCK_GPIO_H
#define MOCK_GPIO_H

#include "stm32f1xx_hal.h"
#include <stdbool.h>
#include <stdint.h>

#define MOCK_GPIO_MAX_BINDS 16U

void MockGPIO_Reset(void);

// Driver-stub side (supports multi-pin masks)
void    MockGPIO_SetOutput(GPIO_TypeDef* port, uint16_t pin_mask);
void    MockGPIO_ClearOutput(GPIO_TypeDef* port, uint16_t pin_mask);
void    MockGPIO_ToggleOutput(GPIO_TypeDef* port, uint16_t pin_mask);
uint8_t MockGPIO_ReadPin(const GPIO_TypeDef* port, uint16_t pin_mask);

// External stimulus side (sim bridge / unit tests)
void MockGPIO_SetExternal(GPIO_TypeDef* port, uint16_t pin_mask, bool high);

// Slot binding registry single-bit pin_mask) 
int8_t   MockGPIO_BindInput(GPIO_TypeDef* port, uint16_t pin_mask, const char* name);
int8_t   MockGPIO_BindOutput(GPIO_TypeDef* port, uint16_t pin_mask, const char* name);
void     MockGPIO_ApplyInputMask(uint32_t mask);
uint32_t MockGPIO_ReadOutputMask(void);

#endif /* MOCK_GPIO_H */