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
#include "string.h"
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

typedef enum {
    GEAR_P = 0,
    GEAR_R,
    GEAR_N,
    GEAR_D,
    GEAR_FAULT
} Gear;

typedef enum{
    TEST
} Errors;
typedef enum{
    HDL_OFF = 0,
    HDL_RETRACTED,
    HDL_ON,
    HDL_FAULT,
    HDL_WINK
} Lights;

typedef enum{
    DIR_OFF = 0,
    DIR_RIGHT,
    DIR_LEFT,
    TURN_FAULT,
    HAZARD
} Turns;
typedef enum{
    BCM_OK = 0x10,
    BCM_COMM_ERR,
    SHIFT_TO_N_FOR_P,
    CANT_SWITCH_TO_P_STOP
}BCM_Errors;

typedef enum{
    FLCM_OK = 0x20,
    FLCM_COMM_ERR,
    HDL_DRV_FAULT
}FLCM_Errors;
typedef enum{
    RLCM_OK = 0x30,
    RLCM_COMM_ERR,
    PARKTRONIC_FAILURE
}RLCM_Errors;

typedef enum{
    PSU_OK = 0x40,
    PSU_COMM_ERR
}PSU_Errors;

typedef enum{
    LIMP_OFF,
    LIMP_DRV,
    LIMP_AUTO
} Limp_mode;

/* Master State Structure */
typedef struct {
    uint16_t speed;         
    float power;   
    float vbat;
    bool eco;
    bool wink;
    bool cruise;
    float cruise_speed;
    uint8_t gear;  
    uint8_t hdl_state;
    uint8_t turn_state;
    bool hazard_state;        
    uint8_t errors[20];
    int error_count;
    uint8_t limp_mode;
    uint16_t park_dist_mm;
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
