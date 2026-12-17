/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "usb_device.h"
#include "usbd_cdc_if.h"
#include "motorcontrol.h"
#include "stm32l4xx_hal_conf.h"

/*tof sensor*/

#include "vl53l0x_api_strings.h"
#include "vl53l0x_api.h"
#include "vl53l0x_def.h"
#include "vl53l0x_device.h"
#include "vl53l0x_interrupt_threshold_settings.h"
#include "vl53l0x_tuning.h"



/*tof sensor platform shiz*/
#include "vl53l0x_i2c_platform.h"
#include "vl53l0x_platform_log.h"
#include "vl53l0x_platform.h"
#include "vl53l0x_types.h"




/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
I2C_HandleTypeDef hi2c1;

PCD_HandleTypeDef hpcd_USB_FS;

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USB_PCD_Init(void);
static void MX_I2C1_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */


#define XSHUT 4
#define USB_BUF_LEN_RX 128
#define USB_BUF_LEN_TX 64
uint16_t usb_tx_buf[USB_BUF_LEN_TX];

uint8_t usb_rx_buff[USB_BUF_LEN_RX];
unint8_t usb_rx_flag=0;

int motor1_encA=0;
int motor1_encB=0;
int motor2_encA=0;
int motor2_encB=0;
float motor1_speed =0.0; //pulses per 
float motor2_speed =0.0;
enum states{ idle, reset ,calibration, scan}

states system_state = idle;
#define idle_request 0
#define calibration_request 1
#define reset_request 2
#define scan_request 3

int pul_per_rev = 1920;
int sweep_angle_LR = 45;
int sweep_angle_UD = 45;
int pul_per_sweep = =480;

VL53L0X_RangingMeasurementData_t measurement_data;


uint32_t get_time_difference(uint32_t prev, uint32_t now){//just in case it measures after an overflow
  if (now <prev){
    return (now + (2,147,483,647-prev) );
  }
  return (now-prev);
} 

