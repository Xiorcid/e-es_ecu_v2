/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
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

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __MAIN_H
#define __MAIN_H

#include "ugui_config.h"
#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32u5xx_hal.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "stdbool.h"
#include "ugui.h"
#include <stdint.h>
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
#define TURN_L_Pin GPIO_PIN_0
#define TURN_L_GPIO_Port GPIOA
#define TURN_R_Pin GPIO_PIN_1
#define TURN_R_GPIO_Port GPIOA
#define FRONT_SEL_Pin GPIO_PIN_2
#define FRONT_SEL_GPIO_Port GPIOA
#define FRONT_EN_Pin GPIO_PIN_3
#define FRONT_EN_GPIO_Port GPIOA
#define BRK_IN_Pin GPIO_PIN_4
#define BRK_IN_GPIO_Port GPIOA
#define EMERG_Pin GPIO_PIN_5
#define EMERG_GPIO_Port GPIOA
#define CAN_STBY_Pin GPIO_PIN_10
#define CAN_STBY_GPIO_Port GPIOC

/* USER CODE BEGIN Private defines */
extern bool static_bg_drawn;

typedef enum {
    CAR_TYPE_GAS,
    CAR_TYPE_EV
} CarType;

/* Master State Structure */
typedef struct {
    CarType type;
    UG_S16 speed;         // km/h or mph
    UG_S16 rpm_power;     // RPM (Gas) or kW (EV)
    UG_U8 energy_level;   // 0-100% (Fuel tank or Battery SoC)
    UG_S16 range;         // Remaining range in km/miles
    UG_S16 vbat;          // Motor or Coolant temperature
    UG_S16 temp;
    bool eco;
    bool cruise;
    char gear;            // 'P', 'R', 'N', 'D'
    UG_U16 warnings;      // Bitmask for indicators
} CarState;

#define WARN_CHECK_ENGINE 0x01
#define WARN_BATTERY      0x02
#define WARN_ABS          0x04
#define WARN_OIL          0x08

#define PI 3.14159265f
#define DEG2RAD (PI / 180.0f)
/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
