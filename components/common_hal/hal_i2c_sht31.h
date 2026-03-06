#ifndef HAL_I2C_SHT31_H
#define HAL_I2C_SHT31_H

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    float temperature;  // Celsius
    float humidity;     // %RH
} sht31_data_t;

/**
 * @brief Initialize SHT31 sensor
 * 
 * @return esp_err_t ESP_OK on success
 */
esp_err_t sht31_init(void);

/**
 * @brief Read temperature and humidity from SHT31
 * 
 * @param data Pointer to store sensor data
 * @return esp_err_t ESP_OK on success
 */
esp_err_t sht31_read(sht31_data_t* data);

#ifdef __cplusplus
}
#endif

#endif // HAL_I2C_SHT31_H
