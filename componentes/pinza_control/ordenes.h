/* ordenes.h - las órdenes que recibe el lazo de apriete.
 *
 * Llegan por una cola desde el pulsador, la consola y el vigilante. El lazo es
 * su único consumidor: en cada ciclo saca las que haya, sin esperar. Cada
 * orden lleva el instante en que se originó, para medir cuánto tarda en
 * atenderse (requisito RT4).
 */
#pragma once

#include <stdint.h>
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

typedef enum {
    ORDEN_CERRAR,
    ORDEN_ABRIR,
    ORDEN_FUERZA,       /* valor: la fuerza objetivo, en N              */
    ORDEN_RECONOCER,    /* sale de FALLO, quieta donde está             */
    ORDEN_FALLO,        /* la envía el vigilante                        */
} tipo_orden_t;

typedef enum { DESDE_PULSADOR, DESDE_CONSOLA, DESDE_VIGILANTE } origen_t;

typedef struct {
    tipo_orden_t tipo;
    origen_t origen;
    float valor;
    int64_t t_origen_us;    /* esp_timer_get_time() al originarse      */
} orden_t;

#define LARGO_COLA_ORDENES  4

/* La cola la crea pinza_control.c antes que las tareas que la usan. */
extern QueueHandle_t cola_ordenes;
