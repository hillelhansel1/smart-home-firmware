#include "gpio.h"
#include "stm32c0xx_hal.h"

#define PINS_PER_PORT 16

static GPIO_TypeDef * const ports[] = {
    GPIOA,
    GPIOB,
    GPIOC
};

#define PORT_COUNT (sizeof(ports) / sizeof(ports[0]))
#define GPIO_COUNT (PORT_COUNT * PINS_PER_PORT)

typedef struct {
    int pin;
    GPIO_InterruptHandler handler;
    void *context;
} GPIO_InterruptEntry;

static GPIO_InterruptEntry interrupts[PINS_PER_PORT];

void GPIO_Init(void){
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();
}

bool GPIO_IsValidPin(int pin){
    return pin >= 0 && pin < GPIO_COUNT;
}

bool GPIO_Config(int pin, GPIO_DirectionState state){
    if(!GPIO_IsValidPin(pin) || (state != GPIO_INPUT && state != GPIO_OUTPUT)){
        return false;
    }

    int port = pin / PINS_PER_PORT;
    int pin_port = pin % PINS_PER_PORT;

    GPIO_InitTypeDef config = {0};
    config.Pin = 1u << pin_port;
    config.Mode = (state == GPIO_INPUT) ? GPIO_MODE_INPUT : GPIO_MODE_OUTPUT_PP;
    config.Pull = GPIO_NOPULL;
    config.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(ports[port], &config);
    return true;
}

bool GPIO_Write(int pin, GPIO_State state){
    if(!GPIO_IsValidPin(pin) || (state != GPIO_HIGH && state != GPIO_LOW)){
        return false;
    }
    int port = pin / PINS_PER_PORT;
    int pin_port = pin % PINS_PER_PORT;

    uint32_t mode = (ports[port]->MODER >> (2 * pin_port)) & 3u;
    if(mode != 1u){
        return false;
    }

    HAL_GPIO_WritePin(ports[port], (1u << pin_port), state == GPIO_HIGH ? GPIO_PIN_SET : GPIO_PIN_RESET);
        return true;
}

GPIO_State GPIO_Read(int pin){ 
    if(!GPIO_IsValidPin(pin)){
        return GPIO_LOW;
    }

    int port = pin / PINS_PER_PORT;
    int pin_port = pin % PINS_PER_PORT;

    GPIO_PinState pin_state =  HAL_GPIO_ReadPin(ports[port], (1u << pin_port));
    return pin_state == GPIO_PIN_SET ? GPIO_HIGH : GPIO_LOW;
}

bool GPIO_RegisterInterruptHandler(int pin, GPIO_InterruptHandler handler, void *context){
    if(!GPIO_IsValidPin(pin) || handler == NULL){
        return false;
    }

    int exti_pin = pin % PINS_PER_PORT;
    if(interrupts[exti_pin].handler != NULL && interrupts[exti_pin].pin != pin){
        return false;
    }

    GPIO_InterruptEntry entry = {pin, handler, context};
    interrupts[exti_pin] = entry;

    return true;
}

bool GPIO_EnableInterrupt(int pin){
    if(!GPIO_IsValidPin(pin)){
        return false;
    }

    int port = pin / PINS_PER_PORT;
    int pin_port = pin % PINS_PER_PORT;

    if(interrupts[pin_port].handler == NULL || interrupts[pin_port].pin != pin){
        return false;
    }

    uint32_t mode = (ports[port]->MODER >> (2 * pin_port)) & 3u;
    if(mode != 0u){
        return false;
    }

    GPIO_InitTypeDef config = {0};
    config.Pin = 1u << pin_port;
    config.Mode = GPIO_MODE_IT_RISING_FALLING;
    config.Pull = GPIO_NOPULL;
    config.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(ports[port], &config);

    __HAL_GPIO_EXTI_CLEAR_RISING_IT(config.Pin);
    __HAL_GPIO_EXTI_CLEAR_FALLING_IT(config.Pin);

    IRQn_Type irq;

    if(pin_port <= 1){
        irq = EXTI0_1_IRQn;
    }
    else if(pin_port <= 3){
        irq = EXTI2_3_IRQn;
    }
    else{
        irq = EXTI4_15_IRQn;
    }

    HAL_NVIC_SetPriority(irq, 1, 0);
    HAL_NVIC_EnableIRQ(irq);

    return true;
}

static void GPIO_HandleInterrupt(uint16_t pin_mask){
    if(pin_mask == 0u){
        return;
    }

    int counter = 0;
    while(pin_mask > 1u){
        counter++;
        pin_mask >>= 1;
    }

    if(interrupts[counter].handler != NULL){
        interrupts[counter].handler(interrupts[counter].context);
    }
}

void HAL_GPIO_EXTI_Rising_Callback(uint16_t GPIO_Pin){
    GPIO_HandleInterrupt(GPIO_Pin);
}

void HAL_GPIO_EXTI_Falling_Callback(uint16_t GPIO_Pin){
    GPIO_HandleInterrupt(GPIO_Pin);
}

void EXTI0_1_IRQHandler(void){
    HAL_GPIO_EXTI_IRQHandler(1u);
    HAL_GPIO_EXTI_IRQHandler(1u << 1);
}

void EXTI2_3_IRQHandler(void){
    HAL_GPIO_EXTI_IRQHandler(1u << 2);
    HAL_GPIO_EXTI_IRQHandler(1u << 3);
}

void EXTI4_15_IRQHandler(void){
    for(int i = 4; i <= 15; i++){
        HAL_GPIO_EXTI_IRQHandler(1u << i);
    }
}