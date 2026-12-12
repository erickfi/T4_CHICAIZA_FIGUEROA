/* telemetria.h - escribe el estado de la pinza cada PERIODO_TELEMETRIA_MS,
 * cuando se le pide. Empieza callada, y el comando ctrl telemetria la activa. */
#pragma once

#include <stdbool.h>
#include "esp_err.h"

esp_err_t telemetria_iniciar(int nucleo);
void telemetria_activar(bool activa);
