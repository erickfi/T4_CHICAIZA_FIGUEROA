/* actuador.h - el controlador hardware del actuador, visto desde el maestro.
 *
 * Solo lo usa el lazo de apriete: es el único dueño del bus hacia el
 * actuador, y por eso estas funciones no llevan cerrojo. Si otra tarea
 * necesitara el actuador, tendría que pedírselo al lazo por su cola.
 */
#pragma once

#include <stdint.h>
#include "esp_err.h"
#include "driver/gpio.h"

typedef struct {
    uint16_t posicion;      /* centésimas de mm de apertura     */
    uint16_t corriente;     /* mA                               */
    uint8_t contador;       /* avanza en cada paso del actuador */
} actuador_medida_t;

esp_err_t actuador_iniciar(int puerto, gpio_num_t sda, gpio_num_t scl);

/* Pide la posición y la corriente: escribe el registro de medida y, con
 * inicio repetido, lee la respuesta. */
esp_err_t actuador_leer(actuador_medida_t *m);

/* Envía la consigna de posición, en centésimas de mm. */
esp_err_t actuador_consigna(uint16_t centesimas);
