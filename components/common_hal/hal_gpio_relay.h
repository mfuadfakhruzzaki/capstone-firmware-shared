#ifndef HAL_GPIO_RELAY_H
#define HAL_GPIO_RELAY_H

#include "driver/gpio.h"
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initialize relay GPIO
 * 
 * @param pin GPIO pin number for relay
 */
void relay_init(gpio_num_t pin);

/**
 * @brief Set relay state
 * 
 * @param pin GPIO pin number
 * @param state true = ON (HIGH), false = OFF (LOW)
 */
void relay_set(gpio_num_t pin, bool state);

#ifdef __cplusplus
}
#endif

#endif // HAL_GPIO_RELAY_H
