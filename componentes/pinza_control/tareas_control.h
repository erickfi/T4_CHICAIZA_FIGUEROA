/* tareas_control.h - las tareas del control de la pinza, en un solo sitio.
 *
 * La activación, la prioridad y la pila de cada tarea se escriben aquí, para
 * que se vean juntas y se comparen. El núcleo lo elige el proyecto, en su
 * main/tareas.h, y llega en la configuración. La tabla de tareas del README
 * tiene que decir lo mismo que este fichero.
 *
 * La prioridad sale del plazo de cada tarea, que sale de su requisito (ver
 * el README): a plazo más corto, más prioridad, la regla de la U3. El
 * vigilante, el lazo de apriete y la telemetría tienen el mismo plazo, 10 ms,
 * y entre ellos el orden se justifica aparte. El vigilante va por encima del lazo,
 * aunque su periodo es más largo, porque si el lazo deja de ejecutarse, el
 * vigilante tiene que poder ejecutarse para darse cuenta. La telemetría, que
 * solo informa, va la última de los tres. El pulsador tiene un plazo más
 * largo y va por debajo.
 */
#pragma once

#include "freertos/FreeRTOS.h"

/* Los periodos de este fichero suponen un tick de 1 ms, el que fija
 * sdkconfig.defaults. Si el tick fuera otro, no compila. */
_Static_assert(configTICK_RATE_HZ == 1000, "el proyecto supone un tick de 1 ms");

/* Vigila que el lazo se ejecute y que el actuador responda. Periódica. */
#define PRIO_VIGILANTE      9
#define PILA_VIGILANTE      3072
#define PERIODO_VIGILANTE_MS 20

/* El lazo de apriete: lee la fuerza, la posición y la corriente y envía la
 * consigna. Periódica. Es la única tarea que habla con el actuador. */
#define PRIO_APRIETE        8
#define PILA_APRIETE        4096
#define PERIODO_APRIETE_MS  10

/* Escribe el estado cuando se le pide. Periódica. */
#define PRIO_TELEMETRIA     7
#define PILA_TELEMETRIA     4096
#define PERIODO_TELEMETRIA_MS 100

/* Convierte la pulsación en una orden. Se activa por la interrupción del
 * pulsador. El antirrebote fija la separación mínima entre activaciones. */
#define PRIO_PULSADOR       6
#define PILA_PULSADOR       3072