int main(void)
{
  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();
  MX_Dual_PWM_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();
  HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_1);
  HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_2);

  HAL_TIM_PWM_Start(&htim15, TIM_CHANNEL_1);
  HAL_TIM_PWM_Start(&htim15, TIM_CHANNEL_2);
  MX_GPIO_Init();
  MX_USB_PCD_Init();
  MX_I2C1_Init();

  /*startup scanner to hardware standby*/

  
  HAL_GPIO_WritePin(GPIOA, XSHUT, GPIO_PIN_SET);
  /*more api shisz*/

  /*establish USB connection*/
  
  MX_USB_DEVICE_Init();
  
    VL53L0X_Error Status = VL53L0X_ERROR_NONE;
    VL53L0X_Dev_t MyDevice;
    VL53L0X_Dev_t *pMyDevice = &MyDevice;
    VL53L0X_Version_t     Version;
    VL53L0X_Version_t     *pVersion   = &Version;
    VL53L0X_DeviceInfo_t     DeviceInfo;

    pMyDevice->I2cDevAddr      = 0x52;
    pMyDevice->comms_type      =  1;
    pMyDevice->comms_speed_khz =  400;

    Status = VL53L0X_i2c_init(SerialCommStr, 460800);
    if (Status != VL53L0X_ERROR_NONE) {
        Status = VL53L0X_ERROR_CONTROL_INTERFACE;
        init_done = 1;
    } else
        printf ("Init Comms\n");

    
    if(Status == VL53L0X_ERROR_NONE)
    {
        status_int = VL53L0X_GetVersion(pVersion);
        if (status_int != 0)
            Status = VL53L0X_ERROR_CONTROL_INTERFACE;
    }


    if (Status ==VL53L0X_ERROR_NONE){
      Status = VL53L0X_DataInit(&MyDevice); 
    }

        if(Status == VL53L0X_ERROR_NONE)
    {
        Status = VL53L0X_GetDeviceInfo(&MyDevice, &DeviceInfo);
        if(Status == VL53L0X_ERROR_NONE)
        {
        if ((DeviceInfo.ProductRevisionMinor != 1) && (DeviceInfo.ProductRevisionMinor != 1)) {

                Status = VL53L0X_ERROR_NOT_SUPPORTED;
            }
        }
    }





  VL53L0X_SetDeviceMode(MyDevice,VL53L0X_DEVICEMODE_SINGLE_RANGING);
  


  while (1)
  { 

    switch (system_state){
      case idle:
        //awaiting state from usb
          if (usb_rx_flag){
            swtich (usb_rx_buff[usb_rx_buff_len-1]){
              case calibration_request:
                  system_state=calibration;
                  break;
              case reset_request:
                  system_state=reset;
                  break;
              case scan_request:
                  system_state=scan;
                  break;
              case idle_request:
                  system_state=idle;
                  break;
            }
            
          }
      case calibration: //calibrating motor directions and speeeeeeds
          // see what dis those
          motor1_left(50);
          motor2_down(50);
          break;
      case reset; //going back to default 
          int prev_motor1_encA=0;
          int prev_motor2_encA=0;
          motor1_encA=0;
          motor1_encB=0;
          motor2_encA=0;
          motor2_encB=0;

         //idk what value 
          uint32_t motor_wait_time = 100000;
          uint32_t motor_wait_time_dif;
          uint32_t motor_wait_time_prev = __HAL_TIM_GET_COUNTER(&htim2);
          uint32_t motor_wait_time_current = motor_wait_time_prev;
          
          uint32_t speed_sampling_period = 10000;
          uint32_t speed_sample_time_prev;
          uint32_t speed_sample_time_current;

          motor1_left(3);


          
          while (get_time_difference(motor_wait_time_prev,motor_wait_time_current) <motor_wait_time){
              motor_wait_time_current =__HAL_TIM_GET_COUNTER(&htim2);;
          }
          motor1_speed = (motor1_encA+motor1_encB)/100000;
          motor1_encA=0;
          motor1_encB=0;

            //waiting for zero speed (hit edge)

          while( motor1_speed>0.1){
            //sampling period ig
            speed_sample_time_prev = __HAL_TIM_GET_COUNTER(&htim2);
            speed_sample_time_current = speed_sample_time_prev;
            while ( get_time_difference(speed_sample_time_prev,speed_sample_time_current) > speed_sampling_period){
               speed_sample_time_current =  __HAL_TIM_GET_COUNTER(&htim2);
            }
            motor1_speed = (motor1_speed*0.6) + (motor1_encA+motor1_encB)/speed_sampling_period;
            }
           motor_wait_time_prev = __HAL_TIM_GET_COUNTER(&htim2);
           motor_wait_time_current = motor_wait_time_prev;

           motor2_encA=0;
           motor2_encB=0;
           motor2_up(3);

           while (get_time_difference(motor_wait_time_prev,motor_wait_time_current) <motor_wait_time){
              motor_wait_time_current =__HAL_TIM_GET_COUNTER(&htim2);;
           }
          motor2_speed = (motor2_encA+motor2_encB)/100000;
          motor2_encA=0;
          motor2_encB=0;
            while( motor2_speed>0.1){
            speed_sample_time_prev = __HAL_TIM_GET_COUNTER(&htim2);
            speed_sample_time_current = speed_sample_time_prev;
            while ( get_time_difference(speed_sample_time_prev,speed_sample_time_current) > speed_sampling_period){
               speed_sample_time_current =  __HAL_TIM_GET_COUNTER(&htim2);
            }
            motor2_speed = (motor2_speed*0.6) + (motor2_encA+motor2_encB)/speed_sampling_period;
          }
          system_state = idle;
          break;

         case scan_request; //asuming reset
            uint16_t motor1_enc_temp = 0;
            uint16_t motor2_enc_temp = 0;
            motor1_encA=0;
            motor1_encB=0;
            motor2_encA=0;
            motor2_encB=0;

            //loop lr then down
            uint8_t tx_buff_index=0;
            while (motor2_encA<=pul_per_sweep){
              do {
                  if (motor2_encB % 2==0){
                      motor1_right(5);
                  }
                  else{
                     motor1_left(5);
                  }
                  while (motor1_enc_temp<=motor1_encA){ //wait till single pulse 
                    ;
                  }
                  motor_1_stop();
                  motor1_enc_temp=motor1_encA;

                  VL53L0X_PerformSingleRangingMeasurement(MyDevice,&measurement_data);
                   //deal with later
                  usb_tx_buf[tx_buff_index] = measurement_data.RangeMilliMeter;
                  tx_buff_index++;
                  if (tx_buff_index>=USB_BUF_LEN_TX){
                      CDC_Transmit_FS(usb_tx_buf,128);
                      tx_buf_index=0;
                  }
                  
                } while (motor1_encA<pul_per_sweep);
              motor1_enc_temp=0;
              motor2_down(5);
              while(motor2_enc_temp <= motor2_encA){
                ;
              }
               motor2_enc_temp=motor2_encA;
              motor2_stop();
            }
            CDC_Transmit_FS(usb_tx_buf,tx_buf_index-1);
            
          }
  }
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  if (HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_MSI;
  RCC_OscInitStruct.MSIState = RCC_MSI_ON;
  RCC_OscInitStruct.MSICalibrationValue = 0;
  RCC_OscInitStruct.MSIClockRange = RCC_MSIRANGE_11;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_MSI;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief I2C1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_I2C1_Init(void)
{

  /* USER CODE BEGIN I2C1_Init 0 */

  /* USER CODE END I2C1_Init 0 */

  /* USER CODE BEGIN I2C1_Init 1 */

  /* USER CODE END I2C1_Init 1 */
  hi2c1.Instance = I2C1;
  hi2c1.Init.Timing = 0x10805D88;
  hi2c1.Init.OwnAddress1 = 0;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.OwnAddress2Masks = I2C_OA2_NOMASK;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Analogue filter
  */
  if (HAL_I2CEx_ConfigAnalogFilter(&hi2c1, I2C_ANALOGFILTER_ENABLE) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Digital filter
  */
  if (HAL_I2CEx_ConfigDigitalFilter(&hi2c1, 0) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN I2C1_Init 2 */

  /* USER CODE END I2C1_Init 2 */

}

/**
  * @brief USB Initialization Function
  * @param None
  * @retval None
  */
static void MX_USB_PCD_Init(void)
{

  /* USER CODE BEGIN USB_Init 0 */

  /* USER CODE END USB_Init 0 */

  /* USER CODE BEGIN USB_Init 1 */

  /* USER CODE END USB_Init 1 */
  hpcd_USB_FS.Instance = USB;
  hpcd_USB_FS.Init.dev_endpoints = 8;
  hpcd_USB_FS.Init.speed = PCD_SPEED_FULL;
  hpcd_USB_FS.Init.phy_itface = PCD_PHY_EMBEDDED;
  hpcd_USB_FS.Init.Sof_enable = DISABLE;
  hpcd_USB_FS.Init.low_power_enable = DISABLE;
  hpcd_USB_FS.Init.lpm_enable = DISABLE;
  hpcd_USB_FS.Init.battery_charging_enable = DISABLE;
  if (HAL_PCD_Init(&hpcd_USB_FS) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USB_Init 2 */

  /* USER CODE END USB_Init 2 */

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pins : PA0 PA1 PA2 PA3 */
  GPIO_InitStruct.Pin = GPIO_PIN_0|GPIO_PIN_1|GPIO_PIN_2|GPIO_PIN_3;
  GPIO_InitStruct.Mode = GPIO_MODE_ANALOG;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pin : PA7 */
  GPIO_InitStruct.Pin = GPIO_PIN_7;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pins : PB0 PB1 PB3 PB4 */
  GPIO_InitStruct.Pin = GPIO_PIN_0|GPIO_PIN_1|GPIO_PIN_3|GPIO_PIN_4;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /* EXTI interrupt init*/
  HAL_NVIC_SetPriority(EXTI0_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(EXTI0_IRQn);

  HAL_NVIC_SetPriority(EXTI1_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(EXTI1_IRQn);

  HAL_NVIC_SetPriority(EXTI3_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(EXTI3_IRQn);

  HAL_NVIC_SetPriority(EXTI4_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(EXTI4_IRQn);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
	  
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */

void USB_rx_callback(uint8_t* buf, uint32_t *Len){
  memccpy(usb_rx_buff,buf,*Len);
  usb_rx_buff_len = *Len;
  usb_rx_flag = 1;
}