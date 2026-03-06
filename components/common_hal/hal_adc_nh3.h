#ifndef HAL_ADC_NH3_H
#define HAL_ADC_NH3_H

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initialize NH3 ADC sensor
 */
void adc_nh3_init(void);

/**
 * @brief Read NH3 concentration in PPM
 * 
 * @return float NH3 concentration in PPM
 */
float adc_nh3_read_ppm(void);

#ifdef __cplusplus
}
#endif

#endif // HAL_ADC_NH3_H
