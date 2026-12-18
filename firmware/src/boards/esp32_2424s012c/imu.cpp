#include "../../hal/imu_hal.h"

// This board has no accelerometer: no auto-rotation, always upright.

void    imu_hal_init(void) {}
void    imu_hal_tick(void) {}
uint8_t imu_hal_rotation_quadrant(void) { return 0; }
