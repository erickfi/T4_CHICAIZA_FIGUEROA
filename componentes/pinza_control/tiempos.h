/* tiempos.h - el tiempo de CPU que consume cada activación de cada tarea.
 *
 * Es el tiempo de cómputo del modelo de tareas de la U5: lo que la tarea
 * ocupa el procesador, sin el tiempo que pasa bloqueada esperando (el bus
 * I2C, el antirrebote, su siguiente periodo) ni el que la expulsan tareas de
 * más prioridad. Lo cuenta FreeRTOS con sus estadísticas de ejecución (U3).
 */
#pragma once

#include <stdint.h>

typedef enum {
    TAREA_VIGILANTE,
    TAREA_APRIETE,
    TAREA_PULSADOR,
    TAREA_TELEMETRIA,
    N_TAREAS_MEDIDAS,
} tarea_medida_t;

typedef struct {
    uint32_t n;             /* activaciones completas medidas */
    uint32_t max_us;        /* tiempo de CPU de la activación más larga */
    uint64_t suma_us;       /* para la media */
} tiempo_cpu_t;

/* La llama cada tarea al empezar cada activación, justo después de la
 * espera que la activa. Con eso se mide la activación anterior. */
void tiempos_activacion(tarea_medida_t t);

/* Copia y borrado, para la consola. */
void tiempos_copiar(tiempo_cpu_t copia[N_TAREAS_MEDIDAS]);
void tiempos_borrar(void);
