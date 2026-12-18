#include "../../hal/imu_hal.h"

// This board has no accelerometer: no auto-rotation. The fixed turns (`ro`
// 0..3, the settings menu) use the default imu_hal_fixed_quadrant: quadrant
// n is turn n.

void    imu_hal_init(void) {}
void    imu_hal_tick(void) {}
uint8_t imu_hal_rotation_quadrant(void) { return 0; }
