/* simulador_interno.h - lo que comparten los ficheros del simulador y no ve
 * quien lo usa. */
#pragma once

#include <stdbool.h>

typedef enum { SENSOR_NORMAL, SENSOR_CERO, SENSOR_RUIDO } averia_sensor_t;

void simulador_averia_sensor(averia_sensor_t a);
averia_sensor_t simulador_averia_sensor_actual(void);
void simulador_panel(bool activo);

/* Escribe el estado del simulador: en una línea, para el panel, o en varias,
 * para el comando pinza estado. */
void simulador_escribir_estado(bool una_linea);
