/* estado.c - el estado de la pinza y las medidas. Ver estado.h. */
#include "estado.h"

#include <stdatomic.h>
#include <string.h>

#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

/* Plazo para tomar el mutex. Quien lo retiene solo copia unos datos. */
#define PLAZO_MUTEX pdMS_TO_TICKS(2)

static SemaphoreHandle_t mutex;
static estado_pinza_t estado;
static medidas_t medidas;
static atomic_int modo_actual;
static atomic_uint_fast32_t plazos_vencidos;
static atomic_uint_fast32_t entradas_en_fallo;

const char *modo_nombre(modo_t m)
{
    switch (m) {
    case MODO_ESPERA:    return "ESPERA";
    case MODO_CERRANDO:  return "CERRANDO";
    case MODO_APRETANDO: return "APRETANDO";
    case MODO_ABRIENDO:  return "ABRIENDO";
    case MODO_FALLO:     return "FALLO";
    }
    return "?";
}

void estado_iniciar(void)
{
    mutex = xSemaphoreCreateMutex();
    configASSERT(mutex);
    atomic_store(&modo_actual, MODO_ESPERA);
}

static bool tomar(void)
{
    if (xSemaphoreTake(mutex, PLAZO_MUTEX) == pdTRUE) {
        return true;
    }
    atomic_fetch_add(&plazos_vencidos, 1);
    return false;
}

void estado_publicar(const estado_pinza_t *e)
{
    atomic_store(&modo_actual, e->modo);
    if (tomar()) {
        estado = *e;
        xSemaphoreGive(mutex);
    }
}

modo_t estado_modo(void)
{
    return (modo_t)atomic_load(&modo_actual);
}

void estado_contar_entrada_en_fallo(void)
{
    atomic_fetch_add(&entradas_en_fallo, 1);
}

uint32_t estado_entradas_en_fallo(void)
{
    return (uint32_t)atomic_load(&entradas_en_fallo);
}

bool estado_copiar(estado_pinza_t *e)
{
    if (!tomar()) {
        return false;
    }
    *e = estado;
    xSemaphoreGive(mutex);
    return true;
}

void medidas_anotar(requisito_t r, uint32_t us)
{
    if (!tomar()) {
        return;
    }
    estadistica_t *s = (r == RT1) ? &medidas.rt1 : (r == RT2) ? &medidas.rt2
                     : (r == RT3) ? &medidas.rt3 : (r == RT4) ? &medidas.rt4
                     : &medidas.rt5;
    s->n++;
    s->ultima_us = us;
    if (us > s->peor_us) {
        s->peor_us = us;
    }
    xSemaphoreGive(mutex);
}

void medidas_contar(bool sobrefuerza, bool error_actuador, bool sin_envio)
{
    if (!tomar()) {
        return;
    }
    medidas.sobrefuerzas += sobrefuerza ? 1 : 0;
    medidas.errores_actuador += error_actuador ? 1 : 0;
    medidas.rt1_sin_envio += sin_envio ? 1 : 0;
    xSemaphoreGive(mutex);
}

bool medidas_copiar(medidas_t *m)
{
    if (!tomar()) {
        return false;
    }
    *m = medidas;
    xSemaphoreGive(mutex);
    return true;
}

void medidas_borrar(void)
{
    if (tomar()) {
        memset(&medidas, 0, sizeof medidas);
        xSemaphoreGive(mutex);
    }
}

uint32_t estado_plazos_vencidos(void)
{
    return (uint32_t)atomic_load(&plazos_vencidos);
}
