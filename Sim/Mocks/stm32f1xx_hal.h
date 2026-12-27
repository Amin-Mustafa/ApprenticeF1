#ifndef STM32F1XX_HAL_H
#define STM32F1XX_HAL_H

#include "cmsis_compiler.h"
#include <stdint.h>

typedef enum {
    NonMaskableInt_IRQn   = -14,
    MemoryManagement_IRQn = -12,
    BusFault_IRQn         = -11,
    UsageFault_IRQn       = -10,
    SVCall_IRQ_NBR        = -5,
    PendSV_IRQn           = -2,
    SysTick_IRQn          = -1
} IRQn_Type;

static inline void NVIC_SetPriority(IRQn_Type IRQn, uint32_t priority) {
    (void)IRQn;
    (void)priority;
}

typedef enum {
    HAL_OK      = 0x00U,
    HAL_ERROR   = 0x01U,
    HAL_BUSY    = 0x02U,
    HAL_TIMEOUT = 0x03U
} HAL_StatusTypeDef;

typedef enum {
    GPIO_PIN_RESET = 0U,
    GPIO_PIN_SET   = 1U
} GPIO_PinState;

typedef struct { uint8_t _opaque; } GPIO_TypeDef;
typedef struct { uint8_t _opaque; } TIM_TypeDef;
typedef struct { uint8_t _opaque; } UART_TypeDef;

typedef struct {
    TIM_TypeDef* Instance;
} TIM_HandleTypeDef;

typedef struct {
    UART_TypeDef* Instance;
} UART_HandleTypeDef;

extern GPIO_TypeDef mock_gpio_ports[4];
extern TIM_TypeDef  mock_tim_ports[4];
extern UART_TypeDef mock_uart_ports[3];

#define GPIOA  (&mock_gpio_ports[0])
#define GPIOB  (&mock_gpio_ports[1])
#define GPIOC  (&mock_gpio_ports[2])
#define GPIOD  (&mock_gpio_ports[3])

#define TIM1   (&mock_tim_ports[0])
#define TIM2   (&mock_tim_ports[1])
#define TIM3   (&mock_tim_ports[2])
#define TIM4   (&mock_tim_ports[3])

#define USART1 (&mock_uart_ports[0])
#define USART2 (&mock_uart_ports[1])
#define USART3 (&mock_uart_ports[2])

#define GPIO_PIN_0    ((uint16_t)0x0001U)
#define GPIO_PIN_1    ((uint16_t)0x0002U)
#define GPIO_PIN_2    ((uint16_t)0x0004U)
#define GPIO_PIN_3    ((uint16_t)0x0008U)
#define GPIO_PIN_4    ((uint16_t)0x0010U)
#define GPIO_PIN_5    ((uint16_t)0x0020U)
#define GPIO_PIN_6    ((uint16_t)0x0040U)
#define GPIO_PIN_7    ((uint16_t)0x0080U)
#define GPIO_PIN_8    ((uint16_t)0x0100U)
#define GPIO_PIN_9    ((uint16_t)0x0200U)
#define GPIO_PIN_10   ((uint16_t)0x0400U)
#define GPIO_PIN_11   ((uint16_t)0x0800U)
#define GPIO_PIN_12   ((uint16_t)0x1000U)
#define GPIO_PIN_13   ((uint16_t)0x2000U)
#define GPIO_PIN_14   ((uint16_t)0x4000U)
#define GPIO_PIN_15   ((uint16_t)0x8000U)
#define GPIO_PIN_All  ((uint16_t)0xFFFFU)

#define TIM_CHANNEL_1  0x00000000U
#define TIM_CHANNEL_2  0x00000004U
#define TIM_CHANNEL_3  0x00000008U
#define TIM_CHANNEL_4  0x0000000CU

uint32_t HAL_GetTick(void);

static inline uint32_t __get_IPSR(void) {
    return 0U; // Always indicate thread mode in simulation
}

static inline uint32_t __get_PRIMASK(void) {
    return 0U;
}

static inline void __disable_irq(void) {
    // do nothing
}

static inline void __enable_irq(void) {
    // do nothing
}


#endif /* STM32F1XX_HAL_H */