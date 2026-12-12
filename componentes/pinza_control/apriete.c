/* apriete.c - el lazo de apriete. Ver apriete.h.
 *
 * Cada PERIODO_APRIETE_MS, con espera absoluta (U3-S5):
 *   1. Toma el instante de la muestra y lee la fuerza (ADC), y la posición y
 *      la corriente (I2C).
 *   2. Saca de la cola las órdenes que hayan llegado, sin esperar.
 *   3. Comprueba la sobrefuerza: si la fuerza o la corriente pasan de su
 *      máximo, deja de cerrar en este mismo ciclo (RT1).
 *   4. Ejecuta la máquina de estados, que calcula la consigna de posición.
 *   5. Envía la consigna, informa al vigilante y publica el estado.
 *
 * Es la única tarea que habla con el actuador y con el ADC, y la única que
 * cambia el modo de la pinza.
 */
#include "apriete.h"

#include <math.h>

#include "actuador.h"
#include "esp_check.h"
#include "esp_timer.h"
#include "estado.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "ordenes.h"
#include "pinza_i2c.h"
#include "requisitos.h"
#include "sdkconfig.h"
#include "sensor_fuerza.h"
#include "tareas_control.h"
#include "tiempos.h"
#include "vigilante.h"

/* ---- Parámetros, en unidades de trabajo ---------------------------------- */

#define PERIODO_S       (PERIODO_APRIETE_MS / 1000.0f)
#define APERTURA_MM     (PINZA_APERTURA_MAX / 100.0f)
#define F_MAX_N         ((float)CONFIG_PINZA_FUERZA_MAX_N)
#define F_CONTACTO_N    (CONFIG_PINZA_FUERZA_CONTACTO_DN / 10.0f)
#define PASO_APROX_MM   (CONFIG_PINZA_VELOCIDAD_APROX_MM_S * PERIODO_S)
#define GANANCIA_MM_N   (CONFIG_PINZA_GANANCIA_UM_POR_N / 1000.0f)

/* Lo más que se mueve la consigna en un ciclo del lazo de fuerza: el mismo
 * paso que en la aproximación. */
#define PASO_MAX_MM     PASO_APROX_MM

/* Cuánto se abre la consigna sobre la posición medida al detectar una
 * sobrefuerza. */
#define RETROCESO_MM    0.5f

/* Banda de la fuerza alrededor del objetivo que se da por alcanzada (RT2). */
#define BANDA           0.10f

/* Margen para dar por llegada la apertura máxima o la posición cero. */
#define TOLERANCIA_MM   0.10f

/* ---- Estado del lazo: solo lo toca esta tarea ---------------------------- */

static estado_pinza_t e;
static int64_t t_entrada_fallo_us;
static int64_t t_contacto_us;
static bool esperando_banda;
static uint8_t contador_anterior;
static bool primera_lectura = true;

#if CONFIG_PINZA_COMANDOS_DE_PRUEBA
#include <stdatomic.h>

/* Fallo provocado con el comando prueba bloquear: milisegundos que el lazo
 * se quedará ocupando el procesador al empezar su próximo ciclo. Solo
 * existe en la compilación de prueba. */
static atomic_uint_fast32_t bloqueo_ms;

void apriete_bloquear(uint32_t ms)
{
    atomic_store(&bloqueo_ms, ms);
}
#endif

/* ---- Órdenes ------------------------------------------------------------- */

static void atender(const orden_t *o)
{
    if (o->origen == DESDE_PULSADOR) {
        medidas_anotar(RT4, (uint32_t)(esp_timer_get_time() - o->t_origen_us));
    }

    switch (o->tipo) {
    case ORDEN_FALLO:
        if (e.modo != MODO_FALLO) {
            e.modo = MODO_FALLO;
            e.consigna_mm = e.posicion_mm;
            t_entrada_fallo_us = esp_timer_get_time();
            esperando_banda = false;
            estado_contar_entrada_en_fallo();
        }
        break;
    case ORDEN_RECONOCER:
        /* Solo vale un reconocimiento dado después de entrar en FALLO. Uno
         * que ya esperaba en la cola se refiere a un fallo anterior. */
        if (e.modo == MODO_FALLO && o->t_origen_us > t_entrada_fallo_us) {
            e.modo = MODO_ESPERA;
        }
        break;
    case ORDEN_FUERZA:
        e.objetivo_n = o->valor;
        break;
    case ORDEN_CERRAR:
        if (e.modo == MODO_ESPERA || e.modo == MODO_ABRIENDO) {
            e.modo = MODO_CERRANDO;
            e.sin_objeto = false;
            /* La aproximación empieza desde donde está la pinza. */
            e.consigna_mm = e.posicion_mm;
        }
        break;
    case ORDEN_ABRIR:
        if (e.modo != MODO_FALLO) {
            e.modo = MODO_ABRIENDO;
            esperando_banda = false;
        }
        break;
    }
}

/* ---- Máquina de estados -------------------------------------------------- */

