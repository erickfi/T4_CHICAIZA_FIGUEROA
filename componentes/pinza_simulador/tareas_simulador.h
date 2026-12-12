/* tareas_simulador.h - las tareas del simulador de la pinza, en un solo sitio.
 *
 * La prioridad y la pila de cada tarea se escriben aquí, para que se vean
 * juntas y se comparen. El núcleo lo elige el proyecto, en su main/tareas.h,
 * y llega en la configuración. La tabla de tareas del README tiene que decir
 * lo mismo que este fichero.
 *
 * El simulador no es el sistema que se analiza: es la planta. Lo que importa
 * es que responda deprisa al controlador, y por eso la tarea que atiende el
 * bus va por encima de la que hace avanzar el modelo.
 */
#pragma once

#include "freertos/FreeRTOS.h"

/* Los periodos de este fichero suponen un tick de 1 ms, el que fija
 * sdkconfig.defaults. Si el tick fuera otro, no compila. */
_Static_assert(configTICK_RATE_HZ == 1000, "el proyecto supone un tick de 1 ms");

/* Atiende el bus: guarda las consignas y prepara las medidas que pide el
 * controlador. Mientras no las prepara, el esclavo retiene la línea de reloj
 * y el maestro espera, con un límite (scl_wait_us en actuador.c, en el
 * componente pinza_control). Por eso va la primera. */
#define PRIO_ESCLAVO        12
#define PILA_ESCLAVO        3072

/* Hace avanzar el modelo de la pinza cada milisegundo y actualiza la salida
 * de fuerza. */
#define PRIO_MODELO         10
#define PILA_MODELO         3072
#define PERIODO_MODELO_MS   1

/* El panel: escribe el estado del simulador cuando se le pide. */
#define PRIO_PANEL          3
#define PILA_PANEL          3072
#define PERIODO_PANEL_MS    500
