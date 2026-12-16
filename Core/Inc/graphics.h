#pragma once

#include "ugui.h"
#include "main.h"

#include "stdbool.h"
#include "stdint.h"
#include "math.h"
#include "string.h"
#include "stdlib.h"
#include "stdio.h"

void UG_DrawNeedle(UG_S16 ax, UG_S16 ay, UG_S16 bx, UG_S16 by, UG_S16 w, UG_COLOR c);
void Widget_DrawSpeedometer(UG_S16 cx, UG_S16 cy, UG_S16 value);
void Widget_DrawVBAT(UG_S16 cx, UG_S16 cy, UG_S16 value);
void Widget_DrawPowertrainGauge(UG_S16 cx, UG_S16 cy, CarType type, UG_S16 value);
void Widget_DrawPRND(CarState* state, UG_S16 x, UG_S16 y);
void Widget_ErrorCodes(CarState* state, UG_S16 x, UG_S16 y);
void Cache_Static_Parts(CarState* state);
void Draw_Dynamic_Parts(CarState* state);