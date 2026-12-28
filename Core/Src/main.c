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
#include "app_freertos.h"
#include "jpeg_utils_conf.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdint.h>
#include <string.h>
#include <stdbool.h>
#include <stdio.h>
#include "ugui.h"
#include "math.h"
#include "bitmaps.h"
#include "graphics.h"
#include "park_frames.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
/* Powertrain Types */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define RPI_DISP_I2C_ADDR  (0x45 << 1) // 0x8A
#define TOUCH_ADDR (0x38 << 1)
#define RPI_REG_POWER      0x04
#define RPI_REG_BACKLIGHT  0x86

#define MIN_PARK_DIST_MM  300

#define FB_WIDTH   800
#define FB_HEIGHT  480
 

#define INCLUDE_DEBUG_INFO
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */
#define CONSTRAIN(x, low, high) \
    ((x) < (low) ? (low) : ((x) > (high) ? (high) : (x)))
/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

DMA2D_HandleTypeDef hdma2d;

DSI_HandleTypeDef hdsi;

FDCAN_HandleTypeDef hfdcan1;

I2C_HandleTypeDef hi2c1;

JPEG_HandleTypeDef hjpeg;

LTDC_HandleTypeDef hltdc;

/* USER CODE BEGIN PV */
/* Replace your current fb declaration with this: */
__attribute__((section(".framebuffer"), aligned(64)))
uint16_t fb[2][FB_HEIGHT * FB_WIDTH]; 

uint16_t static_bg_buffer[FB_WIDTH*FB_HEIGHT]; // Buffer for static background elements
bool static_bg_drawn = false;
bool swap_pending = false;

bool turn_toggle = false;
bool park_toggle = false;
uint16_t park_period = 0;

uint8_t draw_buffer_idx = 0; // Used for double buffering

UG_GUI gui;

UG_BMP eng_temp_icon = {
    .p = (void*)eng_temp_38x38, // Pointer to the pixel array
    .width = 38,                    // Image width in pixels
    .height = 38,                   // Image height in pixels
    .bpp = 16,                     // Bits per pixel (16 for RGB565)
    .colors = BMP_RGB565           // Color format macro used by uGUI
};

UG_BMP low_batt = {
    .p = (void*)low_batt_63x63, // Pointer to the pixel array
    .width = 63,                   // Image width in pixels
    .height = 63,                   // Image height in pixels
    .bpp = 16,                     // Bits per pixel (16 for RGB565)
    .colors = BMP_RGB565           // Color format macro used by uGUI
};

UG_BMP limp_red = {
    .p = (void*)limp_red_63x63, // Pointer to the pixel array
    .width = 63,                   // Image width in pixels
    .height = 63,                   // Image height in pixels
    .bpp = 16,                     // Bits per pixel (16 for RGB565)
    .colors = BMP_RGB565           // Color format macro used by uGUI
};

UG_BMP limp_yellow = {
    .p = (void*)limp_yellow_63x63, // Pointer to the pixel array
    .width = 63,                   // Image width in pixels
    .height = 63,                   // Image height in pixels
    .bpp = 16,                     // Bits per pixel (16 for RGB565)
    .colors = BMP_RGB565           // Color format macro used by uGUI
};

UG_BMP turn_right_icon = {
    .p = (void*)turn_right_128x64, // Pointer to the pixel array
    .width = 128,                   // Image width in pixels
    .height = 64,                   // Image height in pixels
    .bpp = 16,                     // Bits per pixel (16 for RGB565)
    .colors = BMP_RGB565           // Color format macro used by uGUI
};

UG_BMP turn_left_icon = {
    .p = (void*)turn_left_128x64, // Pointer to the pixel array
    .width = 128,                   // Image width in pixels
    .height = 64,                   // Image height in pixels
    .bpp = 16,                     // Bits per pixel (16 for RGB565)
    .colors = BMP_RGB565           // Color format macro used by uGUI
};

UG_BMP cruise_active = {
    .p = (void*)cruise_active_63x63, // Pointer to the pixel array
    .width = 63,                   // Image width in pixels
    .height = 63,                   // Image height in pixels
    .bpp = 16,                     // Bits per pixel (16 for RGB565)
    .colors = BMP_RGB565           // Color format macro used by uGUI
};

UG_BMP cruise_set = {
    .p = (void*)cruise_set_63x63, // Pointer to the pixel array
    .width = 63,                   // Image width in pixels
    .height = 63,                   // Image height in pixels
    .bpp = 16,                     // Bits per pixel (16 for RGB565)
    .colors = BMP_RGB565           // Color format macro used by uGUI
};

UG_BMP eco_mode = {
    .p = (void*)eco_mode_63x63, // Pointer to the pixel array
    .width = 63,                   // Image width in pixels
    .height = 63,                   // Image height in pixels
    .bpp = 16,                     // Bits per pixel (16 for RGB565)
    .colors = BMP_RGB565           // Color format macro used by uGUI
};

UG_BMP shift_icon = {
    .p = (void*)shift_icon_rgb565, // Pointer to the pixel array
    .width = 45,                   // Image width in pixels
    .height = 160,                   // Image height in pixels
    .bpp = 16,                     // Bits per pixel (16 for RGB565)
    .colors = BMP_RGB565           // Color format macro used by uGUI
};


UG_BMP hazard_icon = {
    .p = (void*)hazard_icon_63x63, // Pointer to the pixel array
    .width = 63,                   // Image width in pixels
    .height = 63,                   // Image height in pixels
    .bpp = 16,                     // Bits per pixel (16 for RGB565)
    .colors = BMP_RGB565           // Color format macro used by uGUI
};

UG_BMP daylight_icon = {
    .p = (void*)daylight_icon_63x63, // Pointer to the pixel array
    .width = 63,                   // Image width in pixels
    .height = 63,                   // Image height in pixels
    .bpp = 16,                     // Bits per pixel (16 for RGB565)
    .colors = BMP_RGB565           // Color format macro used by uGUI
};

UG_BMP parking_sensor = {
    .p = (void*)parking_sensor_63x63, // Pointer to the pixel array
    .width = 63,                   // Image width in pixels
    .height = 63,                   // Image height in pixels
    .bpp = 16,                     // Bits per pixel (16 for RGB565)
    .colors = BMP_RGB565           // Color format macro used by uGUI
};

