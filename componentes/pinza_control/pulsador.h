/* pulsador.h - el pulsador que abre y cierra la pinza.
 *
 * Su rutina de interrupción solo avisa a la tarea del pulsador, con una
 * notificación que lleva el instante del flanco. La tarea confirma la
 * pulsación (antirrebote) y envía la orden al lazo.
 */
#pragma once

#include "esp_err.h"
#include "driver/gpio.h"

esp_err_t pulsador_iniciar(gpio_num_t pin, int nucleo);
