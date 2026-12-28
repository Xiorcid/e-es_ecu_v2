#include "graphics.h"
#include "main.h"
#include "stdbool.h"
#include "stdint.h"

#include "park_frames.h"

extern JPEG_HandleTypeDef hjpeg;

#define JPEG_WIDTH      240
#define JPEG_HEIGHT     240
#define LCD_STRIDE      800
#define JPEG_BUF_SIZE   (240 * 240 * 3 / 2)

#define BG_COLOR 0x0841

extern uint8_t draw_buffer_idx;
extern uint16_t fb[2][800 * 480]; 

static uint8_t ycbcr[86400] __attribute__((aligned(4)));

static DMA2D_HandleTypeDef hdma2d_jpeg = { .Instance = DMA2D };

HAL_StatusTypeDef show_frame(int frame, uint32_t x, uint32_t y)
{
    HAL_StatusTypeDef st;

    st = HAL_JPEG_Decode(&hjpeg, (uint8_t *)park_jpg[frame],
                         park_jpg_len[frame], ycbcr, sizeof(ycbcr), 1000);
    if (st != HAL_OK) return st;

    // let any transfer of yours finish first
    uint32_t t0 = HAL_GetTick();
    while (DMA2D->CR & DMA2D_CR_START) {
        if (HAL_GetTick() - t0 > 100) return HAL_TIMEOUT;
    }

    // save your setup
    uint32_t cr      = DMA2D->CR;
    uint32_t opfccr  = DMA2D->OPFCCR;
    uint32_t oor     = DMA2D->OOR;
    uint32_t fgpfccr = DMA2D->FGPFCCR;
    uint32_t fgor    = DMA2D->FGOR;

    // no interrupts from our polled transfer
    CLEAR_BIT(DMA2D->CR, DMA2D_CR_TCIE | DMA2D_CR_TEIE | DMA2D_CR_CEIE);

    hdma2d_jpeg.Init.Mode         = DMA2D_M2M_PFC;
    hdma2d_jpeg.Init.ColorMode    = DMA2D_OUTPUT_RGB565;
    hdma2d_jpeg.Init.OutputOffset = LCD_STRIDE - PARK_W;

    hdma2d_jpeg.LayerCfg[1].InputColorMode    = DMA2D_INPUT_YCBCR;
    hdma2d_jpeg.LayerCfg[1].ChromaSubSampling = DMA2D_CSS_420;
    hdma2d_jpeg.LayerCfg[1].InputOffset       = 0;
    hdma2d_jpeg.LayerCfg[1].AlphaMode         = DMA2D_REPLACE_ALPHA;
    hdma2d_jpeg.LayerCfg[1].InputAlpha        = 0xFF;

    UG_FillRoundFrame(x-20, y-20, x+260, y+260, 8, BG_COLOR);

    st = HAL_DMA2D_Init(&hdma2d_jpeg);
    if (st == HAL_OK) st = HAL_DMA2D_ConfigLayer(&hdma2d_jpeg, 1);
    uint32_t destAddress = (uint32_t)fb[draw_buffer_idx] + (2 * ((y * 800) + x));
    // (uint32_t)&fb[draw_buffer_idx][y * LCD_STRIDE + x]
    if (st == HAL_OK) st = HAL_DMA2D_Start(&hdma2d_jpeg, (uint32_t)ycbcr, destAddress, PARK_W, PARK_H);
    if (st == HAL_OK) st = HAL_DMA2D_PollForTransfer(&hdma2d_jpeg, 100);

    // restore your setup, also after an error
    DMA2D->OPFCCR  = opfccr;
    DMA2D->OOR     = oor;
    DMA2D->FGPFCCR = fgpfccr;
    DMA2D->FGOR    = fgor;
    DMA2D->CR      = cr & ~DMA2D_CR_START;

    return st;
}

/* ========================================================= */
/* MAIN UI                                                   */
/* ========================================================= */

void Widget_DrawPowertrainGauge(UG_S16 cx, UG_S16 cy, UG_S16 value) {
    UG_S16 maxValue = 1000;
    UG_S16 tickStep = 50; 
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
        if (i >= 760) tickColor = C_ORANGE;     // EV High Power
        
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
    UG_COLOR needleColor  = C_RED;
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
    UG_SetForecolor(C_GREEN);
    UG_PutString(cx - 10, cy + 85, "W");
    
  }
}