UG_BMP drl_icon = {
    .p = (void*)drl_icon_128x64, // Pointer to the pixel array
    .width = 112,                   // Image width in pixels
    .height = 63,                   // Image height in pixels
    .bpp = 16,                     // Bits per pixel (16 for RGB565)
    .colors = BMP_RGB565           // Color format macro used by uGUI
};

UG_BMP parking_icon = {
    .p = (void*)parking_icon_81x64, // Pointer to the pixel array
    .width = 81,                   // Image width in pixels
    .height = 64,                   // Image height in pixels
    .bpp = 16,                     // Bits per pixel (16 for RGB565)
    .colors = BMP_RGB565           // Color format macro used by uGUI
};

UG_BMP antistall_icon = {
    .p = (void*)antistall_icon_81x64, // Pointer to the pixel array
    .width = 81,                   // Image width in pixels
    .height = 64,                   // Image height in pixels
    .bpp = 16,                     // Bits per pixel (16 for RGB565)
    .colors = BMP_RGB565           // Color format macro used by uGUI
};

UG_BMP limiter_icon = {
    .p = (void*)speed_limiter_icon_rgb565, // Pointer to the pixel array
    .width = 63,                   // Image width in pixels
    .height = 63,                   // Image height in pixels
    .bpp = 16,                     // Bits per pixel (16 for RGB565)
    .colors = BMP_RGB565           // Color format macro used by uGUI
};

UG_BMP wink_icon = {
    .p = (void*)icon_popup_wink_63x63, // Pointer to the pixel array
    .width = 63,                   // Image width in pixels
    .height = 63,                   // Image height in pixels
    .bpp = 16,                     // Bits per pixel (16 for RGB565)
    .colors = BMP_RGB565           // Color format macro used by uGUI
};


UG_BMP static_bg = {
    .p = (void*)static_bg_buffer, // Pointer to the pixel array
    .width = FB_WIDTH,                   // Image width in pixels
    .height = FB_HEIGHT,                   // Image height in pixels
    .bpp = 16,                     // Bits per pixel (16 for RGB565)
    .colors = BMP_RGB565           // Color format macro used by uGUI
};


FDCAN_TxHeaderTypeDef   TxHeader;
uint8_t               TxData[8];
uint32_t              TxMailbox;

FDCAN_RxHeaderTypeDef   RxHeader;
uint8_t               RxData[8];

uint32_t last_bcm_comm, last_esc_comm, last_flcm_comm, last_rlcm_comm, last_psu_comm;

uint8_t can_getdata_tmpl[8] = {0x02, 0x01, 0x0D, 0x0C, 0x05, 0x55, 0x55, 0x55};
uint8_t can_geterr_tmpl[8] = {0x03, 0x01, 0x55, 0x55, 0x55, 0x55, 0x55, 0x55};

CarState state = {
  .speed = 0,         
  .power = 0,   
  .vbat = 56,
  .eco = false,
  .cruise = false,
  .wink = false,
  .cruise_speed = 20,
  .gear = GEAR_FAULT,         
  .errors = {0},
  .error_count = 0,
  .limp_mode = LIMP_OFF
};

volatile uint32_t rx_count = 0;

const char *BCM_Errors_Explained[] = {"OK", "BCM communication error", "For 'P', shift to 'N' first", "Stop the car for 'P'"};
const char *FLCM_Errors_Explained[] = {"OK", "FLCM communication error", "Headlight motor driver malfunction"};
const char *RLCM_Errors_Explained[] = {"OK", "RLCM communication error", "Parking sensor malfunction"};
int element_count = 0;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
void PeriphCommonClock_Config(void);
static void SystemPower_Config(void);
static void MX_GPIO_Init(void);
static void MX_ICACHE_Init(void);
static void MX_LTDC_Init(void);
static void MX_DMA2D_Init(void);
static void MX_DSIHOST_DSI_Init(void);
static void MX_FDCAN1_Init(void);
static void MX_I2C1_Init(void);
static void MX_JPEG_Init(void);
/* USER CODE BEGIN PFP */
void Dashboard_Draw(void);
void RenderDashboard(CarState* state);
void Cache_Static_Parts(CarState* state);
void DMA2D_Config(void);
bool Add_Error(uint8_t element);
bool Remove_Error(uint8_t element);
bool Check_Error(uint8_t element);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* Private define ------------------------------------------------------------*/


static void icn6211_write(uint8_t reg, uint8_t val)
{
    HAL_DSI_ShortWrite(
        &hdsi,
        0,
        DSI_GEN_SHORT_PKT_WRITE_P2,
        reg,
        val
    );
}

/* Function to enable RPi screen backlight */
void Enable_RPi_Backlight(void)
{
    uint8_t power_on = 0x01;  // Bit 0 = 1 (Power On)
    uint8_t brightness = 0x55; // 255 = Max brightness

    // 1. Turn on the display's internal power regulators
    if (HAL_I2C_Mem_Write(&hi2c1, RPI_DISP_I2C_ADDR, RPI_REG_POWER, I2C_MEMADD_SIZE_8BIT, &power_on, 1, 100) != HAL_OK)
    {
        // Handle I2C Error (e.g., print a debug message)
    }

    HAL_Delay(50); // Give the panel a moment to power up

    // 2. Set backlight brightness to maximum
    if (HAL_I2C_Mem_Write(&hi2c1, RPI_DISP_I2C_ADDR, RPI_REG_BACKLIGHT, I2C_MEMADD_SIZE_8BIT, &brightness, 1, 100) != HAL_OK)
    {
        // Handle I2C Error
    }
}

typedef struct{
  bool Present;
  bool lockbit;
  uint16_t X;
  uint16_t Y;
  uint8_t d[5];
} Touch;

Touch touch = {
  .Present = false,
  .lockbit = false,
  .X = 0,
  .Y = 0,
  .d = {0},
};

bool Touch_Read()
{
    if (HAL_I2C_Mem_Read_IT(&hi2c1, TOUCH_ADDR, 0x02, I2C_MEMADD_SIZE_8BIT, touch.d, sizeof(touch.d)) != HAL_OK){
      return false;
    }    
    return true;
}

static uint32_t SetPanelConfig(void)
{
 if (HAL_DSI_Start(&hdsi) != HAL_OK) return 1;

  HAL_Delay(100);

    // Software reset
    HAL_DSI_ShortWrite(&hdsi, 0,
        DSI_DCS_SHORT_PKT_WRITE_P0,
        0x01, 0);

    HAL_Delay(120);

    // Sleep out
    HAL_DSI_ShortWrite(&hdsi, 0,
        DSI_DCS_SHORT_PKT_WRITE_P0,
        0x11, 0);

    HAL_Delay(200);

    // ICN6211 vendor registers
    icn6211_write(0x7A, 0xC1);

    icn6211_write(0x20, 0x20);
    icn6211_write(0x21, 0xE0);
    icn6211_write(0x22, 0x13);

    icn6211_write(0x23, 0x08);
    icn6211_write(0x24, 0x04);
    icn6211_write(0x25, 0x08);

    icn6211_write(0x26, 0x00);

    icn6211_write(0x27, 0x08);
    icn6211_write(0x28, 0x04);
    icn6211_write(0x29, 0x08);

    icn6211_write(0x34, 0x80);

    // 2 lane RGB888
    icn6211_write(0x86, 0x29);

    icn6211_write(0xB5, 0xA0);

    icn6211_write(0x5C, 0xFF);

    icn6211_write(0x2A, 0x01);

    icn6211_write(0x56, 0x92);
    icn6211_write(0x6B, 0x71);
    icn6211_write(0x69, 0x15);

    icn6211_write(0x10, 0x40);
    icn6211_write(0x11, 0x88);

    icn6211_write(0xB6, 0x20);

    icn6211_write(0x51, 0x20);

    icn6211_write(0x09, 0x10);

    HAL_Delay(20);

    // Display ON
    HAL_DSI_ShortWrite(&hdsi, 0,
        DSI_DCS_SHORT_PKT_WRITE_P0,
        0x29, 0);

    HAL_Delay(100);
  Enable_RPi_Backlight();
  HAL_Delay(10);

  return 0;
}

void FB_SetPixel(UG_S16 x, UG_S16 y, UG_COLOR color)
{
  if (x < 0 || y < 0 || x >= FB_WIDTH || y >= FB_HEIGHT) return;

  if(!static_bg_drawn){
    static_bg_buffer[y * FB_WIDTH + x] = color;
  } else {
    fb[draw_buffer_idx][y * FB_WIDTH + x] = color;
  }
}

long map(long x, long in_min, long in_max, long out_min, long out_max) {
  return (x - in_min) * (out_max - out_min) / (in_max - in_min) + out_min;
}


void CAN_Send(uint16_t id, uint8_t data[8]){
    // Address & Identifier
  TxHeader.Identifier = id;              // OBD-II Broadcast Request ID
  TxHeader.IdType = FDCAN_STANDARD_ID;      // 11-bit Standard ID (use FDCAN_EXTENDED_ID for 29-bit)
  TxHeader.TxFrameType = FDCAN_DATA_FRAME;  // Transmit Data Frame
  TxHeader.DataLength = FDCAN_DLC_BYTES_8;  // 8 Bytes payload

  // Bitrate & Mode Configuration
  TxHeader.FDFormat = FDCAN_CLASSIC_CAN;    // Set to FDCAN_FD_CAN if using CAN FD
  TxHeader.BitRateSwitch = FDCAN_BRS_OFF;   // Turn OFF bitrate switching for standard OBD-II
  TxHeader.ErrorStateIndicator = FDCAN_ESI_ACTIVE;
  TxHeader.TxEventFifoControl = FDCAN_NO_TX_EVENTS;
  TxHeader.MessageMarker = 0; 

  if (HAL_FDCAN_AddMessageToTxFifoQ(&hfdcan1, &TxHeader, data) != HAL_OK) {
    Error_Handler();
  }
}

void CAN_RequestErrors(){
      // Address & Identifier
  TxHeader.Identifier = 0x30;              // OBD-II Broadcast Request ID
  TxHeader.IdType = FDCAN_STANDARD_ID;      // 11-bit Standard ID (use FDCAN_EXTENDED_ID for 29-bit)
  TxHeader.TxFrameType = FDCAN_REMOTE_FRAME;  // Transmit Data Frame
  TxHeader.DataLength = FDCAN_DLC_BYTES_8;  // 8 Bytes payload

  // Bitrate & Mode Configuration
  TxHeader.FDFormat = FDCAN_CLASSIC_CAN;    // Set to FDCAN_FD_CAN if using CAN FD
  TxHeader.BitRateSwitch = FDCAN_BRS_OFF;   // Turn OFF bitrate switching for standard OBD-II
  TxHeader.ErrorStateIndicator = FDCAN_ESI_ACTIVE;
  TxHeader.TxEventFifoControl = FDCAN_NO_TX_EVENTS;
  TxHeader.MessageMarker = 0; 

  uint8_t data[8] = {0};

  if (HAL_FDCAN_AddMessageToTxFifoQ(&hfdcan1, &TxHeader, data) != HAL_OK) {
    Error_Handler();
  }
}

