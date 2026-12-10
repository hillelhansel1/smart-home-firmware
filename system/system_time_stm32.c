#include "system_time.h"
#include "stm32c0xx_hal.h"

static uint32_t last_tick = 0;
static uint64_t total_time = 0;

uint64_t Time_GetMilliseconds(void){
    uint32_t time = HAL_GetTick();
    total_time += (uint64_t)(time - last_tick);
    last_tick = time;
    return total_time;
}