
/* comandos_control.c - los comandos de la consola para el control de la pinza.
 *
 * La consola no toca la pinza: envía órdenes al lazo por su cola, y lee el
 * estado y las medidas con las funciones de estado.c, que aplican el mutex. */
#include "pinza_control.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "apriete.h"
#include "esp_timer.h"
#include "estado.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "ordenes.h"
#include "requisitos.h"
#include "sdkconfig.h"
#include "tareas_control.h"
#include "telemetria.h"
#include "tiempos.h"
#include "vigilante.h"

/* Taller 4 - P1.
 * La pila de la consola la decide el proyecto que utiliza el componente.
 * Se configura antes de arrancar la tarea de la consola. */
static uint32_t pila_consola;

void pinza_control_configurar_pila_consola(uint32_t pila)
{
    pila_consola = pila;
}

static void enviar(tipo_orden_t tipo, float valor)
{
    orden_t o = { .tipo = tipo, .origen = DESDE_CONSOLA, .valor = valor,
                  .t_origen_us = esp_timer_get_time() };
    if (xQueueSend(cola_ordenes, &o, 0) != pdTRUE) {
        printf("La cola de ordenes esta llena: el lazo no las esta atendiendo.\n");
    }
}

static void cmd_cerrar(const char *args)
{
    (void)args;
    enviar(ORDEN_CERRAR, 0);
}

static void cmd_abrir(const char *args)
{
    (void)args;
    enviar(ORDEN_ABRIR, 0);
}

static void cmd_reconocer(const char *args)
{
    (void)args;
    enviar(ORDEN_RECONOCER, 0);
}

static void cmd_fuerza(const char *args)
{
    char *fin;
    float f = strtof(args, &fin);
    float max = CONFIG_PINZA_FUERZA_MAX_N - 1;
    /* La comparación se escribe al revés para rechazar también NaN, con el
     * que cualquier comparación da falso. Tras el número no puede quedar
     * nada: «7x» no es 7. */
    if (fin == args || *fin != '\0' || !(f >= 0.5f && f <= max)) {
        printf("Uso: ctrl fuerza <N>, entre 0.5 y %.0f\n", max);
        return;
    }
    enviar(ORDEN_FUERZA, f);
}

static void cmd_estado(const char *args)
{
    (void)args;
    estado_pinza_t e;
    if (!estado_copiar(&e)) {
        printf("No se pudo leer el estado.\n");
        return;
    }
    printf("Modo %s%s. Fuerza %.2f N (objetivo %.1f, maxima %d)\n", modo_nombre(e.modo),
           e.sin_objeto ? " (el ultimo cierre no encontro objeto)" : "", e.fuerza_n,
           e.objetivo_n, CONFIG_PINZA_FUERZA_MAX_N);
    printf("Posicion %.2f mm, consigna %.2f mm, corriente %u mA. Alarma %s\n",
           e.posicion_mm, e.consigna_mm, e.corriente_ma,
           vigilante_alarma() ? "ENCENDIDA" : "apagada");
    printf("Plazos del mutex vencidos: %lu\n", (unsigned long)estado_plazos_vencidos());
}

static void cmd_telemetria(const char *args)
{
    if (strcmp(args, "on") == 0) {
        telemetria_activar(true);
    } else if (strcmp(args, "off") == 0) {
        telemetria_activar(false);
    } else {
        printf("Uso: ctrl telemetria on|off\n");
    }
}

static void linea_medida(const char *id, const char *que, const estadistica_t *s,
                         uint32_t max_us)
{
    if (s->n == 0) {
        printf("  %s %-34s sin medidas\n", id, que);
        return;
    }
    printf("  %s %-34s %4lu medidas, ultima %8.1f ms, peor %8.1f ms, limite %6.1f ms: %s\n",
           id, que, (unsigned long)s->n, s->ultima_us / 1000.0, s->peor_us / 1000.0,
           max_us / 1000.0, s->peor_us <= max_us ? "cumple" : "NO CUMPLE");
}

static void cmd_medidas(const char *args)
{
    if (strcmp(args, "borrar") == 0) {
        medidas_borrar();
        printf("Medidas borradas\n");
        return;
    }
    medidas_t m;
    if (!medidas_copiar(&m)) {
        printf("No se pudieron leer las medidas.\n");
        return;
    }
    printf("Requisitos temporales:\n");
    linea_medida("RT1", "sobrefuerza -> deja de cerrar", &m.rt1, RT1_MAX_US);
    linea_medida("RT2", "contacto -> fuerza en la banda", &m.rt2, RT2_MAX_US);
    linea_medida("RT3", "fallo -> alarma", &m.rt3, RT3_MAX_US);
    linea_medida("RT4", "pulsacion -> orden atendida", &m.rt4, RT4_MAX_US);
    linea_medida("RT5", "retraso de la telemetria", &m.rt5, RT5_MAX_US);
    if (m.rt1_sin_envio > 0) {
        printf("  RT1 NO CUMPLE en %lu ciclos con sobrefuerza: la consigna no se pudo enviar\n",
               (unsigned long)m.rt1_sin_envio);
    }
    printf("Ciclos con sobrefuerza: %lu. Ciclos con el actuador sin responder: %lu\n",
           (unsigned long)m.sobrefuerzas, (unsigned long)m.errores_actuador);
}

static void linea_tiempo(const char *nombre, const tiempo_cpu_t *t, uint32_t periodo_ms)
{
    if (t->n == 0) {
        printf("  %-11s sin medidas\n", nombre);
        return;
    }
    printf("  %-11s %6lu activaciones, medio %7.1f us, max %6lu us", nombre,
           (unsigned long)t->n, (double)t->suma_us / t->n, (unsigned long)t->max_us);
    if (periodo_ms > 0) {
        printf(", periodo %3lu ms, max/periodo %5.2f %%\n", (unsigned long)periodo_ms,
               100.0 * t->max_us / (periodo_ms * 1000.0));
    } else {
        printf(", por evento\n");
    }
}

