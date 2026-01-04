/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  * This file contains the common defines of the application.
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
#include "stm32f4xx_hal.h"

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

// --- SHIFT REGISTER PINS (SPI) ---
#define LATCH_Pin GPIO_PIN_4
#define LATCH_GPIO_Port GPIOA
#define SCK_Pin GPIO_PIN_5
#define SCK_GPIO_Port GPIOA
#define DATA_Pin GPIO_PIN_7
#define DATA_GPIO_Port GPIOA

// --- START BUTTON (PA8) ---
#define START_BTN_Pin GPIO_PIN_8
#define START_BTN_GPIO_Port GPIOA

// --- BUZZER (PB10) ---
#define BUZZER_Pin GPIO_PIN_10
#define BUZZER_GPIO_Port GPIOB

// --- GAME BUTTONS (Input) ---
// Button 1-5 (Port A)
#define BTN1_Pin GPIO_PIN_0
#define BTN1_GPIO_Port GPIOA
#define BTN2_Pin GPIO_PIN_1
#define BTN2_GPIO_Port GPIOA
#define BTN3_Pin GPIO_PIN_2
#define BTN3_GPIO_Port GPIOA
#define BTN4_Pin GPIO_PIN_3
#define BTN4_GPIO_Port GPIOA
#define BTN5_Pin GPIO_PIN_6
#define BTN5_GPIO_Port GPIOA

// Button 6 (Pindah ke PB12)
#define BTN6_Pin GPIO_PIN_12
#define BTN6_GPIO_Port GPIOB

// Button 7-9 (Port B)
#define BTN7_Pin GPIO_PIN_0
#define BTN7_GPIO_Port GPIOB
#define BTN8_Pin GPIO_PIN_1
#define BTN8_GPIO_Port GPIOB
#define BTN9_Pin GPIO_PIN_2
#define BTN9_GPIO_Port GPIOB

// --- LCD I2C PINS ---
#define LCD_SCL_Pin GPIO_PIN_6
#define LCD_SCL_GPIO_Port GPIOB
#define LCD_SDA_Pin GPIO_PIN_7
#define LCD_SDA_GPIO_Port GPIOB

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */