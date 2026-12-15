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

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <string.h>
#include <stdbool.h>
#include <stdio.h>
#include "ugui.h"
#include "math.h"
#include "bitmaps.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
/* Powertrain Types */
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
    UG_S16 temp;          // Motor or Coolant temperature
    char gear;            // 'P', 'R', 'N', 'D'
    UG_U16 warnings;      // Bitmask for indicators
} CarState;
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define RPI_DISP_I2C_ADDR  (0x45 << 1) // 0x8A
#define RPI_REG_POWER      0x04
#define RPI_REG_BACKLIGHT  0x86


#define FB_WIDTH   800
#define FB_HEIGHT  480

// #define BG_COLOR       0x000000  // black
// #define PANEL_COLOR    0x102050  // dark blue-gray
// #define BORDER_COLOR   0x183060  // slightly brighter border

// #define GREEN_COLOR    0x00FF00  // neon green
// #define CYAN_COLOR     0x00FFFF  // cyan
// #define YELLOW_COLOR   0xFFFF00  // yellow
// #define PURPLE_COLOR   0xCC00FF  // purple/magenta

// #define GRAY_COLOR     0x7B7D7B  // medium gray
// #define DARK_GRAY      0x394139  // dark gray

/* Color definitions for RGB888 */
// #define C_BLACK   0x000000
// #define C_WHITE   0xFFFFFF
// #define C_RED     0xFF0000
// #define C_GREEN   0x00FF00
// #define C_BLUE    0x0000FF
// // #define C_GRAY    0x222222
// #define C_YELLOW  0xFFFF00
// #define C_ORANGE  0xFF8800

/* Warning Bitmasks */
#define WARN_CHECK_ENGINE 0x01
#define WARN_BATTERY      0x02
#define WARN_ABS          0x04
#define WARN_OIL          0x08

#define PI 3.14159265f
#define DEG2RAD (PI / 180.0f)
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

DMA2D_HandleTypeDef hdma2d;

DSI_HandleTypeDef hdsi;

FDCAN_HandleTypeDef hfdcan1;

I2C_HandleTypeDef hi2c1;

LTDC_HandleTypeDef hltdc;

/* USER CODE BEGIN PV */
/* Replace your current fb declaration with this: */
__attribute__((section(".framebuffer"), aligned(64)))
uint16_t fb[2][FB_HEIGHT * FB_WIDTH]; 

uint16_t static_bg_buffer[FB_WIDTH*FB_HEIGHT]; // Buffer for static background elements
bool static_bg_drawn = false;

uint8_t draw_buffer_idx = 0; // Used for double buffering

UG_GUI gui;