static void paso_maquina(int64_t t_muestra_us)
{
    switch (e.modo) {
    case MODO_ESPERA:
    case MODO_FALLO:
        /* Quieta: la consigna no cambia. */
        break;

    case MODO_CERRANDO: {
        bool contacto = e.fuerza_n >= F_CONTACTO_N ||
                        e.corriente_ma >= CONFIG_PINZA_CORRIENTE_CONTACTO_MA;
        if (contacto) {
            e.modo = MODO_APRETANDO;
            e.consigna_mm = e.posicion_mm;
            t_contacto_us = t_muestra_us;
            esperando_banda = true;
        } else if (e.posicion_mm <= TOLERANCIA_MM) {
            /* Cerrada del todo sin tocar nada: no había objeto. */
            e.modo = MODO_ESPERA;
            e.sin_objeto = true;
        } else {
            e.consigna_mm = fmaxf(0.0f, e.consigna_mm - PASO_APROX_MM);
        }
        break;
    }

    case MODO_APRETANDO: {
        /* Lazo de fuerza: si falta fuerza, la consigna cierra, y si sobra,
         * abre. Es un integrador: la consigna acumula las correcciones. */
        float error = e.objetivo_n - e.fuerza_n;
        float paso = GANANCIA_MM_N * error;
        paso = fminf(fmaxf(paso, -PASO_MAX_MM), PASO_MAX_MM);
        e.consigna_mm = fminf(fmaxf(e.consigna_mm - paso, 0.0f), APERTURA_MM);

        /* RT2: se anota al entrar en la banda o, si no entra, al pasar el
         * plazo, para que un incumplimiento también quede medido. */
        uint32_t desde_contacto = (uint32_t)(t_muestra_us - t_contacto_us);
        if (esperando_banda &&
            (fabsf(error) <= BANDA * e.objetivo_n || desde_contacto > RT2_MAX_US)) {
            medidas_anotar(RT2, desde_contacto);
            esperando_banda = false;
        }
        break;
    }

    case MODO_ABRIENDO:
        e.consigna_mm = APERTURA_MM;
        if (e.posicion_mm >= APERTURA_MM - TOLERANCIA_MM) {
            e.modo = MODO_ESPERA;
        }
        break;
    }
}

/* ---- La tarea ------------------------------------------------------------ */

static void tarea_apriete(void *arg)
{
    (void)arg;
    const TickType_t periodo = pdMS_TO_TICKS(PERIODO_APRIETE_MS);
    TickType_t ultimo = xTaskGetTickCount();

    for (;;) {
        xTaskDelayUntil(&ultimo, periodo);
        tiempos_activacion(TAREA_APRIETE);

#if CONFIG_PINZA_COMANDOS_DE_PRUEBA
        /* Fallo provocado, solo en la compilación de prueba: el lazo ocupa
         * el procesador sin ceder. Las tareas de menos prioridad no se
         * ejecutan. El vigilante, que tiene más, sí. */
        uint32_t bloqueo = atomic_exchange(&bloqueo_ms, 0);
        if (bloqueo > 0) {
            int64_t fin = esp_timer_get_time() + (int64_t)bloqueo * 1000;
            while (esp_timer_get_time() < fin) {
            }
        }
#endif

        /* 1. Medir. */
        int64_t t_muestra = esp_timer_get_time();
        float f;
        if (sensor_fuerza_leer(&f)) {
            e.fuerza_n = f;
        }
        /* El actuador responde bien si la transacción I2C termina sin error
         * y su contador ha avanzado. */
        actuador_medida_t m;
        bool actuador_ok = actuador_leer(&m) == ESP_OK;
        if (actuador_ok) {
            /* Si el contador del actuador no ha cambiado, el actuador no ha
             * avanzado desde la lectura anterior: también es un fallo. */
            actuador_ok = primera_lectura || m.contador != contador_anterior;
            contador_anterior = m.contador;
            primera_lectura = false;
            e.posicion_mm = pinza_mm(m.posicion);
            e.corriente_ma = m.corriente;
        }
        vigilante_actuador(actuador_ok);

        /* 2. Órdenes. */
        orden_t o;
        while (xQueueReceive(cola_ordenes, &o, 0) == pdTRUE) {
            atender(&o);
        }

        /* 3. Sobrefuerza, en cualquier modo. */
        bool sobrefuerza = e.fuerza_n > F_MAX_N ||
                           e.corriente_ma > CONFIG_PINZA_CORRIENTE_MAX_MA;

        /* 4. Máquina de estados. La sobrefuerza tiene la última palabra:
         * pase lo que pase, la consigna no queda por debajo de la posición
         * medida más el retroceso. */
        paso_maquina(t_muestra);
        if (sobrefuerza) {
            e.consigna_mm = fminf(fmaxf(e.consigna_mm, e.posicion_mm + RETROCESO_MM),
                                  APERTURA_MM);
        }

        /* 5. Actuar, informar y publicar. */
        bool enviada = false;
        if (actuador_ok) {
            enviada = actuador_consigna(pinza_centesimas(e.consigna_mm)) == ESP_OK;
        }
        if (sobrefuerza && enviada) {
            medidas_anotar(RT1, (uint32_t)(esp_timer_get_time() - t_muestra));
        }
        medidas_contar(sobrefuerza, !actuador_ok, sobrefuerza && !enviada);
        vigilante_latido();
        estado_publicar(&e);
    }
}

esp_err_t apriete_iniciar(int nucleo)
{
    e.modo = MODO_ESPERA;
    e.objetivo_n = CONFIG_PINZA_FUERZA_OBJETIVO_N;
    e.posicion_mm = APERTURA_MM;
    e.consigna_mm = APERTURA_MM;
    estado_publicar(&e);

    BaseType_t ok = xTaskCreatePinnedToCore(tarea_apriete, "apriete", PILA_APRIETE, NULL,
                                            PRIO_APRIETE, NULL, nucleo);
    return ok == pdPASS ? ESP_OK : ESP_ERR_NO_MEM;
}
