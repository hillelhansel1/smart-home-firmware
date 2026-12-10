#include "stm32c0xx_hal.h"
#include "drivers/gpio.h"
#include "house/room.h"

void SysTick_Handler(void){
    HAL_IncTick();
}

int main(void){
    HAL_Init();
    GPIO_Init();

    Room room;
    Room_Init(&room);

    int motion_index = add_motion_detector(&room, 1);
    int light_index = add_light(&room, 17);

    int smoke_index = add_smoke_detector(&room, 2);
    int sprinkler_index = add_sprinkler(&room, 18);

    if(motion_index == -1 || light_index == -1 ||
       smoke_index == -1 || sprinkler_index == -1){
        while(1){}
    }

    link_motion_to_light(&room, motion_index, light_index);
    link_smoke_to_sprinkler(&room, sprinkler_index);

    while(1){
        Room_Update(&room);
    }
}