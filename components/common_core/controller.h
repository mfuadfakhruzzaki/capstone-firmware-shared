#ifndef CONTROLLER_H
#define CONTROLLER_H

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Decide pump state based on global RH value using hysteresis
 * 
 * @param rh_global Global relative humidity (%)
 * @return true if pump should be ON, false if OFF
 */
bool ctl_decide_pump(float rh_global);

#ifdef __cplusplus
}
#endif

#endif // CONTROLLER_H