void CPU_Init(){
    UG_Init(&gui, FB_SetPixel, FB_WIDTH, FB_HEIGHT);

  HAL_GPIO_WritePin(CAN_STBY_GPIO_Port, CAN_STBY_Pin, GPIO_PIN_RESET);

  DMA2D_Config();

  if(SetPanelConfig() != 0){
    Error_Handler();
  }

  FDCAN_FilterTypeDef filter = {0};

  filter.IdType = FDCAN_STANDARD_ID;
  filter.FilterIndex = 0;
  filter.FilterType = FDCAN_FILTER_MASK;
  filter.FilterConfig = FDCAN_FILTER_TO_RXFIFO0;

  filter.FilterID1 = 0x000;
  filter.FilterID2 = 0x000;

  HAL_FDCAN_ConfigFilter(&hfdcan1, &filter);

  if (HAL_FDCAN_Start(&hfdcan1) != HAL_OK) {
    Error_Handler();
  }

  Cache_Static_Parts(&state);
}
/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the System Power */
  SystemPower_Config();

  /* Configure the system clock */
  SystemClock_Config();

  /* Configure the peripherals common clocks */
  PeriphCommonClock_Config();

  /* USER CODE BEGIN SysInit */
  memset(fb, 0, sizeof(fb));
  memset(static_bg_buffer, 0, sizeof(static_bg_buffer));
  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_ICACHE_Init();
  MX_LTDC_Init();
  MX_DMA2D_Init();
  MX_DSIHOST_DSI_Init();
  MX_FDCAN1_Init();
  MX_I2C1_Init();
  MX_JPEG_Init();
  /* USER CODE BEGIN 2 */
  CPU_Init();
  /* USER CODE END 2 */

  /* Init scheduler */
  osKernelInitialize();
  /* Call init function for freertos objects (in app_freertos.c) */
  MX_FREERTOS_Init();

  /* Start scheduler */
  osKernelStart();

  /* We should never get here as control is now taken by the scheduler */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    // static uint32_t park_tmr = 0;
    // if(HAL_GetTick() - park_tmr > 667){
    //   park_toggle = !park_toggle;
    //   park_tmr = HAL_GetTick();
    // }


    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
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

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLMBOOST = RCC_PLLMBOOST_DIV1;
  RCC_OscInitStruct.PLL.PLLM = 1;
  RCC_OscInitStruct.PLL.PLLN = 20;
  RCC_OscInitStruct.PLL.PLLP = 2;
  RCC_OscInitStruct.PLL.PLLQ = 2;
  RCC_OscInitStruct.PLL.PLLR = 1;
  RCC_OscInitStruct.PLL.PLLRGE = RCC_PLLVCIRANGE_1;
  RCC_OscInitStruct.PLL.PLLFRACN = 0;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2
                              |RCC_CLOCKTYPE_PCLK3;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB3CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_4) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief Peripherals Common Clock Configuration
  * @retval None
  */
void PeriphCommonClock_Config(void)
{
  RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};

  /** Initializes the common periph clock
  */
  PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_LTDC|RCC_PERIPHCLK_DSI;
  PeriphClkInit.DsiClockSelection = RCC_DSICLKSOURCE_PLL3;
  PeriphClkInit.LtdcClockSelection = RCC_LTDCCLKSOURCE_PLL3;
  PeriphClkInit.PLL3.PLL3Source = RCC_PLLSOURCE_HSE;
  PeriphClkInit.PLL3.PLL3M = 2;
  PeriphClkInit.PLL3.PLL3N = 125;
  PeriphClkInit.PLL3.PLL3P = 8;
  PeriphClkInit.PLL3.PLL3Q = 2;
  PeriphClkInit.PLL3.PLL3R = 18;
  PeriphClkInit.PLL3.PLL3RGE = RCC_PLLVCIRANGE_0;
  PeriphClkInit.PLL3.PLL3FRACN = 0;
  PeriphClkInit.PLL3.PLL3ClockOut = RCC_PLL3_DIVP|RCC_PLL3_DIVR;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief Power Configuration
  * @retval None
  */
static void SystemPower_Config(void)
{

  /*
   * Switch to SMPS regulator instead of LDO
   */
  if (HAL_PWREx_ConfigSupply(PWR_SMPS_SUPPLY) != HAL_OK)
  {
    Error_Handler();
  }
/* USER CODE BEGIN PWR */
/* USER CODE END PWR */
}

/**
  * @brief DMA2D Initialization Function
  * @param None
  * @retval None
  */
