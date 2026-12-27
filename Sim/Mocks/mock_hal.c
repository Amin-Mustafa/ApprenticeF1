#include "stm32f1xx_hal.h"
#include "cmsis_os2.h"

GPIO_TypeDef mock_gpio_ports[4];
TIM_TypeDef  mock_tim_ports[4];
UART_TypeDef mock_uart_ports[3];

uint32_t HAL_GetTick(void) {
    return osKernelGetTickCount();
}