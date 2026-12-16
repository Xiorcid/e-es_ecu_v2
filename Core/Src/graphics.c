#include "graphics.h"
#include "main.h"
#include "stdbool.h"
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
    bool is_cruise_set = true;
    UG_S16 cruise_value = 20;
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
  Widget_DrawPowertrainGauge(180, 320, state->type, 0);
  static_bg_drawn = true;
}

void Draw_Dynamic_Parts(CarState* state){
  Widget_DrawSpeedometer(620, 320, state->speed);
  Widget_DrawVBAT(400, 400, state->vbat);
  Widget_DrawPowertrainGauge(180, 320, state->type, state->rpm_power);
}

void Widget_DrawPRND(CarState* state, UG_S16 x, UG_S16 y) {
    UG_SetForecolor(C_WHITE);
    UG_SetBackcolor(C_BLACK);

    UG_FontSelect(&FONT_32X53);

    // DrawIcon_DMA2D(&shift_icon, x+40, y+10);

    switch (state->gear)
    {
    case 'P':
        UG_SetForecolor(C_RED);
        UG_PutString(x+64, y, "P\0");
        UG_SetForecolor(C_WHITE);
        UG_PutString(x, y, "R\0");
        UG_PutString(x, y+60, "N\0");
        UG_PutString(x, y+120, "D\0");
        break;

    case 'R':
        UG_PutString(x+64, y, "P\0");
        UG_SetForecolor(C_GREEN);
        UG_PutString(x, y, "R\0");
        UG_SetForecolor(C_WHITE);
        UG_PutString(x, y+60, "N\0");
        UG_PutString(x, y+120, "D\0");
        break;

    case 'N':
        UG_PutString(x+64, y, "P\0");
        UG_PutString(x, y, "R\0");
        UG_SetForecolor(C_YELLOW);
        UG_PutString(x, y+60, "N\0");
        UG_SetForecolor(C_WHITE);
        UG_PutString(x, y+120, "D\0");
        break;

    case 'D':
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

void Widget_ErrorCodes(CarState* state, UG_S16 x, UG_S16 y){
    UG_FillRoundFrame(x, y, x+300, y+90, 8, C_GRAY);
    UG_SetForecolor(C_WHITE);
    UG_SetBackcolor(C_GRAY);
    UG_FontSelect(&FONT_8X12);
    UG_PutString(x+10, y+10, "P0300 Multiple Cylinder Misfire\0");
}