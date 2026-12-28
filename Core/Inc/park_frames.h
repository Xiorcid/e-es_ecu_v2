#ifndef PARK_FRAMES_H
#define PARK_FRAMES_H
#include <stdint.h>

#define PARK_W 240
#define PARK_H 240
#define PARK_FRAME_COUNT 32
#define PARK_FAR_CM  150
#define PARK_NEAR_CM 20

extern const uint8_t * const park_jpg[PARK_FRAME_COUNT];
extern const uint32_t park_jpg_len[PARK_FRAME_COUNT];

/* frame 0 = far, last frame = closest */
static inline int park_frame_for_cm(int cm)
{
    if (cm > PARK_FAR_CM)  cm = PARK_FAR_CM;
    if (cm < PARK_NEAR_CM) cm = PARK_NEAR_CM;
    return (PARK_FAR_CM - cm) * (PARK_FRAME_COUNT - 1) / (PARK_FAR_CM - PARK_NEAR_CM);
}
#endif
