/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32f1xx_hal.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */

/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

/* USER CODE END EM */

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN EFP */

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
#define LED_Pin GPIO_PIN_13
#define LED_GPIO_Port GPIOC
#define BUTTON_LEFT_Pin GPIO_PIN_0
#define BUTTON_LEFT_GPIO_Port GPIOA
#define BUTTON_LEFT_EXTI_IRQn EXTI0_IRQn
#define BUTTON_RIGHT_Pin GPIO_PIN_1
#define BUTTON_RIGHT_GPIO_Port GPIOA
#define BUTTON_RIGHT_EXTI_IRQn EXTI1_IRQn
#define NRF24L01_CE_Pin GPIO_PIN_2
#define NRF24L01_CE_GPIO_Port GPIOA
#define NRF24L01_IRQ_Pin GPIO_PIN_3
#define NRF24L01_IRQ_GPIO_Port GPIOA
#define NRF24L01_IRQ_EXTI_IRQn EXTI3_IRQn
#define NRF24L01_CSN_Pin GPIO_PIN_4
#define NRF24L01_CSN_GPIO_Port GPIOA

/* USER CODE BEGIN Private defines */
#define UART_RX_BUFFER_SIZE 1024
#define STRING_QUEUE_SIZE 20
#define BUTTON_ON_Pin BUTTON_RIGHT_Pin
#define BUTTON_OFF_Pin BUTTON_LEFT_Pin
/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
