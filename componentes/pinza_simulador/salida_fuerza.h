/* salida_fuerza.h - el sensor de fuerza simulado.
 *
 * Saca una señal PWM cuyo valor medio es la tensión que daría el sensor:
 * PINZA_SENSOR_MV_POR_N milivoltios por newton. Un filtro RC entre este pin y
 * la entrada analógica del control deja pasar el valor medio y atenúa el
 * rizado de la conmutación. El cálculo del filtro está en el README.
 *
 * Solo la llama la tarea del modelo: es la única dueña del canal de LEDC.
 */
#pragma once

#include "esp_err.h"
#include "driver/gpio.h"

esp_err_t salida_fuerza_iniciar(gpio_num_t pin);
void salida_fuerza_fijar(float fuerza_n);
