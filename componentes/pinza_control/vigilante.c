/* vigilante.c - la tarea que vigila al lazo y al actuador. Ver vigilante.h.
 *
 * Cada PERIODO_VIGILANTE_MS comprueba dos cosas:
 *   - Que el lazo ha completado al menos un ciclo desde la comprobación
 *     anterior, mirando si su latido ha cambiado.
 *   - Que el actuador responde, mirando cuántos ciclos seguidos lleva el lazo
 *     sin una respuesta buena.
 * Si alguna falla, enciende el LED de alarma, anota cuánto ha tardado en
 * darse cuenta (requisito RT3) y envía al lazo la orden de pasar a FALLO, en
 * cabeza de la cola. Apaga la alarma cuando el lazo ha entrado en FALLO y ha
 * salido de él con la orden de reconocer, y el fallo ya no está. Para saber
 * que el lazo ha entrado en FALLO no le basta con mirar el modo cada 20 ms:
 * el lazo puede entrar y salir entre dos miradas. Por eso consulta cuántas
 * veces ha entrado, que cuenta el propio lazo.
 *
 * Su prioridad es mayor que la del lazo aunque su periodo es más largo (ver
 * tareas_control.h): si el lazo se queda ocupando el procesador, el vigilante tiene
 * que poder ejecutarse para darse cuenta.
 */
#include "vigilante.h"

#include <stdatomic.h>

#include "esp_check.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "estado.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "ordenes.h"
#include "sdkconfig.h"
#include "tareas_control.h"
#include "tiempos.h"

static const char *TAG = "vigilante";

/* Las escribe el lazo y las lee el vigilante. Los instantes van en
 * microsegundos de 32 bits: dan la vuelta cada 71 minutos, pero la resta
 * entre dos instantes sin signo sigue siendo correcta. */
static atomic_uint_fast32_t latido;
static atomic_uint_fast32_t t_ultimo_ciclo;
static atomic_uint_fast32_t fallos_seguidos;
static atomic_uint_fast32_t t_primer_fallo;

static atomic_bool alarma;
static gpio_num_t pin;

static uint32_t ahora_us(void)
{
    return (uint32_t)esp_timer_get_time();
}

void vigilante_latido(void)
{
    atomic_store(&t_ultimo_ciclo, ahora_us());
    atomic_fetch_add(&latido, 1);
}

void vigilante_actuador(bool ok)
{
    if (ok) {
        atomic_store(&fallos_seguidos, 0);
        return;
    }
    /* El instante se guarda antes de contar el fallo: si el vigilante lee
     * entre las dos operaciones, ya encuentra el instante bueno. */
    if (atomic_load(&fallos_seguidos) == 0) {
        atomic_store(&t_primer_fallo, ahora_us());
    }
    atomic_fetch_add(&fallos_seguidos, 1);
}

bool vigilante_alarma(void)
{
    return atomic_load(&alarma);
}

/* Envía la orden de FALLO en cabeza de la cola, porque es la más urgente.
 * No espera: si la cola está llena, devuelve false y la tarea lo vuelve a
 * intentar en la siguiente comprobación. */
static bool enviar_fallo(void)
{
    orden_t o = { .tipo = ORDEN_FALLO, .origen = DESDE_VIGILANTE,
                  .t_origen_us = esp_timer_get_time() };
    return xQueueSendToFront(cola_ordenes, &o, 0) == pdTRUE;
}

static void tarea_vigilante(void *arg)
{
    (void)arg;
    const TickType_t periodo = pdMS_TO_TICKS(PERIODO_VIGILANTE_MS);
    TickType_t ultimo = xTaskGetTickCount();
    uint32_t latido_anterior = atomic_load(&latido);
    bool por_enviar = false;
    uint32_t entradas_al_avisar = 0;

    for (;;) {
        xTaskDelayUntil(&ultimo, periodo);
        tiempos_activacion(TAREA_VIGILANTE);
        uint32_t l = atomic_load(&latido);
        bool lazo_parado = (l == latido_anterior);
        bool actuador_mudo = atomic_load(&fallos_seguidos) >=
                             (uint32_t)CONFIG_PINZA_ERRORES_PARA_FALLO;
        bool hay_fallo = lazo_parado || actuador_mudo;
        latido_anterior = l;

        if (!atomic_load(&alarma)) {
            if (hay_fallo) {
                /* Un fallo nuevo: alarma, medida y orden al lazo. */
                gpio_set_level(pin, 1);
                atomic_store(&alarma, true);
                uint32_t desde = lazo_parado ? atomic_load(&t_ultimo_ciclo)
                                             : atomic_load(&t_primer_fallo);
                medidas_anotar(RT3, ahora_us() - desde);
                entradas_al_avisar = estado_entradas_en_fallo();
                por_enviar = !enviar_fallo();
            }
            continue;
        }

        /* Con la alarma encendida. */
        if (por_enviar) {
            por_enviar = !enviar_fallo();
            continue;
        }
        bool paso_por_fallo = estado_entradas_en_fallo() != entradas_al_avisar;
        if (!paso_por_fallo || estado_modo() == MODO_FALLO) {
            continue;   /* el lazo aún no ha atendido la orden, o sigue en FALLO */
        }
        /* El lazo ha entrado en FALLO y ha salido con la orden de reconocer. */
        if (!hay_fallo) {
            gpio_set_level(pin, 0);
            atomic_store(&alarma, false);
        } else {
            /* El fallo sigue: el lazo vuelve a FALLO. */
            entradas_al_avisar = estado_entradas_en_fallo();
            por_enviar = !enviar_fallo();
        }
    }
}

esp_err_t vigilante_iniciar(gpio_num_t pin_alarma, int nucleo)
{
    pin = pin_alarma;
    gpio_config_t g = {
        .pin_bit_mask = 1ULL << pin,
        .mode = GPIO_MODE_OUTPUT,
    };
    ESP_RETURN_ON_ERROR(gpio_config(&g), TAG, "pin de la alarma");
    gpio_set_level(pin, 0);

    BaseType_t ok = xTaskCreatePinnedToCore(tarea_vigilante, "vigilante", PILA_VIGILANTE,
                                            NULL, PRIO_VIGILANTE, NULL, nucleo);
    ESP_RETURN_ON_FALSE(ok == pdPASS, ESP_ERR_NO_MEM, TAG, "no se pudo crear la tarea");
    return ESP_OK;
}