static void MX_DMA2D_Init(void)
{

  /* USER CODE BEGIN DMA2D_Init 0 */

  /* USER CODE END DMA2D_Init 0 */

  /* USER CODE BEGIN DMA2D_Init 1 */

  /* USER CODE END DMA2D_Init 1 */
  hdma2d.Instance = DMA2D;
  hdma2d.Init.Mode = DMA2D_M2M;
  hdma2d.Init.ColorMode = DMA2D_OUTPUT_RGB565;
  hdma2d.Init.OutputOffset = 0;
  hdma2d.Init.BytesSwap = DMA2D_BYTES_REGULAR;
  hdma2d.Init.LineOffsetMode = DMA2D_LOM_PIXELS;
  hdma2d.LayerCfg[1].InputOffset = 0;
  hdma2d.LayerCfg[1].InputColorMode = DMA2D_INPUT_RGB565;
  hdma2d.LayerCfg[1].AlphaMode = DMA2D_NO_MODIF_ALPHA;
  hdma2d.LayerCfg[1].InputAlpha = 0;
  hdma2d.LayerCfg[1].AlphaInverted = DMA2D_REGULAR_ALPHA;
  hdma2d.LayerCfg[1].RedBlueSwap = DMA2D_RB_REGULAR;
  if (HAL_DMA2D_Init(&hdma2d) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_DMA2D_ConfigLayer(&hdma2d, 1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN DMA2D_Init 2 */

  /* USER CODE END DMA2D_Init 2 */

}

/**
  * @brief DSIHOST Initialization Function
  * @param None
  * @retval None
  */
static void MX_DSIHOST_DSI_Init(void)
{

  /* USER CODE BEGIN DSIHOST_Init 0 */

  /* USER CODE END DSIHOST_Init 0 */

  DSI_PLLInitTypeDef PLLInit = {0};
  DSI_HOST_TimeoutTypeDef HostTimeouts = {0};
  DSI_PHY_TimerTypeDef PhyTimings = {0};
  DSI_VidCfgTypeDef VidCfg = {0};

  /* USER CODE BEGIN DSIHOST_Init 1 */

  /* USER CODE END DSIHOST_Init 1 */
  hdsi.Instance = DSI;
  hdsi.Init.AutomaticClockLaneControl = DSI_AUTO_CLK_LANE_CTRL_DISABLE;
  hdsi.Init.TXEscapeCkdiv = 4;
  hdsi.Init.NumberOfLanes = DSI_TWO_DATA_LANES;
  hdsi.Init.PHYFrequencyRange = DSI_DPHY_FRANGE_450MHZ_510MHZ;
  hdsi.Init.PHYLowPowerOffset = PHY_LP_OFFSSET_0_CLKP;
  PLLInit.PLLNDIV = 125;
  PLLInit.PLLIDF = DSI_PLL_IN_DIV2;
  PLLInit.PLLODF = DSI_PLL_OUT_DIV2;
  PLLInit.PLLVCORange = DSI_DPHY_VCO_FRANGE_500MHZ_800MHZ;
  PLLInit.PLLChargePump = DSI_PLL_CHARGE_PUMP_2000HZ_4400HZ;
  PLLInit.PLLTuning = DSI_PLL_LOOP_FILTER_2000HZ_4400HZ;
  if (HAL_DSI_Init(&hdsi, &PLLInit) != HAL_OK)
  {
    Error_Handler();
  }
  HostTimeouts.TimeoutCkdiv = 1;
  HostTimeouts.HighSpeedTransmissionTimeout = 0;
  HostTimeouts.LowPowerReceptionTimeout = 0;
  HostTimeouts.HighSpeedReadTimeout = 0;
  HostTimeouts.LowPowerReadTimeout = 0;
  HostTimeouts.HighSpeedWriteTimeout = 0;
  HostTimeouts.HighSpeedWritePrespMode = DSI_HS_PM_DISABLE;
  HostTimeouts.LowPowerWriteTimeout = 0;
  HostTimeouts.BTATimeout = 0;
  if (HAL_DSI_ConfigHostTimeouts(&hdsi, &HostTimeouts) != HAL_OK)
  {
    Error_Handler();
  }
  PhyTimings.ClockLaneHS2LPTime = 28;
  PhyTimings.ClockLaneLP2HSTime = 36;
  PhyTimings.DataLaneHS2LPTime = 18;
  PhyTimings.DataLaneLP2HSTime = 17;
  PhyTimings.DataLaneMaxReadTime = 0;
  PhyTimings.StopWaitTime = 0;
  if (HAL_DSI_ConfigPhyTimer(&hdsi, &PhyTimings) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_DSI_ConfigFlowControl(&hdsi, DSI_FLOW_CONTROL_BTA) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_DSI_ConfigErrorMonitor(&hdsi, HAL_DSI_ERROR_NONE) != HAL_OK)
  {
    Error_Handler();
  }
  VidCfg.ColorCoding = DSI_RGB888;
  VidCfg.LooselyPacked = DSI_LOOSELY_PACKED_DISABLE;
  VidCfg.Mode = DSI_VID_MODE_BURST;
  VidCfg.PacketSize = 800;
  VidCfg.NumberOfChunks = 0;
  VidCfg.NullPacketSize = 0;
  VidCfg.HSPolarity = DSI_HSYNC_ACTIVE_LOW;
  VidCfg.VSPolarity = DSI_VSYNC_ACTIVE_LOW;
  VidCfg.DEPolarity = DSI_DATA_ENABLE_ACTIVE_HIGH;
  VidCfg.HorizontalSyncActive = 11;
  VidCfg.HorizontalBackPorch = 79;
  VidCfg.HorizontalLine = 1969;
  VidCfg.VerticalSyncActive = 2;
  VidCfg.VerticalBackPorch = 20;
  VidCfg.VerticalFrontPorch = 20;
  VidCfg.VerticalActive = 480;
  VidCfg.LPCommandEnable = DSI_LP_COMMAND_ENABLE;
  VidCfg.LPLargestPacketSize = 28;
  VidCfg.LPVACTLargestPacketSize = 8;
  VidCfg.LPHorizontalFrontPorchEnable = DSI_LP_HFP_ENABLE;
  VidCfg.LPHorizontalBackPorchEnable = DSI_LP_HBP_ENABLE;
  VidCfg.LPVerticalActiveEnable = DSI_LP_VACT_ENABLE;
  VidCfg.LPVerticalFrontPorchEnable = DSI_LP_VFP_ENABLE;
  VidCfg.LPVerticalBackPorchEnable = DSI_LP_VBP_ENABLE;
  VidCfg.LPVerticalSyncActiveEnable = DSI_LP_VSYNC_ENABLE;
  VidCfg.FrameBTAAcknowledgeEnable = DSI_FBTAA_DISABLE;
  if (HAL_DSI_ConfigVideoMode(&hdsi, &VidCfg) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_DSI_SetGenericVCID(&hdsi, 0) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN DSIHOST_Init 2 */
  RCC_PeriphCLKInitTypeDef clk = {0};
  clk.PeriphClockSelection = RCC_PERIPHCLK_DSI;
  clk.DsiClockSelection    = RCC_DSICLKSOURCE_DSIPHY;
  if (HAL_RCCEx_PeriphCLKConfig(&clk) != HAL_OK) Error_Handler();
  /* USER CODE END DSIHOST_Init 2 */

}

/**
  * @brief FDCAN1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_FDCAN1_Init(void)
{

  /* USER CODE BEGIN FDCAN1_Init 0 */

  /* USER CODE END FDCAN1_Init 0 */

  /* USER CODE BEGIN FDCAN1_Init 1 */

  /* USER CODE END FDCAN1_Init 1 */
  hfdcan1.Instance = FDCAN1;
  hfdcan1.Init.ClockDivider = FDCAN_CLOCK_DIV1;
  hfdcan1.Init.FrameFormat = FDCAN_FRAME_CLASSIC;
  hfdcan1.Init.Mode = FDCAN_MODE_NORMAL;
  hfdcan1.Init.AutoRetransmission = DISABLE;
  hfdcan1.Init.TransmitPause = DISABLE;
  hfdcan1.Init.ProtocolException = DISABLE;
  hfdcan1.Init.NominalPrescaler = 20;
  hfdcan1.Init.NominalSyncJumpWidth = 1;
  hfdcan1.Init.NominalTimeSeg1 = 13;
  hfdcan1.Init.NominalTimeSeg2 = 2;
  hfdcan1.Init.DataPrescaler = 1;
  hfdcan1.Init.DataSyncJumpWidth = 1;
  hfdcan1.Init.DataTimeSeg1 = 1;
  hfdcan1.Init.DataTimeSeg2 = 1;
  hfdcan1.Init.StdFiltersNbr = 1;
  hfdcan1.Init.ExtFiltersNbr = 0;
  hfdcan1.Init.TxFifoQueueMode = FDCAN_TX_FIFO_OPERATION;
  if (HAL_FDCAN_Init(&hfdcan1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN FDCAN1_Init 2 */

  /* USER CODE END FDCAN1_Init 2 */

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
  hi2c1.Init.Timing = 0x00F07BFF;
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
  * @brief ICACHE Initialization Function
  * @param None
  * @retval None
  */
static void MX_ICACHE_Init(void)
{

  /* USER CODE BEGIN ICACHE_Init 0 */

  /* USER CODE END ICACHE_Init 0 */

  /* USER CODE BEGIN ICACHE_Init 1 */

  /* USER CODE END ICACHE_Init 1 */

  /** Enable instruction cache in 1-way (direct mapped cache)
  */
  if (HAL_ICACHE_ConfigAssociativityMode(ICACHE_1WAY) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_ICACHE_Enable() != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN ICACHE_Init 2 */

  /* USER CODE END ICACHE_Init 2 */

}

/**
  * @brief JPEG Initialization Function
  * @param None
  * @retval None
  */
static void MX_JPEG_Init(void)
{

  /* USER CODE BEGIN JPEG_Init 0 */

  /* USER CODE END JPEG_Init 0 */

  /* USER CODE BEGIN JPEG_Init 1 */

  /* USER CODE END JPEG_Init 1 */
  hjpeg.Instance = JPEG;
  if (HAL_JPEG_Init(&hjpeg) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN JPEG_Init 2 */

  /* USER CODE END JPEG_Init 2 */

}

/**
  * @brief LTDC Initialization Function
  * @param None
  * @retval None
  */
static void MX_LTDC_Init(void)
{

  /* USER CODE BEGIN LTDC_Init 0 */

  /* USER CODE END LTDC_Init 0 */

  LTDC_LayerCfgTypeDef pLayerCfg = {0};

  /* USER CODE BEGIN LTDC_Init 1 */
  // pLayerCfg.FBStartAdress = (uint32_t)fb;
  /* USER CODE END LTDC_Init 1 */
  hltdc.Instance = LTDC;
  hltdc.Init.HSPolarity = LTDC_HSPOLARITY_AL;
  hltdc.Init.VSPolarity = LTDC_VSPOLARITY_AL;
  hltdc.Init.DEPolarity = LTDC_DEPOLARITY_AL;
  hltdc.Init.PCPolarity = LTDC_PCPOLARITY_IPC;
  hltdc.Init.HorizontalSync = 4;
  hltdc.Init.VerticalSync = 1;
  hltdc.Init.AccumulatedHBP = 39;
  hltdc.Init.AccumulatedVBP = 21;
  hltdc.Init.AccumulatedActiveW = 839;
  hltdc.Init.AccumulatedActiveH = 501;
  hltdc.Init.TotalWidth = 874;
  hltdc.Init.TotalHeigh = 521;
  hltdc.Init.Backcolor.Blue = 255;
  hltdc.Init.Backcolor.Green = 255;
  hltdc.Init.Backcolor.Red = 255;
  if (HAL_LTDC_Init(&hltdc) != HAL_OK)
  {
    Error_Handler();
  }
  pLayerCfg.WindowX0 = 0;
  pLayerCfg.WindowX1 = 800;
  pLayerCfg.WindowY0 = 0;
  pLayerCfg.WindowY1 = 480;
  pLayerCfg.PixelFormat = LTDC_PIXEL_FORMAT_RGB565;
  pLayerCfg.Alpha = 255;
  pLayerCfg.Alpha0 = 255;
  pLayerCfg.BlendingFactor1 = LTDC_BLENDING_FACTOR1_CA;
  pLayerCfg.BlendingFactor2 = LTDC_BLENDING_FACTOR2_CA;
  pLayerCfg.FBStartAdress = (uint32_t)fb;
  pLayerCfg.ImageWidth = 800;
  pLayerCfg.ImageHeight = 480;
  pLayerCfg.Backcolor.Blue = 0;
  pLayerCfg.Backcolor.Green = 0;
  pLayerCfg.Backcolor.Red = 0;
  if (HAL_LTDC_ConfigLayer(&hltdc, &pLayerCfg, 0) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN LTDC_Init 2 */

  /* USER CODE END LTDC_Init 2 */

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
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(CAN_STBY_GPIO_Port, CAN_STBY_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pins : TURN_L_Pin TURN_R_Pin FRONT_SEL_Pin FRONT_EN_Pin
                           BRK_IN_Pin EMERG_Pin */
  GPIO_InitStruct.Pin = TURN_L_Pin|TURN_R_Pin|FRONT_SEL_Pin|FRONT_EN_Pin
                          |BRK_IN_Pin|EMERG_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pin : CAN_STBY_Pin */
  GPIO_InitStruct.Pin = CAN_STBY_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(CAN_STBY_GPIO_Port, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */
void HAL_FDCAN_RxFifo0Callback(FDCAN_HandleTypeDef *hfdcan, uint32_t RxFifo0ITs)
{
  FDCAN_RxHeaderTypeDef header;
  CANMessage_t msg;

  if (RxFifo0ITs & FDCAN_IT_RX_FIFO0_NEW_MESSAGE){
    while (HAL_FDCAN_GetRxFifoFillLevel(hfdcan, FDCAN_RX_FIFO0) > 0){
      if (HAL_FDCAN_GetRxMessage(hfdcan, FDCAN_RX_FIFO0, &header, msg.data) == HAL_OK){
        rx_count++;

        msg.id = header.Identifier;
        msg.dlc = header.DataLength;

        osMessageQueuePut(CANQueueHandle, &msg, 0, 0);
      }else{
        break;
      }
    }
  }
}

void DecodeCAN(CANMessage_t *msg){
  if (msg->id == 0x12) {          // ESC
    state.speed = msg->data[2];
    state.power = (uint32_t)msg->data[0] | ((uint32_t)msg->data[1] << 8);
    last_esc_comm = HAL_GetTick();
  } else if (msg->id == 0x25) {   // Parking sensor
    state.park_dist_mm = (uint32_t)msg->data[0]         | ((uint32_t)msg->data[1] << 8) |
                  ((uint32_t)msg->data[2] << 16) | ((uint32_t)msg->data[3] << 24);

    if(state.park_dist_mm > 2000){
      park_period = 500;
    }else if(park_period < MIN_PARK_DIST_MM){
      park_period = 0;
    }else{
      park_period = map(state.park_dist_mm, MIN_PARK_DIST_MM, 2000, 0, 500);
    }

    last_rlcm_comm = HAL_GetTick();
  } else if (msg->id == 0x10) {   // Gears
    state.gear = msg->data[0];
    last_bcm_comm = HAL_GetTick();
  } else if (msg->id == 0x11) {   // Lights
    state.hdl_state    = msg->data[0];
    state.turn_state   = msg->data[1];
    if(msg->data[2] == 1){
      state.turn_state = HAZARD;
    }
    last_bcm_comm = HAL_GetTick();
  }
}

void HAL_I2C_MemRxCpltCallback(I2C_HandleTypeDef *hi2c)
{
    if (hi2c->Instance == I2C1) {
      uint8_t points = touch.d[0] & 0x0F;
      if (points == 0 || points > 10){ 
        touch.lockbit = false;
        touch.Present = false;
        return;
      }
      if (touch.lockbit){ 
        touch.Present = false;
        return;
      }

      touch.X = FB_WIDTH - (((touch.d[1] & 0x0F) << 8) | touch.d[2]);
      touch.Y = FB_HEIGHT - (((touch.d[3] & 0x0F) << 8) | touch.d[4]);
      touch.lockbit = true;
      touch.Present = true;
    }
}

void HAL_LTDC_ReloadEventCallback(LTDC_HandleTypeDef *hltdc)
{
    if (hltdc->Instance == LTDC)
    {
        draw_buffer_idx = !draw_buffer_idx;

        swap_pending = 0; // Safe to draw the next frame into the new back_buffer_idx
    }
}


// void Cache_Static_Parts(CarState* state){
//   Widget_DrawSpeedometer(620, 320, 0);
//   Widget_DrawVBAT(400, 240, 0);
//   Widget_DrawPowertrainGauge(180, 320, state->type, 0);
//   static_bg_drawn = true;
// }

void DMA2D_Config(void){
    hdma2d.Init.Mode         = DMA2D_M2M;             
    hdma2d.Init.ColorMode    = DMA2D_OUTPUT_RGB565;   
    hdma2d.Init.OutputOffset = 0; 
    
    if (HAL_DMA2D_Init(&hdma2d) != HAL_OK) {
        // Handle Error
    }

    hdma2d.LayerCfg[1].InputOffset    = 0;                   // Source image is contiguous in memory
    hdma2d.LayerCfg[1].InputColorMode = DMA2D_INPUT_RGB565; 
    hdma2d.LayerCfg[1].AlphaMode      = DMA2D_NO_MODIF_ALPHA;
    hdma2d.LayerCfg[1].InputAlpha     = 0xFF; 
    
    if (HAL_DMA2D_ConfigLayer(&hdma2d, 1) != HAL_OK) {
        // Handle Error
    }

}

void DrawIcon_DMA2D(const UG_BMP* bmp, uint16_t x, uint16_t y) {
    uint32_t destAddress = (uint32_t)fb[draw_buffer_idx] + (2 * ((y * FB_WIDTH) + x));
    uint32_t srcAddress  = (uint32_t)bmp->p; 

    uint32_t destOffset = FB_WIDTH - bmp->width;

    hdma2d.Init.OutputOffset = destOffset; 
    
    if (HAL_DMA2D_Init(&hdma2d) != HAL_OK) {
        // Handle Error
    }

    if (HAL_DMA2D_Start(&hdma2d, srcAddress, destAddress, bmp->width, bmp->height) == HAL_OK) {
        HAL_DMA2D_PollForTransfer(&hdma2d, 100); 
    }
}

void RenderDashboard(CarState* state) {
    uint32_t tmr = HAL_GetTick();

    DrawIcon_DMA2D(&static_bg, 0, 0);
    
    Touch_Read();

    Draw_Dynamic_Parts(state);

    if (touch.Present) {
      #ifdef INCLUDE_DEBUG_INFO
        char buf[10];
        sprintf(buf, "%d, %d\0", touch.X, touch.Y);
        UG_SetForecolor(C_WHITE);
        UG_PutString(40, 80, buf);
      #endif
      if(touch.X > 400 && touch.Y > 75 && touch.X < 463 && touch.Y <138){
        state->cruise = !state->cruise;
      }

      if(touch.X > 560 && touch.Y > 75 && touch.X < 623 && touch.Y <138){
        state->eco = !state->eco;
      }

      if(touch.X > 710 && touch.Y > 75 && touch.X < 773 && touch.Y < 138){
        state->wink = !state->wink;
      }
    }

    if(turn_toggle){
      switch (state->turn_state) {
        case DIR_LEFT:
          DrawIcon_DMA2D(&turn_left_icon, 0, 1);
          break;
        case DIR_RIGHT:
          DrawIcon_DMA2D(&turn_right_icon, 672, 1);
          break;
        case HAZARD:
          DrawIcon_DMA2D(&turn_left_icon, 0, 1);
          DrawIcon_DMA2D(&turn_right_icon, 672, 1);
          break;
      }
    }

    if(state->hdl_state == HDL_ON){
      DrawIcon_DMA2D(&daylight_icon, 160, 1);
    }

    DrawIcon_DMA2D(&limiter_icon, 320, 1);

    if(state->gear == GEAR_R && state->park_dist_mm < 2000 && !Check_Error(RLCM_COMM_ERR) && !Check_Error(PARKTRONIC_FAILURE) && park_toggle){
      DrawIcon_DMA2D(&parking_sensor, 400, 1);
    }

    if(state->cruise){
      DrawIcon_DMA2D(&cruise_active, 400, 75);
    }else{
      DrawIcon_DMA2D(&cruise_set, 400, 75);
    }

    if(state->vbat <= 52){
      DrawIcon_DMA2D(&low_batt, 480, 75);
    }

    if(state->eco){
      DrawIcon_DMA2D(&eco_mode, 560, 75);
    }

    switch (state->limp_mode) {
      case LIMP_AUTO:
        DrawIcon_DMA2D(&limp_red, 640, 75);
        break;
      case LIMP_DRV:
        DrawIcon_DMA2D(&limp_yellow, 640, 75);
        break;
    }
    

    if(state->wink){
      DrawIcon_DMA2D(&wink_icon, 710, 75);
    }
    
    Widget_DrawPRND(state, 352, 150);

    #ifdef INCLUDE_DEBUG_INFO
        char tmr_buf[10];
        uint8_t ms = HAL_GetTick() - tmr;
        sprintf(tmr_buf, "%d\0", ms);
        UG_SetForecolor(C_WHITE);
        UG_PutString(40, 95, tmr_buf);
    #endif
    
    Widget_ErrorCodes(state, 30, 75);
  
  #ifdef INCLUDE_DEBUG_INFO
    FDCAN_ProtocolStatusTypeDef ps;
    FDCAN_ErrorCountersTypeDef ec;
    HAL_FDCAN_GetProtocolStatus(&hfdcan1, &ps);
    HAL_FDCAN_GetErrorCounters(&hfdcan1, &ec);
  
    char dbg[80];
    snprintf(dbg, sizeof(dbg), "rx=%lu gear=%u turn=%u errs=%u lec=%lu rec=%lu",
            (unsigned long)rx_count, (unsigned)state->gear,
            (unsigned)state->turn_state, (unsigned)state->error_count,
            (unsigned long)ps.LastErrorCode, (unsigned long)ec.RxErrorCnt);
    UG_SetForecolor(C_WHITE);
    UG_PutString(40, 450, dbg);
  #endif
}

bool Add_Error(uint8_t element)
{
    if (state.error_count >= sizeof(state.errors))
        return false;

    // Prevent duplicates
    for (int i = 0; i < state.error_count; i++)
    {
        if (state.errors[i] == element)
            return false;
    }

    state.errors[state.error_count++] = element;

    return true;
}

bool Check_Error(uint8_t element){
  for (int i = 0; i < state.error_count; i++){
    if (state.errors[i] == element) return true; 
  }
  return false;
}

bool Remove_Error(uint8_t element)
{
    for (int i = 0; i < state.error_count; i++)
    {
        if (state.errors[i] == element)
        {
            // Shift remaining elements left
            for (int j = i; j < state.error_count - 1; j++)
            {
                 state.errors[j] =  state.errors[j + 1];
            }

            state.errors[--state.error_count] = 0;

            return true;
        }
    }

    return false;
}

void StartDefaultTask(void *argument)
{
  /* USER CODE BEGIN StartDefaultTask */
  for (;;)
  {
    if (!swap_pending){
        RenderDashboard(&state);

        HAL_LTDC_SetAddress_NoReload(&hltdc, (uint32_t)fb[draw_buffer_idx], 0);
        
        swap_pending = 1;
        HAL_LTDC_Reload(&hltdc, LTDC_RELOAD_VERTICAL_BLANKING);

        if (state.power < 1000) {
            state.power += 25;
            state.speed += 1;
        } else {
            state.power = 0;
            state.speed = 0;
        }
    }else{
      osDelay(1);
    }
  }
  /* USER CODE END StartDefaultTask */
}

void StartScreenTask(void *argument){
  for (;;){
    osDelay(50);
    if(HAL_GetTick() > 1000){
      // if(HAL_GetTick() - last_esc_comm >= 150)
      //     Add_Error(ESC_COMM_ERR);
      // else
      //     Remove_Error(ESC_COMM_ERR);

      if(HAL_GetTick() - last_flcm_comm >= 150)
          Add_Error(FLCM_COMM_ERR);
      else
          Remove_Error(FLCM_COMM_ERR);

      if(HAL_GetTick() - last_rlcm_comm >= 150)
          Add_Error(RLCM_COMM_ERR);
      else
          Remove_Error(RLCM_COMM_ERR);

      if(HAL_GetTick() - last_psu_comm >= 150)
          Add_Error(PSU_COMM_ERR);
      else
          Remove_Error(PSU_COMM_ERR);

      if (HAL_GetTick() - last_bcm_comm >= 150)
          Add_Error(BCM_COMM_ERR); 
      else
          Remove_Error(BCM_COMM_ERR);

      state.limp_mode = LIMP_OFF;

      for (int i = 0; i < state.error_count; i++) {
          if ((state.errors[i] & 0x0F) == 0x01) {
              state.limp_mode = LIMP_AUTO;
              break;
          }
      }
    }
  }
}

void TurnToggleTask(void *argument){
  for(;;){
    turn_toggle = !turn_toggle;
    osDelay(667);
  }
}

void PollForDTC(void *argument){
  for(;;){
    if (HAL_FDCAN_GetTxFifoFreeLevel(&hfdcan1) > 1) {
      CAN_RequestErrors();
    }
    osDelay(1500);
  }
}

void StartDecodeTask(void *argument){
  CANMessage_t msg;

  for (;;){
    if (osMessageQueueGet(CANQueueHandle, &msg, NULL, osWaitForever) == osOK){
      DecodeCAN(&msg);
    }
  }
}

void CANStartTask(void *argument){
  if(HAL_FDCAN_ActivateNotification(&hfdcan1, FDCAN_IT_RX_FIFO0_NEW_MESSAGE, 0) != HAL_OK)
    Error_Handler();
  osThreadExit();
}
/* USER CODE END 4 */

/**
  * @brief  Period elapsed callback in non blocking mode
  * @note   This function is called  when TIM6 interrupt took place, inside
  * HAL_TIM_IRQHandler(). It makes a direct call to HAL_IncTick() to increment
  * a global variable "uwTick" used as application time base.
  * @param  htim : TIM handle
  * @retval None
  */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  /* USER CODE BEGIN Callback 0 */

  /* USER CODE END Callback 0 */
  if (htim->Instance == TIM6)
  {
    HAL_IncTick();
  }
  /* USER CODE BEGIN Callback 1 */

  /* USER CODE END Callback 1 */
}

/**
  * @brief  This function is executed in case of error occurrence.
  * @param None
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
