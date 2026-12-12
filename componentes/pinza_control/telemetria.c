/* telemetria.c - la telemetría de la pinza. Ver telemetria.h.
 *
 * Copia el estado bajo el mutex de estado.c y lo escribe fuera de él: escribir
 * en la consola puede bloquear la tarea, y el mutex quedaría retenido mientras
 * tanto (U4-S1). Mide además cuánto se retrasa cada línea respecto de su
 * instante nominal (requisito RT5): la línea k debería salir k veces
 * PERIODO_TELEMETRIA_MS después de la primera.
 */
#include "telemetria.h"

#include <stdatomic.h>
#include <stdio.h>

#include "esp_timer.h"
#include "estado.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "tareas_control.h"
#include "tiempos.h"

static atomic_bool activa;

void telemetria_activar(bool a)
{
    atomic_store(&activa, a);
}

static void tarea_telemetria(void *arg)
{
    (void)arg;
    const TickType_t periodo = pdMS_TO_TICKS(PERIODO_TELEMETRIA_MS);
    TickType_t ultimo = xTaskGetTickCount();
    int64_t t_primera = 0;  /* 0: la próxima línea es la primera */
    int64_t k = 0;

    for (;;) {
        xTaskDelayUntil(&ultimo, periodo);
        tiempos_activacion(TAREA_TELEMETRIA);
        if (!atomic_load(&activa)) {
            t_primera = 0;
            continue;
        }
        estado_pinza_t e;
        if (!estado_copiar(&e)) {
            /* Sin línea en esta activación, pero su instante nominal pasa:
             * la siguiente se compara con el suyo. */
            if (t_primera != 0) {
                k++;
            }
            continue;
        }
        int64_t t = esp_timer_get_time();
        printf("T %lld ms | %-9s | F %5.2f N (obj %4.1f) | pos %5.2f mm | cons %5.2f mm"
               " | I %3u mA\n",
               (long long)(t / 1000), modo_nombre(e.modo), e.fuerza_n, e.objetivo_n,
               e.posicion_mm, e.consigna_mm, e.corriente_ma);
        /* El retraso se mide cuando la línea ya está escrita. */
        int64_t t_escrita = esp_timer_get_time();
        if (t_primera == 0) {
            t_primera = t_escrita;
            k = 0;
        } else {
            k++;
            int64_t retraso = t_escrita - (t_primera + k * PERIODO_TELEMETRIA_MS * 1000LL);
            medidas_anotar(RT5, retraso > 0 ? (uint32_t)retraso : 0);
        }
    }
}

esp_err_t telemetria_iniciar(int nucleo)
{
    BaseType_t ok = xTaskCreatePinnedToCore(tarea_telemetria, "telemetria", PILA_TELEMETRIA,
                                            NULL, PRIO_TELEMETRIA, NULL, nucleo);
    return ok == pdPASS ? ESP_OK : ESP_ERR_NO_MEM;
}
