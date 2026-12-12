/* tiempos.c - el tiempo de CPU de cada activación. Ver tiempos.h.
 *
 * FreeRTOS acumula en cada tarea el tiempo que ha estado en ejecución, con
 * el reloj de sus estadísticas: esp_timer, en microsegundos. El acumulado se
 * actualiza cuando la tarea deja el procesador, no mientras lo usa. Por eso
 * no sirve leerlo al principio y al final de una activación: la última parte
 * todavía no estaría sumada.
 *
 * Se lee al principio de cada activación. En ese instante la tarea acaba de
 * volver de su espera, y el acumulado ya incluye todo lo que consumió en la
 * activación anterior, porque la dejó al bloquearse. La diferencia entre dos
 * lecturas seguidas es el tiempo de CPU de esa activación anterior. El error
 * es lo que la tarea tarde en hacer la lectura si la expulsan antes, unos
 * microsegundos que se cuentan en la activación anterior.
 *
 * Para que funcione, la espera que activa la tarea tiene que sacarla del
 * procesador. xTaskDelayUntil lo hace siempre. Una espera de notificación
 * que encuentra la notificación ya pendiente vuelve sin cambio de contexto:
 * por eso el pulsador cede el procesador antes de llamar aquí.
 *
 * El tiempo medido incluye las interrupciones que llegan mientras la tarea
 * se ejecuta, como la del tick, y parte de los cambios de contexto.
 */
#include "tiempos.h"

#include <stdbool.h>
#include <string.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "sdkconfig.h"

#if !CONFIG_FREERTOS_GENERATE_RUN_TIME_STATS || !CONFIG_FREERTOS_RUN_TIME_STATS_USING_ESP_TIMER
#error "ctrl tiempos necesita las estadisticas de ejecucion de FreeRTOS con esp_timer como reloj. Activalas en el menu de configuracion: FreeRTOS > Kernel > configGENERATE_RUN_TIME_STATS, y FreeRTOS > Port > reloj ESP Timer."
#endif

static portMUX_TYPE cerrojo = portMUX_INITIALIZER_UNLOCKED;

/* Lo que solo escribe cada tarea: su última lectura del acumulado. */
static configRUN_TIME_COUNTER_TYPE anterior[N_TAREAS_MEDIDAS];
static bool hay_anterior[N_TAREAS_MEDIDAS];

/* Lo que lee la consola, bajo el cerrojo. */
static tiempo_cpu_t medidas[N_TAREAS_MEDIDAS];

void tiempos_activacion(tarea_medida_t t)
{
    TaskStatus_t info;
    /* pdFALSE: no calcula la pila libre. eRunning: no busca el estado, que
     * se conoce, porque la tarea que llama está en ejecución. */
    vTaskGetInfo(NULL, &info, pdFALSE, eRunning);
    configRUN_TIME_COUNTER_TYPE ahora = info.ulRunTimeCounter;
    if (hay_anterior[t]) {
        /* El contador es de 64 bits (sdkconfig.defaults) y no da la vuelta. */
        uint32_t cpu_us = (uint32_t)(ahora - anterior[t]);
        taskENTER_CRITICAL(&cerrojo);
        medidas[t].n++;
        medidas[t].suma_us += cpu_us;
        if (cpu_us > medidas[t].max_us) {
            medidas[t].max_us = cpu_us;
        }
        taskEXIT_CRITICAL(&cerrojo);
    }
    anterior[t] = ahora;
    hay_anterior[t] = true;
}

void tiempos_copiar(tiempo_cpu_t copia[N_TAREAS_MEDIDAS])
{
    taskENTER_CRITICAL(&cerrojo);
    memcpy(copia, medidas, sizeof medidas);
    taskEXIT_CRITICAL(&cerrojo);
}

void tiempos_borrar(void)
{
    taskENTER_CRITICAL(&cerrojo);
    memset(medidas, 0, sizeof medidas);
    taskEXIT_CRITICAL(&cerrojo);
}
