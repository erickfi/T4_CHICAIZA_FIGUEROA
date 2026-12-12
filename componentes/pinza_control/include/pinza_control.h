
/* pinza_control.h - el control de la pinza con control de fuerza.
 *
 * Es el sistema que se diseña y se analiza. Habla con una pinza que tiene su
 * propio controlador del actuador, al que llega por I2C, y un sensor de fuerza
 * con salida analógica. No sabe si esa pinza es real o simulada.
 *
 * El proyecto que lo usa le da los pines, el puerto I2C y el núcleo de sus
 * tareas, y pone sus comandos en la consola: los del operario detrás del
 * prefijo ctrl y, si se compila con la opción «Incluir los comandos de
 * prueba», los de prueba detrás del prefijo prueba.
 */
#pragma once

#include <stddef.h>
#include <stdint.h>
#include "consola.h"
#include "driver/gpio.h"
#include "esp_err.h"
#include "sdkconfig.h"

typedef struct {
    int puerto_i2c;             /* el controlador I2C del ESP32-S3, 0 o 1      */
    gpio_num_t sda, scl;        /* el bus hacia el controlador del actuador    */
    gpio_num_t fuerza;          /* entrada analógica del sensor: ADC1          */
    gpio_num_t pulsador;        /* entre el pin y masa                         */
    gpio_num_t alarma;          /* LED de alarma, activo a nivel alto          */
    int nucleo;                 /* núcleo de todas las tareas del control      */
} pinza_control_config_t;

/* Crea lo que comparten las tareas y después las tareas. Devuelve un error,
 * y escribe por qué, si falta algo: un pin, el bus o la calibración del ADC. */
esp_err_t pinza_control_iniciar(const pinza_control_config_t *cfg);

/* Taller 4 - P1.
 * Comunica al componente la pila asignada a la consola, en bytes.
 * Se llama antes de iniciar la consola para utilizarla en ctrl pila. */
void pinza_control_configurar_pila_consola(uint32_t pila);

/* Las órdenes del operario y los comandos para observar y medir. */
extern const consola_comando_t pinza_control_comandos[];
extern const size_t pinza_control_n_comandos;

#if CONFIG_PINZA_COMANDOS_DE_PRUEBA
/* Los comandos de prueba, que provocan fallos del propio control. No son
 * del operario: solo existen en la compilación de prueba, con la opción
 * «Incluir los comandos de prueba» de este componente. */
extern const consola_comando_t pinza_control_comandos_prueba[];
extern const size_t pinza_control_n_comandos_prueba;
#endif
