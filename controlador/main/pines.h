/* pines.h - los pines de la placa del control, en un solo sitio.
 *
 * Cada número de pin se escribe aquí y en ningún otro fichero de código. Los
 * componentes los reciben al iniciarse, y la tabla de pines del README tiene
 * que decir lo mismo que este fichero.
 *
 * GPIO_NUM_NC significa «sin conectar»: el repositorio llega así a propósito,
 * porque elegir los pines es parte del trabajo. Mientras falte alguno, la
 * pinza no arranca y lo indica en el monitor.
 *
 * Para elegirlos hacen falta el esquema de la placa y la tabla de pines de la
 * hoja de características del ESP32-S3. Quedan descartados los de la memoria
 * externa, los de arranque, los del USB y la consola y los que ya usa la placa.
 */
#pragma once

#include "driver/gpio.h"

/* ---- El control de la pinza --------------------------------------------- */

/* El bus I2C hacia el controlador del actuador. */
#define PIN_SDA         GPIO_NUM_NC
#define PIN_SCL         GPIO_NUM_NC

/* La entrada analógica del sensor de fuerza. Tiene que ser un pin del ADC1:
 * en el ESP32-S3, del GPIO1 al GPIO10. */
#define PIN_FUERZA      GPIO_NUM_NC

/* El pulsador que abre y cierra la pinza, entre el pin y masa. El programa
 * activa la resistencia de pull-up interna: suelto se lee 1 y pulsado, 0. */
#define PIN_PULSADOR    GPIO_NUM_NC

/* El LED de alarma, con su resistencia, entre el pin y masa. */
#define PIN_ALARMA      GPIO_NUM_NC

/* ---- La pinza simulada en esta placa ------------------------------------ */

/* Solo se usan con la opción «Simular la pinza en esta placa». El bus del
 * simulador se une con dos puentes al del control (SIM_SDA con PIN_SDA y
 * SIM_SCL con PIN_SCL), y su salida PWM va al filtro RC y de ahí a
 * PIN_FUERZA. */
#define PIN_SIM_SDA     GPIO_NUM_NC
#define PIN_SIM_SCL     GPIO_NUM_NC
#define PIN_SIM_FUERZA  GPIO_NUM_NC
