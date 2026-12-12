/* pinza_control.c - el arranque del control de la pinza. Ver pinza_control.h.
 *
 * Crea primero lo que las tareas van a usar (el estado, la cola de órdenes,
 * el actuador y el sensor) y después las tareas, empezando por el lazo de
 * apriete, al que vigila el vigilante.
 */
#include "pinza_control.h"

#include <stdio.h>

#include "actuador.h"
#include "apriete.h"
#include "estado.h"
#include "ordenes.h"
#include "pulsador.h"
#include "sensor_fuerza.h"
#include "telemetria.h"
#include "vigilante.h"

QueueHandle_t cola_ordenes;

esp_err_t pinza_control_iniciar(const pinza_control_config_t *c)
{
    if (c->sda == GPIO_NUM_NC || c->scl == GPIO_NUM_NC || c->fuerza == GPIO_NUM_NC ||
        c->pulsador == GPIO_NUM_NC || c->alarma == GPIO_NUM_NC) {
        printf("Faltan pines del control en main/pines.h: la pinza no arranca.\n"
               "Hay que escribirlos, compilar y grabar.\n");
        return ESP_ERR_INVALID_ARG;
    }

    estado_iniciar();
    cola_ordenes = xQueueCreate(LARGO_COLA_ORDENES, sizeof(orden_t));
    if (cola_ordenes == NULL) {
        return ESP_ERR_NO_MEM;
    }
    if (actuador_iniciar(c->puerto_i2c, c->sda, c->scl) != ESP_OK) {
        printf("No se pudo iniciar el bus I2C del control: hay que revisar sus pines.\n");
        return ESP_FAIL;
    }
    if (sensor_fuerza_iniciar(c->fuerza) != ESP_OK) {
        printf("No se pudo iniciar el sensor de fuerza: su pin tiene que ser del\n"
               "ADC1, y el chip tiene que tener la calibracion del ADC grabada.\n");
        return ESP_FAIL;
    }

    esp_err_t err = apriete_iniciar(c->nucleo);
    if (err == ESP_OK) {
        err = vigilante_iniciar(c->alarma, c->nucleo);
    }
    if (err == ESP_OK) {
        err = pulsador_iniciar(c->pulsador, c->nucleo);
    }
    if (err == ESP_OK) {
        err = telemetria_iniciar(c->nucleo);
    }
    return err;
}
