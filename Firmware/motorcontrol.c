#include "motorcontrol.h"


void motor1_left(int duty_cycle){
     __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_2 ,0);  

     __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, duty_cycle*5);  

}
void motor1_right(int duty_cycle){
 __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1,0);  

 __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_2, duty_cycle*5);  

}

void motor2_up(int duty_cycle)
void motor2_down(int duty_cycle)

void