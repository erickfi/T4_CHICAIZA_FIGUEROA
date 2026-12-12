/* pines.h - los pines de la placa que simula la pinza, en un solo sitio.
 *
 * Cada número de pin se escribe aquí y en ningún otro fichero de código, y la
 * tabla de pines del README tiene que decir lo mismo que este fichero.
 *
 * GPIO_NUM_NC significa «sin conectar»: el repositorio llega así a propósito,
 * porque elegir los pines es parte del trabajo. Mientras falte alguno, la
 * pinza simulada no arranca y lo indica en el monitor.
 *
 * Para elegirlos hacen falta el esquema de la placa y la tabla de pines de la
 * hoja de características del ESP32-S3. Quedan descartados los de la memoria
 * externa, los de arranque, los del USB y la consola y los que ya usa la placa.
 */
#pragma once

#include "driver/gpio.h"

/* El bus I2C, que se une al de la placa del control: SDA con SDA, SCL con
 * SCL y masa con masa. Aquí el ESP32-S3 hace de esclavo. */
#define PIN_SDA         GPIO_NUM_NC
#define PIN_SCL         GPIO_NUM_NC

/* La salida PWM que hace de sensor de fuerza. Va al filtro RC, y la tensión
 * del condensador, a la entrada analógica de la placa del control. */
#define PIN_FUERZA      GPIO_NUM_NC
