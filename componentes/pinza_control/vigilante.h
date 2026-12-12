/* vigilante.h - la tarea que vigila al lazo de apriete y al actuador.
 *
 * El lazo le informa en cada ciclo con dos funciones que solo escriben
 * variables atómicas: no esperan ni toman cerrojos, para que informar no
 * retrase el lazo. El vigilante es el único dueño del LED de alarma.
 */
#pragma once

#include <stdbool.h>
#include "esp_err.h"
#include "driver/gpio.h"

esp_err_t vigilante_iniciar(gpio_num_t pin_alarma, int nucleo);

/* El lazo ha completado un ciclo. */
void vigilante_latido(void);

/* El lazo ha hablado con el actuador: ok es false si la transacción falló o
 * si el actuador no avanzó desde la lectura anterior. */
void vigilante_actuador(bool ok);

bool vigilante_alarma(void);
