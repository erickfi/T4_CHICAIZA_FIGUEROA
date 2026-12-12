/* tareas.h - lo que decide esta placa sobre sus tareas.
 *
 * La prioridad, la pila y el periodo de las tareas de la pinza simulada están
 * en tareas_simulador.h. Aquí se decide su núcleo y cómo es la consola.
 */
#pragma once

/* La pinza simulada, en el núcleo 0, el mismo que con una sola placa. Las
 * interrupciones se atienden en el núcleo donde se instala su controlador, y
 * app_main, que instala el del esclavo I2C, se ejecuta en el 0. Así la
 * interrupción del esclavo y su tarea van en el mismo núcleo, y el reparto de
 * núcleos de la pinza simulada es el mismo en las dos configuraciones. */
#define NUCLEO_SIMULADOR    0

/* La consola: el panel de la pinza simulada. En el núcleo 1, como la consola
 * del control con una sola placa. */
#define PRIO_CONSOLA        2
#define PILA_CONSOLA        4096
#define NUCLEO_CONSOLA      1
