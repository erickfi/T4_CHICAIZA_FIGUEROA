/* apriete.h - el lazo de apriete, la tarea periódica que gobierna la pinza.
 *
 * Recibe las órdenes por cola_ordenes (ordenes.h) y publica su estado en
 * estado.h. Es la única tarea que habla con el actuador y con el sensor.
 */
#pragma once

#include <stdint.h>
#include "esp_err.h"
#include "sdkconfig.h"

/* Crea la tarea. El actuador, el sensor, el estado y la cola de órdenes
 * tienen que estar ya creados. */
esp_err_t apriete_iniciar(int nucleo);

#if CONFIG_PINZA_COMANDOS_DE_PRUEBA
/* Fallo provocado, solo en la compilación de prueba: en su próximo ciclo, el
 * lazo ocupará el procesador ms milisegundos sin ceder. Para ver actuar al
 * vigilante. Solo la llama el comando prueba bloquear. */
void apriete_bloquear(uint32_t ms);
#endif