static void cmd_tiempos(const char *args)
{
    if (strcmp(args, "borrar") == 0) {
        tiempos_borrar();
        printf("Tiempos borrados\n");
        return;
    }
    if (*args != '\0') {
        printf("Uso: ctrl tiempos [borrar]\n");
        return;
    }
    tiempo_cpu_t t[N_TAREAS_MEDIDAS];
    tiempos_copiar(t);
    printf("Tiempo de CPU por activacion (sin esperas ni expulsiones):\n");
    linea_tiempo("vigilante", &t[TAREA_VIGILANTE], PERIODO_VIGILANTE_MS);
    linea_tiempo("apriete", &t[TAREA_APRIETE], PERIODO_APRIETE_MS);
    linea_tiempo("pulsador", &t[TAREA_PULSADOR], 0);
    linea_tiempo("telemetria", &t[TAREA_TELEMETRIA], PERIODO_TELEMETRIA_MS);
    double u = 0.0;
    u += t[TAREA_VIGILANTE].max_us / (PERIODO_VIGILANTE_MS * 1000.0);
    u += t[TAREA_APRIETE].max_us / (PERIODO_APRIETE_MS * 1000.0);
    u += t[TAREA_TELEMETRIA].max_us / (PERIODO_TELEMETRIA_MS * 1000.0);
    printf("Suma de max/periodo de las tres periodicas: %.2f %%\n", 100.0 * u);
}

/* ---- Taller 4 - P1: medida de la pila ------------------------------------ */

/* Consulta la marca de agua de una tarea y calcula la mayor cantidad
 * de pila utilizada desde su creación.
 *
 * En ESP-IDF, tanto la pila asignada como la marca de agua se expresan
 * en bytes. Las tareas del control permanecen creadas durante toda
 * la ejecución del programa. */
static void linea_pila(const char *nombre, uint32_t asignada)
{
    TaskHandle_t tarea = xTaskGetHandle(nombre);

    if (tarea == NULL) {
        printf("  %-11s tarea no encontrada\n", nombre);
        return;
    }

    if (asignada == 0) {
        printf("  %-11s pila asignada no configurada\n", nombre);
        return;
    }

    UBaseType_t libre = uxTaskGetStackHighWaterMark(tarea);

    /* Evita calcular una diferencia sin sentido si la configuración
     * no coincide con la pila de la tarea consultada. */
    if (libre > asignada) {
        printf("  %-11s revisar pila asignada\n", nombre);
        return;
    }

    uint32_t usada = asignada - (uint32_t)libre;
    double margen = 100.0 * (double)libre / asignada;

    printf("  %-11s %9lu %12lu %12lu %8.1f %%\n",
           nombre,
           (unsigned long)asignada,
           (unsigned long)libre,
           (unsigned long)usada,
           margen);
}

/* Se ejecuta desde la consola, fuera de las tareas periódicas.
 * No modifica prioridades, periodos ni tamaños de pila. */
static void cmd_pila(const char *args)
{
    (void)args;

    printf("Uso de pila desde el arranque (bytes):\n");
    printf("  %-11s %9s %12s %12s %10s\n",
           "Tarea", "Asignada", "Min. libre", "Max. usada", "Margen");

    linea_pila("vigilante", PILA_VIGILANTE);
    linea_pila("apriete", PILA_APRIETE);
    linea_pila("telemetria", PILA_TELEMETRIA);
    linea_pila("pulsador", PILA_PULSADOR);
    linea_pila("consola", pila_consola);
}

const consola_comando_t pinza_control_comandos[] = {
    { "cerrar", NULL, "Cierra la pinza y aprieta el objeto", cmd_cerrar },
    { "abrir", NULL, "Abre la pinza", cmd_abrir },
    { "reconocer", NULL, "Sale de FALLO. La pinza queda quieta", cmd_reconocer },
    { "fuerza", "<N>", "Cambia la fuerza de apriete", cmd_fuerza },
    { "estado", NULL, "Modo, fuerza, posicion, consigna, corriente y alarma", cmd_estado },
    { "telemetria", "on|off", "Escribe el estado cada 100 ms", cmd_telemetria },
    { "medidas", "[borrar]", "Tiempos medidos de RT1 a RT5", cmd_medidas },
    { "tiempos", "[borrar]", "Tiempo de CPU por activacion de cada tarea", cmd_tiempos },
    { "pila", NULL, "Pila asignada, minima libre, maxima usada y margen", cmd_pila },
};

const size_t pinza_control_n_comandos =
    sizeof pinza_control_comandos / sizeof pinza_control_comandos[0];

#if CONFIG_PINZA_COMANDOS_DE_PRUEBA
/* Los comandos de prueba, solo en la compilación de prueba. */

static void cmd_bloquear(const char *args)
{
    char *fin;
    long ms = strtol(args, &fin, 10);
    if (fin == args || *fin != '\0' || ms < 1 || ms > 1000) {
        printf("Uso: prueba bloquear <ms>, entre 1 y 1000\n");
        return;
    }
    apriete_bloquear((uint32_t)ms);
    printf("El lazo ocupara el procesador %ld ms en su proximo ciclo\n", ms);
}

const consola_comando_t pinza_control_comandos_prueba[] = {
    { "bloquear", "<ms>", "El lazo ocupa el procesador, para ver al vigilante", cmd_bloquear },
};

const size_t pinza_control_n_comandos_prueba =
    sizeof pinza_control_comandos_prueba / sizeof pinza_control_comandos_prueba[0];
#endif