UG_BMP eng_temp_icon = {
    .p = (void*)eng_temp_38x38, // Pointer to the pixel array
    .width = 38,                    // Image width in pixels
    .height = 38,                   // Image height in pixels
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

UG_BMP drl_icon = {
    .p = (void*)drl_icon_128x64, // Pointer to the pixel array
    .width = 128,                   // Image width in pixels
    .height = 64,                   // Image height in pixels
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

uint32_t last_can_rx_time;

uint8_t can_getdata_tmpl[8] = {0x02, 0x01, 0x0D, 0x0C, 0x05, 0x55, 0x55, 0x55};
uint8_t can_geterr_tmpl[8] = {0x03, 0x01, 0x55, 0x55, 0x55, 0x55, 0x55, 0x55};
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
/* USER CODE BEGIN PFP */
void Dashboard_Draw(void);
void RenderDashboard(CarState* state);
void Cache_Static_Parts(CarState* state);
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
  HAL_Delay(2000);
  // __HAL_RCC_DSI_FORCE_RESET();
  // HAL_Delay(10);
  // __HAL_RCC_DSI_RELEASE_RESET();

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
  /* USER CODE BEGIN 2 */
  UG_Init(&gui, FB_SetPixel, FB_WIDTH, FB_HEIGHT);

  if(SetPanelConfig() != 0){
    Error_Handler();
  }

  if (HAL_FDCAN_Start(&hfdcan1) != HAL_OK) {
    Error_Handler();
  }
  // Address & Identifier
  TxHeader.Identifier = 0x7DF;              // OBD-II Broadcast Request ID
  TxHeader.IdType = FDCAN_STANDARD_ID;      // 11-bit Standard ID (use FDCAN_EXTENDED_ID for 29-bit)
  TxHeader.TxFrameType = FDCAN_DATA_FRAME;  // Transmit Data Frame
  TxHeader.DataLength = FDCAN_DLC_BYTES_8;  // 8 Bytes payload

  // Bitrate & Mode Configuration
  TxHeader.FDFormat = FDCAN_CLASSIC_CAN;    // Set to FDCAN_FD_CAN if using CAN FD
  TxHeader.BitRateSwitch = FDCAN_BRS_OFF;   // Turn OFF bitrate switching for standard OBD-II
  TxHeader.ErrorStateIndicator = FDCAN_ESI_ACTIVE;
  TxHeader.TxEventFifoControl = FDCAN_NO_TX_EVENTS;
  TxHeader.MessageMarker = 0; 

  CarState state = {
    .type = CAR_TYPE_EV,
    .speed = 120,
    .rpm_power = 80,
    .energy_level = 75,
    .range = 250,
    .temp = 35,
    .gear = 'D',
    .warnings = WARN_CHECK_ENGINE | WARN_BATTERY
  };

  Cache_Static_Parts(&state);
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    // Dashboard_Draw();
    static uint32_t screen_update_tmr = 0;
    if(HAL_GetTick() - screen_update_tmr >= 33){
      screen_update_tmr = HAL_GetTick();
      RenderDashboard(&state);

      // Swap the FB
      HAL_LTDC_SetAddress(&hltdc, (uint32_t)fb[draw_buffer_idx], 0);
      draw_buffer_idx = !draw_buffer_idx;


      // HAL_GPIO_TogglePin(CAN_STBY_GPIO_Port, CAN_STBY_Pin);
      if(state.rpm_power < 1000){
          state.rpm_power += 25;
          state.speed += 1;
      } else {
          state.rpm_power = 0;
          state.speed = 0;
      }


      if (HAL_FDCAN_GetTxFifoFreeLevel(&hfdcan1) > 1) {
        if (HAL_FDCAN_AddMessageToTxFifoQ(&hfdcan1, &TxHeader, can_getdata_tmpl) != HAL_OK) {
            Error_Handler();
        }
        if (HAL_FDCAN_AddMessageToTxFifoQ(&hfdcan1, &TxHeader, can_geterr_tmpl) != HAL_OK) {
            Error_Handler();
        }
      }
    }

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
  hfdcan1.Init.StdFiltersNbr = 0;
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
  hi2c1.Init.Timing = 0x30909DEC;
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
void HAL_FDCAN_RxFifo0MsgPendingCallback(FDCAN_HandleTypeDef *hcan)
{
  if (HAL_FDCAN_GetRxMessage(hcan, FDCAN_RX_FIFO0, &RxHeader, RxData) != HAL_OK){
    Error_Handler();
  }
  if(RxHeader.Identifier == 0x7E8){
    if(RxData[1] == 0x41){
      switch(RxData[2]){
        case 0x0C: // RPM
          float RPM = (RxData[3] << 8 | RxData[4]) / 4.0f;
          break;
        case 0x0D: // Speed
          uint8_t speed = RxData[3];
          break;
        case 0x05: // Coolant Temp
          int8_t temp = RxData[3] - 40;
          break;
      }
    }else if(RxData[1] == 0x43){
      if(RxData[0] > 0x02){
        uint16_t warnings[8];
        for(uint8_t i = 2; i < RxData[0]; i+=2){
          warnings[i/2] = (RxData[i] << 8) | RxData[i+1];
        }
      }
    }
  last_can_rx_time = HAL_GetTick();
  }
}

/* ========================================================= */
/* MAIN UI                                                   */
/* ========================================================= */

void Widget_DrawPowertrainGauge(UG_S16 cx, UG_S16 cy, CarType type, UG_S16 value) {
    UG_S16 maxValue = (type == CAR_TYPE_GAS) ? 8000 : 1000;
    UG_S16 tickStep = (type == CAR_TYPE_GAS) ? 500 : 50; 
    float startAngle = 150.0f;
    float sweepAngle = 240.0f; 
  if(!static_bg_drawn){
    // 2. Draw the Gauge Background
    UG_FillCircle(cx, cy, 140, C_GRAY);
    UG_DrawCircle(cx, cy, 140, C_WHITE);
    UG_FillCircle(cx, cy, 130, C_BLACK);

    // 4. Draw the Scale (Ticks)
    for (UG_S16 i = 0; i <= maxValue; i += tickStep) {
        float percent = (float)i / maxValue;
        float angleDeg = startAngle + (percent * sweepAngle);
        float angleRad = angleDeg * DEG2RAD;

         bool isMajorTick = (i % (tickStep * 2) == 0);
        
        // Define inner and outer radius of the tick marks
        UG_S16 innerRad = isMajorTick ? 110 : 118; // Longer ticks for major intervals
        UG_S16 outerRad = 125;
        
        // Color code the redline limits
        UG_COLOR tickColor = C_WHITE;
        if (type == CAR_TYPE_GAS && i >= 6500) tickColor = C_RED;      // Gas Redline
        if (type == CAR_TYPE_EV && i >= 760) tickColor = C_ORANGE;     // EV High Power
        
        // Calculate X/Y coordinates for the line
        UG_S16 x1 = cx + (UG_S16)(innerRad * cos(angleRad));
        UG_S16 y1 = cy + (UG_S16)(innerRad * sin(angleRad));
        UG_S16 x2 = cx + (UG_S16)(outerRad * cos(angleRad));
        UG_S16 y2 = cy + (UG_S16)(outerRad * sin(angleRad));
        
        UG_DrawLine(x1, y1, x2, y2, tickColor);

         if (isMajorTick) {
            // 1. Convert the integer value to a string
            char labelBuf[8];
            snprintf(labelBuf, sizeof(labelBuf), "%d", i); 
            
            // 2. Define a radius for the text (closer to the center than the ticks)
            UG_S16 textRad = 95; 
            
            // 3. Calculate the center anchor point for the text
            UG_S16 text_x = cx + (UG_S16)(textRad * cos(angleRad));
            UG_S16 text_y = cy + (UG_S16)(textRad * sin(angleRad));
            
            // 4. Offset the coordinates so the text is centered on the anchor point.
            // Note: Adjust font_width and font_height to match your active uGUI font!
            UG_FontSelect(&FONT_8X12);
            UG_S16 font_width = 8;   // e.g., for FONT_8X16
            UG_S16 font_height = 12; // e.g., for FONT_8X16
            UG_S16 str_len = strlen(labelBuf);
            
            text_x -= (str_len * font_width) / 2;
            text_y -= (font_height / 2);
            
            // 5. Set colors and draw
            UG_SetForecolor(tickColor); 
            // UG_SetBackcolor(C_BLACK); // Make sure your background matches the dashboard
            
            UG_PutString(text_x, text_y, labelBuf);
        }
    }
  }else{
    // 5. Draw the Pointer (Needle)
    // Clamp the value so the needle doesn't break past the gauge scale
    UG_S16 clampedValue = (value > maxValue) ? maxValue : value;
    if (clampedValue < 0) clampedValue = 0;

    float valPercent = (float)clampedValue / maxValue;
    float needleAngleDeg = startAngle + (valPercent * sweepAngle);
    float needleRad = needleAngleDeg * DEG2RAD;
    
    UG_S16 needleLength = 110;
    UG_S16 nx = cx + (UG_S16)(needleLength * cos(needleRad));
    UG_S16 ny = cy + (UG_S16)(needleLength * sin(needleRad));
    
    // Draw the main needle line
    UG_COLOR needleColor  = (type == CAR_TYPE_GAS) ? C_ORANGE : C_RED;
    UG_DrawNeedle(cx, cy, nx, ny, 8, needleColor); // Needle width of 5 pixels 
    
    // Draw the center needle cap to anchor the line
    UG_FillCircle(cx, cy, 12, C_RED);
    UG_DrawCircle(cx, cy, 12, C_WHITE);
    UG_FillCircle(cx, cy, 4, C_BLACK);

    // 6. Draw Digital Value & Labels Below Center
    char valStr[16];
    sprintf(valStr, "%d", value);
    
    UG_FontSelect(&FONT_22X36);
    UG_SetForecolor(C_WHITE);
    UG_SetBackcolor(C_BLACK);
    
    // Shift digital readout down so it isn't covered by the needle cap
    UG_PutString(cx - 30, cy + 40, valStr); 
    
    UG_FontSelect(&FONT_12X16);
    if (type == CAR_TYPE_GAS) {
        UG_SetForecolor(C_ORANGE);
        UG_PutString(cx - 15, cy + 85, "RPM");
    } else {
        UG_SetForecolor(C_GREEN);
        UG_PutString(cx - 10, cy + 85, "W");
    }
  }
}

void Widget_DrawSpeedometer(UG_S16 cx, UG_S16 cy, UG_S16 value) {
    UG_S16 maxValue = 40;
    UG_S16 tickStep = 2; 
    float startAngle = 150.0f;
    float sweepAngle = 240.0f; 
  if(!static_bg_drawn){
    // 1. Establish Maximums and Tick Increments

    
    // 2. Draw the Gauge Background
    UG_FillCircle(cx, cy, 140, C_GRAY);
    UG_DrawCircle(cx, cy, 140, C_WHITE);
    UG_FillCircle(cx, cy, 130, C_BLACK);

    // 3. Define the Gauge Sweep Angles
    // Note: In screen coordinates, Y increases downwards. 
    // 0 deg = 3 o'clock, 90 deg = 6 o'clock.
    // We sweep from 150 degrees (bottom-left) to 390 degrees (bottom-right).


    // 4. Draw the Scale (Ticks)
    for (UG_S16 i = 0; i <= maxValue; i += tickStep) {
        float percent = (float)i / maxValue;
        float angleDeg = startAngle + (percent * sweepAngle);
        float angleRad = angleDeg * DEG2RAD;

        // Check if this is a major tick interval
        bool isMajorTick = (i % (tickStep * 2) == 0);
        
        // Define inner and outer radius of the tick marks
        UG_S16 innerRad = isMajorTick ? 110 : 118; // Longer ticks for major intervals
        UG_S16 outerRad = 125;
        
        // Color code the redline limits
        UG_COLOR tickColor = C_WHITE;
        if (i >= 35) tickColor = C_RED;      // Gas Redline
        
        // Calculate X/Y coordinates for the line
        UG_S16 x1 = cx + (UG_S16)(innerRad * cos(angleRad));
        UG_S16 y1 = cy + (UG_S16)(innerRad * sin(angleRad));
        UG_S16 x2 = cx + (UG_S16)(outerRad * cos(angleRad));
        UG_S16 y2 = cy + (UG_S16)(outerRad * sin(angleRad));
        
        UG_DrawLine(x1, y1, x2, y2, tickColor);

         if (isMajorTick) {
            // 1. Convert the integer value to a string
            char labelBuf[8];
            snprintf(labelBuf, sizeof(labelBuf), "%d", i); 
            
            // 2. Define a radius for the text (closer to the center than the ticks)
            UG_S16 textRad = 95; 
            
            // 3. Calculate the center anchor point for the text
            UG_S16 text_x = cx + (UG_S16)(textRad * cos(angleRad));
            UG_S16 text_y = cy + (UG_S16)(textRad * sin(angleRad));
            
            // 4. Offset the coordinates so the text is centered on the anchor point.
            // Note: Adjust font_width and font_height to match your active uGUI font!
            UG_FontSelect(&FONT_12X20);
            UG_S16 font_width = 12;   // e.g., for FONT_12X20
            UG_S16 font_height = 20; // e.g., for FONT_12X20
            UG_S16 str_len = strlen(labelBuf);
            
            text_x -= (str_len * font_width) / 2;
            text_y -= (font_height / 2);
            
            // 5. Set colors and draw
            UG_SetForecolor(tickColor); 
            // UG_SetBackcolor(C_BLACK); // Make sure your background matches the dashboard
            
            UG_PutString(text_x, text_y, labelBuf);
        }
    }
  }else{    // 5. Draw the Pointer (Needle)
    // Clamp the value so the needle doesn't break past the gauge scale
    UG_S16 clampedValue = (value > maxValue) ? maxValue : value;
    if (clampedValue < 0) clampedValue = 0;

    float valPercent = (float)clampedValue / maxValue;
    float needleAngleDeg = startAngle + (valPercent * sweepAngle);
    float needleRad = needleAngleDeg * DEG2RAD;
    
    UG_S16 needleLength = 110;
    UG_S16 nx = cx + (UG_S16)(needleLength * cos(needleRad));
    UG_S16 ny = cy + (UG_S16)(needleLength * sin(needleRad));
    
    // Draw the main needle line
    UG_DrawNeedle(cx, cy, nx, ny, 8, C_ORANGE); // Needle width of 5 pixels 
    
    // Draw the center needle cap to anchor the line
    UG_FillCircle(cx, cy, 12, C_RED);
    UG_DrawCircle(cx, cy, 12, C_WHITE);
    UG_FillCircle(cx, cy, 4, C_BLACK);

    // 6. Draw Digital Value & Labels Below Center
    char valStr[16];
    sprintf(valStr, "%d", value);
    
    UG_FontSelect(&FONT_22X36);
    UG_SetForecolor(C_WHITE);
    UG_SetBackcolor(C_BLACK);
    
    // Shift digital readout down so it isn't covered by the needle cap
    UG_PutString(cx - 30, cy + 40, valStr); 
    
    UG_FontSelect(&FONT_12X16);
    UG_SetForecolor(C_ORANGE);
    UG_PutString(cx - 15, cy + 85, "km/h");
  }
}

void Widget_DrawEngineTemp(UG_S16 cx, UG_S16 cy, UG_S16 value) {
    // 1. Establish Maximums and Tick Increments
    UG_S16 maxValue = 120;
    UG_S16 tickStep = 20; 

    float startAngle = 210.0f;
    float sweepAngle = 120.0f; 
    if(!static_bg_drawn){

    
    // 2. Draw the Gauge Background
    UG_FillCircle(cx, cy, 70, C_GRAY);
    UG_DrawCircle(cx, cy, 70, C_WHITE);
    UG_FillCircle(cx, cy, 65, C_BLACK);

    // 4. Draw the Scale (Ticks)
    for (UG_S16 i = 0; i <= maxValue; i += tickStep) {
        float percent = (float)i / maxValue;
        float angleDeg = startAngle + (percent * sweepAngle);
        float angleRad = angleDeg * DEG2RAD;
        
        // Check if this is a major tick interval
        bool isMajorTick = (i % (tickStep * 2) == 0);
        
        // Define inner and outer radius of the tick marks
        UG_S16 innerRad = isMajorTick ? 55 : 59; // Longer ticks for major intervals
        UG_S16 outerRad = 62;
        
        // Color code the redline limits
        UG_COLOR tickColor = C_WHITE;
        if (i >= 100) tickColor = C_RED;      // Gas Redline
        
        // Calculate X/Y coordinates for the line
        UG_S16 x1 = cx + (UG_S16)(innerRad * cos(angleRad));
        UG_S16 y1 = cy + (UG_S16)(innerRad * sin(angleRad));
        UG_S16 x2 = cx + (UG_S16)(outerRad * cos(angleRad));
        UG_S16 y2 = cy + (UG_S16)(outerRad * sin(angleRad));
        
        UG_DrawLine(x1, y1, x2, y2, tickColor);
        
        // --- ADD LABELS ON MAJOR TICKS ---
        if (isMajorTick) {
            // 1. Convert the integer value to a string
            char labelBuf[8];
            snprintf(labelBuf, sizeof(labelBuf), "%d", i); 
            
            // 2. Define a radius for the text (closer to the center than the ticks)
            UG_S16 textRad = 40; 
            
            // 3. Calculate the center anchor point for the text
            UG_S16 text_x = cx + (UG_S16)(textRad * cos(angleRad));
            UG_S16 text_y = cy + (UG_S16)(textRad * sin(angleRad));
            
            // 4. Offset the coordinates so the text is centered on the anchor point.
            // Note: Adjust font_width and font_height to match your active uGUI font!
            UG_FontSelect(&FONT_8X12);
            UG_S16 font_width = 8;   // e.g., for FONT_8X12
            UG_S16 font_height = 12; // e.g., for FONT_8X12
            UG_S16 str_len = strlen(labelBuf);
            
            text_x -= (str_len * font_width) / 2;
            text_y -= (font_height / 2);
            
            // 5. Set colors and draw
            UG_SetForecolor(tickColor); 
            // UG_SetBackcolor(C_BLACK); // Make sure your background matches the dashboard
            
            UG_PutString(text_x, text_y, labelBuf);
        }
    }
    UG_DrawBMP(cx+5, cy+5, &eng_temp_icon);
  }else{
    // 5. Draw the Pointer (Needle)
    // Clamp the value so the needle doesn't break past the gauge scale
    UG_S16 clampedValue = (value > maxValue) ? maxValue : value;
    if (clampedValue < 0) clampedValue = 0;

    float valPercent = (float)clampedValue / maxValue;
    float needleAngleDeg = startAngle + (valPercent * sweepAngle);
    float needleRad = needleAngleDeg * DEG2RAD;
    
    UG_S16 needleLength = 55;
    UG_S16 nx = cx + (UG_S16)(needleLength * cos(needleRad));
    UG_S16 ny = cy + (UG_S16)(needleLength * sin(needleRad));
    
    // Draw the main needle line
    UG_DrawNeedle(cx, cy, nx, ny, 4, C_ORANGE); // Needle width of 5 pixels 
    
    // Draw the center needle cap to anchor the line
    UG_FillCircle(cx, cy, 6, C_RED);
    UG_DrawCircle(cx, cy, 6, C_WHITE);
    UG_FillCircle(cx, cy, 2, C_BLACK);
  }
}

void Cache_Static_Parts(CarState* state){
  Widget_DrawSpeedometer(620, 320, 0);
  Widget_DrawEngineTemp(400, 240, 0);
  Widget_DrawPowertrainGauge(180, 320, state->type, 0);
  static_bg_drawn = true;
}

void DrawIcon_DMA2D(const UG_BMP* bmp, uint16_t x, uint16_t y) {
    uint32_t destAddress = (uint32_t)fb[draw_buffer_idx] + (2 * ((y * FB_WIDTH) + x));
    uint32_t srcAddress  = (uint32_t)bmp->p; 

    uint32_t destOffset = FB_WIDTH - bmp->width;

    hdma2d.Init.Mode         = DMA2D_M2M;             
    hdma2d.Init.ColorMode    = DMA2D_OUTPUT_RGB565;   
    hdma2d.Init.OutputOffset = destOffset; 
    
    if (HAL_DMA2D_Init(&hdma2d) != HAL_OK) {
        // Handle Error
    }

    // 4. Configure the source image layer (RGB565)
    hdma2d.LayerCfg[1].InputOffset    = 0;                   // Source image is contiguous in memory
    hdma2d.LayerCfg[1].InputColorMode = DMA2D_INPUT_RGB565; 
    hdma2d.LayerCfg[1].AlphaMode      = DMA2D_NO_MODIF_ALPHA;
    hdma2d.LayerCfg[1].InputAlpha     = 0xFF; 
    
    if (HAL_DMA2D_ConfigLayer(&hdma2d, 1) != HAL_OK) {
        // Handle Error
    }

    // SCB_CleanInvalidateDCache_by_Addr((uint32_t*)Framebuffer_Active, (SCREEN_WIDTH * 480 * 2));

    // 6. Start the hardware transfer
    if (HAL_DMA2D_Start(&hdma2d, srcAddress, destAddress, bmp->width, bmp->height) == HAL_OK) {
        HAL_DMA2D_PollForTransfer(&hdma2d, 100); 
    }
}

void RenderDashboard(CarState* state) {
    DrawIcon_DMA2D(&static_bg, 0, 0);
      
    Widget_DrawSpeedometer(620, 320, state->speed);
    Widget_DrawEngineTemp(400, 240, 90);
    Widget_DrawPowertrainGauge(180, 320, state->type, state->rpm_power);
    
    // UG_DrawBMP(0, 0, &turn_left_icon);
    DrawIcon_DMA2D(&turn_left_icon, 0, 0);
    DrawIcon_DMA2D(&turn_right_icon, 672, 0);
    DrawIcon_DMA2D(&hazard_icon, 450, 0);
    DrawIcon_DMA2D(&daylight_icon, 140, 0);
    DrawIcon_DMA2D(&drl_icon, 220, 0);
    DrawIcon_DMA2D(&parking_icon, 360, 0);
    DrawIcon_DMA2D(&antistall_icon, 520, 0);
    // Force display update
    // UG_Update();
}
/* USER CODE END 4 */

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
