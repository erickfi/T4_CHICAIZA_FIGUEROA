/* sensor_fuerza.h - el sensor de fuerza, leído por el ADC.
 *
 * Solo lo usa el lazo de apriete: es el único dueño del ADC.
 */
#pragma once

#include <stdbool.h>
#include "esp_err.h"
#include "driver/gpio.h"

/* El pin tiene que ser del ADC1 (GPIO1 a GPIO10 en el ESP32-S3). */
esp_err_t sensor_fuerza_iniciar(gpio_num_t pin);

/* Lee la fuerza, en N. Devuelve false si la lectura ha fallado. */
bool sensor_fuerza_leer(float *fuerza_n);
