/* pinza_simulador.h - la pinza simulada: el controlador del actuador y el
 * sensor de fuerza.
 *
 * No es el sistema que se analiza: es la planta. Responde por I2C como el
 * controlador hardware del actuador y genera la tensión del sensor de fuerza,
 * para que el control trabaje como lo haría con una pinza real. No comparte
 * nada con el control: los dos se encuentran solo en el bus I2C y en la línea
 * de fuerza.
 *
 * Puede ir en su propia placa (hardware en el lazo) o en la misma placa que el
 * control, en el otro núcleo y con el otro controlador I2C.
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include "consola.h"
#include "driver/gpio.h"
#include "esp_err.h"

typedef struct {
    int puerto_i2c;             /* el controlador I2C del ESP32-S3, 0 o 1      */
    gpio_num_t sda, scl;        /* el bus, unido al del control                */
    gpio_num_t fuerza;          /* salida PWM hacia el filtro RC               */
    int nucleo;                 /* núcleo de todas las tareas del simulador    */
} pinza_simulador_config_t;

esp_err_t pinza_simulador_iniciar(const pinza_simulador_config_t *cfg);

/* Los comandos de la pinza simulada. El proyecto los pone en la consola
 * detrás del prefijo pinza, tanto en su propia placa como en la del control,
 * para que una orden a la pinza se escriba igual en las dos. */
extern const consola_comando_t pinza_simulador_comandos[];
extern const size_t pinza_simulador_n_comandos;
