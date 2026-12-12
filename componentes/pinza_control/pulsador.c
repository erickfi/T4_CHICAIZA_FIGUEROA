/* pulsador.c - el pulsador que abre y cierra la pinza. Ver pulsador.h.
 *
 * La rutina de interrupción salta en los dos flancos, al pulsar y al soltar,
 * y hace lo mínimo: notifica a la tarea con el instante del flanco como valor
 * (U4-S5). Un pulsador rebota, así que llegan varios flancos seguidos. La
 * notificación se sobrescribe, y los avisos no se acumulan.
 *
 * La tarea completa el antirrebote por confirmación de U2-S2: tras cada aviso
 * espera ANTIRREBOTE_MS y lee el pin. Si lo encuentra pulsado y antes estaba
 * suelto, es una pulsación: cierra la pinza si está en espera o abriéndose, y
 * la abre si no. Si lo encuentra suelto, toma nota para la siguiente.
 *
 * La tarea solo se activa por los flancos, y cada activación incluye la
 * espera del antirrebote. vTaskDelay() cuenta los ticks desde el tick en
 * curso, que ya ha empezado, así que con un tick de 1 ms la espera dura entre
 * ANTIRREBOTE_MS - 1 y ANTIRREBOTE_MS. Esa es la separación mínima entre dos
 * activaciones, el dato que necesita el análisis de la U5 para una tarea que
 * se activa por evento.
 */
#include "pulsador.h"

#include "esp_check.h"
#include "esp_timer.h"
#include "estado.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "ordenes.h"
#include "tareas_control.h"
#include "tiempos.h"

static const char *TAG = "pulsador";

#define ANTIRREBOTE_MS  30

static TaskHandle_t t_pulsador;
static gpio_num_t pin;

static void IRAM_ATTR al_cambiar(void *arg)
{
    (void)arg;
    BaseType_t despierta = pdFALSE;
    xTaskNotifyFromISR(t_pulsador, (uint32_t)esp_timer_get_time(), eSetValueWithOverwrite,
                       &despierta);
    portYIELD_FROM_ISR(despierta);
}

static void tarea_pulsador(void *arg)
{
    (void)arg;
    bool pulsado = false;
    for (;;) {
        uint32_t t_flanco32;
        xTaskNotifyWait(0, 0, &t_flanco32, portMAX_DELAY);
        /* Si la notificación ya estaba pendiente, la espera vuelve sin
         * dejar el procesador, y FreeRTOS no habría sumado todavía el tiempo
         * de la activación anterior. Ceder el procesador lo suma. */
        taskYIELD();
        tiempos_activacion(TAREA_PULSADOR);
        vTaskDelay(pdMS_TO_TICKS(ANTIRREBOTE_MS));
        bool ahora_pulsado = gpio_get_level(pin) == 0;
        if (ahora_pulsado == pulsado) {
            continue;   /* rebotes que no cambian nada */
        }
        pulsado = ahora_pulsado;
        if (!pulsado) {
            continue;   /* se ha soltado */
        }

        /* El instante viaja en 32 bits. Se reconstruye en 64 restándolo
         * del instante actual, lo que es correcto mientras no pasen 71 min. */
        int64_t ahora = esp_timer_get_time();
        int64_t t_flanco = ahora - (uint32_t)((uint32_t)ahora - t_flanco32);

        modo_t modo = estado_modo();
        orden_t o = {
            .tipo = (modo == MODO_ESPERA || modo == MODO_ABRIENDO) ? ORDEN_CERRAR
                                                                   : ORDEN_ABRIR,
            .origen = DESDE_PULSADOR,
            .t_origen_us = t_flanco,
        };
        /* Sin esperar. El lazo vacía la cola en cada ciclo, así que solo
         * estará llena si el lazo está bloqueado, y entonces la pulsación
         * se pierde. */
        xQueueSend(cola_ordenes, &o, 0);
    }
}

esp_err_t pulsador_iniciar(gpio_num_t p, int nucleo)
{
    pin = p;
    BaseType_t ok = xTaskCreatePinnedToCore(tarea_pulsador, "pulsador", PILA_PULSADOR,
                                            NULL, PRIO_PULSADOR, &t_pulsador, nucleo);
    ESP_RETURN_ON_FALSE(ok == pdPASS, ESP_ERR_NO_MEM, TAG, "no se pudo crear la tarea");

    gpio_config_t g = {
        .pin_bit_mask = 1ULL << pin,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .intr_type = GPIO_INTR_ANYEDGE,
    };
    ESP_RETURN_ON_ERROR(gpio_config(&g), TAG, "pin del pulsador");
    ESP_RETURN_ON_ERROR(gpio_install_isr_service(0), TAG, "servicio de interrupciones");
    ESP_RETURN_ON_ERROR(gpio_isr_handler_add(pin, al_cambiar, NULL), TAG, "rutina");
    return ESP_OK;
}