void Widget_DrawSpeedometer(UG_S16 cx, UG_S16 cy, CarState* state) {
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
    bool is_cruise_set = true;
    UG_S16 cruise_value = state->cruise_speed;
    if(is_cruise_set){

        UG_S16 clampedValue = (cruise_value > maxValue) ? maxValue : cruise_value;
        if (clampedValue < 0) clampedValue = 0;

        float valPercent = (float)clampedValue / maxValue;
        float needleAngleDeg = startAngle + (valPercent * sweepAngle);
        float needleRad = needleAngleDeg * DEG2RAD;
        
        UG_S16 needleLength = 80;
        UG_S16 nx = cx + (UG_S16)(needleLength * cos(needleRad));
        UG_S16 ny = cy + (UG_S16)(needleLength * sin(needleRad));
        
        // Draw the main needle line
        UG_DrawNeedle(cx, cy, nx, ny, 8, C_PALE_GREEN); // Needle width of 5 pixels 
    }

    // Clamp the value so the needle doesn't break past the gauge scale
    UG_S16 clampedValue = (state->speed > maxValue) ? maxValue : state->speed;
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
    sprintf(valStr, "%d", state->speed);
    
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

void Widget_DrawVBAT(UG_S16 cx, UG_S16 cy, UG_S16 value) {
    // 1. Establish Maximums and Tick Increments
    UG_S16 maxValue = 65;
    UG_S16 tickStep = 10; 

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
        if (i <= 48) tickColor = C_RED;      // Gas Redline
        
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
    // UG_DrawBMP(cx+5, cy+5, &eng_temp_icon);
    UG_FontSelect(&FONT_22X36);
    UG_PutString(cx+15, cy+15, "V\0");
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
  Widget_DrawVBAT(400, 400, 0);
  Widget_DrawPowertrainGauge(180, 320, 0);
  static_bg_drawn = true;
}

void Draw_Dynamic_Parts(CarState* state){
  Widget_DrawSpeedometer(620, 320, state);
  Widget_DrawVBAT(400, 400, state->vbat);
  if(state->gear != GEAR_R){
    Widget_DrawPowertrainGauge(180, 320, state->power);
  }else{
    show_frame(park_frame_for_cm(state->park_dist_mm), 60, 200);
  }
}

void Widget_DrawPRND(CarState* state, UG_S16 x, UG_S16 y) {
    UG_SetForecolor(C_WHITE);
    UG_SetBackcolor(C_BLACK);

    UG_FontSelect(&FONT_32X53);

    // DrawIcon_DMA2D(&shift_icon, x+40, y+10);

    switch (state->gear)
    {
    case GEAR_P:
        UG_SetForecolor(C_RED);
        UG_PutString(x+64, y, "P\0");
        UG_SetForecolor(C_WHITE);
        UG_PutString(x, y, "R\0");
        UG_PutString(x, y+60, "N\0");
        UG_PutString(x, y+120, "D\0");
        break;

    case GEAR_R:
        UG_PutString(x+64, y, "P\0");
        UG_SetForecolor(C_GREEN);
        UG_PutString(x, y, "R\0");
        UG_SetForecolor(C_WHITE);
        UG_PutString(x, y+60, "N\0");
        UG_PutString(x, y+120, "D\0");
        break;

    case GEAR_N:
        UG_PutString(x+64, y, "P\0");
        UG_PutString(x, y, "R\0");
        UG_SetForecolor(C_YELLOW);
        UG_PutString(x, y+60, "N\0");
        UG_SetForecolor(C_WHITE);
        UG_PutString(x, y+120, "D\0");
        break;

    case GEAR_D:
        UG_PutString(x+64, y, "P\0");
        UG_PutString(x, y, "R\0");
        UG_PutString(x, y+60, "N\0");
        UG_SetForecolor(C_GREEN);
        UG_PutString(x, y+120, "D\0");
        UG_SetForecolor(C_WHITE);
        break;
    
    default:
        break;
    }
}
extern const char *BCM_Errors_Explained[];
extern const char *FLCM_Errors_Explained[];
extern const char *RLCM_Errors_Explained[];

void Widget_ErrorCodes(CarState* state, UG_S16 x, UG_S16 y){
    UG_FillRoundFrame(x, y, x+300, y+90, 8, C_GRAY);
    UG_SetForecolor(C_WHITE);
    UG_SetBackcolor(C_GRAY);
    UG_FontSelect(&FONT_8X12);
    for (int i = 0; i < state->error_count; i++){
      if (state->errors[i] > BCM_OK && state->errors[i] < FLCM_OK) {
        UG_PutString(x+10, y+10+(i*15), BCM_Errors_Explained[state->errors[i]-BCM_OK]);
      }else if(state->errors[i] > FLCM_OK && state->errors[i] < RLCM_OK){
        UG_PutString(x+10, y+10+(i*15), FLCM_Errors_Explained[state->errors[i]-FLCM_OK]);
      }else if(state->errors[i] > RLCM_OK && state->errors[i] < PSU_OK){
        UG_PutString(x+10, y+10+(i*15), RLCM_Errors_Explained[state->errors[i]-RLCM_OK]);
      }
    }
}