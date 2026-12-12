/* tareas.h - lo que decide esta placa sobre sus tareas.
 *
 * La prioridad, la pila y el periodo de las tareas del control están en
 * tareas_control.h, y los de la pinza simulada, en tareas_simulador.h. Aquí
 * se decide en qué núcleo va cada parte y cómo es la tarea de la consola.
 */
#pragma once

/* El control, en el núcleo 1. El núcleo 0 queda para las tareas del sistema,
 * y así el análisis de planificabilidad de la U5 se hace sobre un solo
 * núcleo. */
#define NUCLEO_CONTROL      1

/* La pinza simulada, si va en esta placa, en el núcleo 0: no compite por el
 * procesador con el control. */
#define NUCLEO_SIMULADOR    0

/* La consola. Se activa cuando llega un carácter, y también cada 100 ms,
 * cuando vence sin carácter su espera en la UART (consola.c). */
#define PRIO_CONSOLA        2
#define PILA_CONSOLA        4096
#define NUCLEO_CONSOLA      NUCLEO_CONTROL
