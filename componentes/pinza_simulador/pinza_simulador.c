/* pinza_simulador.c - el arranque y las tareas propias del simulador. Ver
 * pinza_simulador.h.
 *
 * La tarea del modelo lo hace avanzar cada milisegundo y lleva la fuerza a la
 * salida PWM, pasando antes por la avería del sensor que haya elegido la
 * consola. La tarea del panel escribe el estado del simulador cuando se le
 * pide. La del esclavo está en esclavo.c.
 */
#include "pinza_simulador.h"

#include <stdatomic.h>
#include <stdio.h>

#include "esclavo.h"
#include "esp_random.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "modelo.h"
#include "pinza_i2c.h"
#include "salida_fuerza.h"
#include "simulador_interno.h"
#include "tareas_simulador.h"

static atomic_int averia_sensor = SENSOR_NORMAL;
static atomic_bool panel_activo;

void simulador_averia_sensor(averia_sensor_t a)
{
    atomic_store(&averia_sensor, a);
}

averia_sensor_t simulador_averia_sensor_actual(void)
{
    return (averia_sensor_t)atomic_load(&averia_sensor);
}

void simulador_panel(bool activo)
{
    atomic_store(&panel_activo, activo);
}

/* La fuerza que da el sensor, con su avería si la hay. */
static float sensor(float fuerza)
{
    switch ((averia_sensor_t)atomic_load(&averia_sensor)) {
    case SENSOR_CERO:
        return 0.0f;
    case SENSOR_RUIDO: {
        /* Ruido uniforme de ±1 N. */
        float r = (float)(esp_random() % 2001) / 1000.0f - 1.0f;
        return fuerza + r;
    }
    case SENSOR_NORMAL:
    default:
        return fuerza;
    }
}

/* Hace avanzar el modelo cada PERIODO_MODELO_MS, con espera absoluta para
 * que su paso de tiempo sea regular (U3-S5). */
static void tarea_modelo(void *arg)
{
    (void)arg;
    const TickType_t periodo = pdMS_TO_TICKS(PERIODO_MODELO_MS);
    const float dt = PERIODO_MODELO_MS / 1000.0f;
    TickType_t ultimo = xTaskGetTickCount();
    for (;;) {
        xTaskDelayUntil(&ultimo, periodo);
        salida_fuerza_fijar(sensor(modelo_paso(dt)));
    }
}

/* Escribe una línea de estado cada PERIODO_PANEL_MS, si está activo. */
static void tarea_panel(void *arg)
{
    (void)arg;
    const TickType_t periodo = pdMS_TO_TICKS(PERIODO_PANEL_MS);
    TickType_t ultimo = xTaskGetTickCount();
    for (;;) {
        xTaskDelayUntil(&ultimo, periodo);
        if (atomic_load(&panel_activo)) {
            simulador_escribir_estado(true);
        }
    }
}

esp_err_t pinza_simulador_iniciar(const pinza_simulador_config_t *c)
{
    if (c->sda == GPIO_NUM_NC || c->scl == GPIO_NUM_NC || c->fuerza == GPIO_NUM_NC) {
        printf("Faltan pines del simulador en main/pines.h: la pinza simulada no\n"
               "arranca. Hay que escribirlos, compilar y grabar.\n");
        return ESP_ERR_INVALID_ARG;
    }
    modelo_iniciar();
    esp_err_t err = salida_fuerza_iniciar(c->fuerza);
    if (err == ESP_OK) {
        err = esclavo_iniciar(c->puerto_i2c, c->sda, c->scl, c->nucleo);
    }
    if (err != ESP_OK) {
        return err;
    }
    if (xTaskCreatePinnedToCore(tarea_modelo, "modelo", PILA_MODELO, NULL, PRIO_MODELO,
                                NULL, c->nucleo) != pdPASS ||
        xTaskCreatePinnedToCore(tarea_panel, "panel", PILA_PANEL, NULL, PRIO_PANEL, NULL,
                                c->nucleo) != pdPASS) {
        return ESP_ERR_NO_MEM;
    }
    return ESP_OK;
}
