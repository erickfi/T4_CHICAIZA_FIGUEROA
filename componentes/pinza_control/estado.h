/* estado.h - el estado de la pinza y las medidas de los requisitos.
 *
 * Lo escribe el lazo de apriete y lo leen la telemetría y la consola. Son
 * varios datos que tienen que leerse juntos, así que van bajo un mutex, que
 * siempre se toma con plazo (U4-S2). Quien lo retiene solo copia unos pocos
 * números: el plazo no debería vencer nunca, y si vence se cuenta.
 *
 * El modo se publica además en una variable atómica, porque el vigilante y
 * el pulsador lo consultan a menudo y solo necesitan ese dato.
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    MODO_ESPERA,        /* quieta, sin orden pendiente          */
    MODO_CERRANDO,      /* acercándose al objeto                */
    MODO_APRETANDO,     /* lazo de fuerza                       */
    MODO_ABRIENDO,      /* volviendo a la apertura máxima       */
    MODO_FALLO,         /* el vigilante ha detectado un fallo   */
} modo_t;

const char *modo_nombre(modo_t m);

typedef struct {
    modo_t modo;
    float fuerza_n;         /* medida por el sensor                 */
    float objetivo_n;       /* la fuerza de apriete                 */
    float posicion_mm;      /* medida por el actuador               */
    float consigna_mm;      /* la última enviada                    */
    uint16_t corriente_ma;  /* medida por el actuador               */
    bool sin_objeto;        /* el último cierre no encontró objeto  */
} estado_pinza_t;

/* Una estadística de tiempos: cuántas medidas, la última y la peor. */
typedef struct {
    uint32_t n;
    uint32_t ultima_us;
    uint32_t peor_us;
} estadistica_t;

typedef struct {
    estadistica_t rt1;      /* muestra con sobrefuerza → consigna enviada   */
    estadistica_t rt2;      /* contacto → fuerza dentro de la banda         */
    estadistica_t rt3;      /* fallo → alarma encendida                     */
    estadistica_t rt4;      /* pulsación → orden atendida por el lazo       */
    estadistica_t rt5;      /* retraso de cada línea de telemetría          */
    uint32_t rt1_sin_envio; /* sobrefuerzas en ciclos en que la consigna
                               no se pudo enviar: RT1 incumplido     */
    uint32_t sobrefuerzas;
    uint32_t errores_actuador;
} medidas_t;

void estado_iniciar(void);

/* Las escribe solo el lazo de apriete. */
void estado_publicar(const estado_pinza_t *e);
modo_t estado_modo(void);

/* Veces que el lazo ha entrado en FALLO. Lo cuenta el lazo y lo consulta el
 * vigilante, para saber si el lazo ha pasado por FALLO desde que encendió la
 * alarma aunque no haya llegado a verlo en FALLO en una de sus muestras. */
void estado_contar_entrada_en_fallo(void);
uint32_t estado_entradas_en_fallo(void);

/* Para la telemetría y la consola: una copia coherente. */
bool estado_copiar(estado_pinza_t *e);

/* Anota una medida de tiempo, en microsegundos, en la estadística indicada.
 * La llaman el lazo, el vigilante y la telemetría, cada uno la suya. */
typedef enum { RT1, RT2, RT3, RT4, RT5 } requisito_t;
void medidas_anotar(requisito_t r, uint32_t us);
void medidas_contar(bool sobrefuerza, bool error_actuador, bool sin_envio);
bool medidas_copiar(medidas_t *m);
void medidas_borrar(void);

/* Veces que no se pudo tomar el mutex dentro de su plazo. */
uint32_t estado_plazos_vencidos(void);
