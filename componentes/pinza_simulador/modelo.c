/* modelo.c - el modelo de la pinza y del objeto. Ver modelo.h.
 *
 * Es un modelo cuasiestático, deliberadamente sencillo:
 *
 *   - Las mordazas van hacia una posición de equilibrio con una velocidad
 *     máxima. Sin objeto, o con la consigna por encima de la anchura del
 *     objeto, el equilibrio es la propia consigna.
 *   - Si la consigna está por debajo de la anchura del objeto, el actuador
 *     empuja contra él. El actuador se comporta como un muelle de rigidez
 *     SIM_RIGIDEZ_POSICION hacia la consigna, y el objeto como un muelle de
 *     rigidez k. El equilibrio está donde las dos fuerzas son iguales, sin
 *     pasar de la fuerza máxima del actuador.
 *   - La fuerza sobre el objeto es k por lo que está comprimido.
 *   - La corriente sube con la fuerza que hace el actuador: la de apretar el
 *     objeto, más el rozamiento mientras las mordazas se mueven.
 */
#include "modelo.h"

#include "freertos/FreeRTOS.h"
#include "pinza_i2c.h"
#include "sdkconfig.h"

static portMUX_TYPE cerrojo = portMUX_INITIALIZER_UNLOCKED;

/* Lo que comparten las tres tareas, bajo el cerrojo. */
static struct {
    uint16_t consigna;
    float anchura_mm;
    float rigidez;
    bool congelado;
    modelo_medida_t medida;
} c;

/* Lo que solo usa la tarea del modelo. */
static float posicion_mm;

void modelo_iniciar(void)
{
    posicion_mm = PINZA_APERTURA_MAX / 100.0f;
    c.consigna = PINZA_APERTURA_MAX;
    c.anchura_mm = CONFIG_SIM_ANCHURA_OBJETO_MM;
    c.rigidez = CONFIG_SIM_RIGIDEZ_OBJETO;
    c.congelado = false;
    c.medida.posicion = PINZA_APERTURA_MAX;
    c.medida.corriente = CONFIG_SIM_CORRIENTE_VACIO_MA;
    c.medida.consigna = PINZA_APERTURA_MAX;
}

float modelo_paso(float dt_s)
{
    /* 1. Copiar lo que se necesita, dentro del cerrojo. */
    taskENTER_CRITICAL(&cerrojo);
    bool congelado = c.congelado;
    float consigna_mm = pinza_mm(c.consigna);
    float w = c.anchura_mm;
    float k = c.rigidez;
    float f_anterior = c.medida.fuerza_n;
    taskEXIT_CRITICAL(&cerrojo);

    if (congelado) {
        return f_anterior;
    }

    /* 2. Calcular, fuera del cerrojo. */
    const float kp = CONFIG_SIM_RIGIDEZ_POSICION;
    const float f_motor_max = CONFIG_SIM_FUERZA_MOTOR_MAX_N;
    float equilibrio = consigna_mm;
    if (w > 0.0f && consigna_mm < w) {
        equilibrio = (k * w + kp * consigna_mm) / (k + kp);
        if (k * (w - equilibrio) > f_motor_max) {
            equilibrio = w - f_motor_max / k;
        }
    }

    float paso = CONFIG_SIM_VELOCIDAD_MAX_MM_S * dt_s;
    float falta = equilibrio - posicion_mm;
    bool moviendose = true;
    if (falta > paso) {
        posicion_mm += paso;
    } else if (falta < -paso) {
        posicion_mm -= paso;
    } else {
        posicion_mm = equilibrio;
        moviendose = false;
    }

    float fuerza = 0.0f;
    if (w > 0.0f && posicion_mm < w) {
        fuerza = k * (w - posicion_mm);
    }
    float f_actuador = fuerza + (moviendose ? CONFIG_SIM_ROZAMIENTO_N : 0.0f);
    float corriente = CONFIG_SIM_CORRIENTE_VACIO_MA + CONFIG_SIM_CORRIENTE_POR_N_MA * f_actuador;

    /* 3. Publicar el resultado, dentro del cerrojo. */
    taskENTER_CRITICAL(&cerrojo);
    c.medida.posicion = pinza_centesimas(posicion_mm);
    c.medida.corriente = (uint16_t)(corriente + 0.5f);
    c.medida.fuerza_n = fuerza;
    c.medida.contador++;
    taskEXIT_CRITICAL(&cerrojo);

    return fuerza;
}

void modelo_fijar_consigna(uint16_t centesimas)
{
    if (centesimas > PINZA_APERTURA_MAX) {
        centesimas = PINZA_APERTURA_MAX;
    }
    taskENTER_CRITICAL(&cerrojo);
    c.consigna = centesimas;
    c.medida.consigna = centesimas;
    taskEXIT_CRITICAL(&cerrojo);
}

void modelo_medida(modelo_medida_t *m)
{
    taskENTER_CRITICAL(&cerrojo);
    *m = c.medida;
    taskEXIT_CRITICAL(&cerrojo);
}

void modelo_fijar_objeto(float anchura_mm, float rigidez_n_mm)
{
    taskENTER_CRITICAL(&cerrojo);
    c.anchura_mm = anchura_mm;
    c.rigidez = rigidez_n_mm;
    taskEXIT_CRITICAL(&cerrojo);
}

void modelo_objeto(float *anchura_mm, float *rigidez_n_mm)
{
    taskENTER_CRITICAL(&cerrojo);
    *anchura_mm = c.anchura_mm;
    *rigidez_n_mm = c.rigidez;
    taskEXIT_CRITICAL(&cerrojo);
}

void modelo_congelar(bool congelar)
{
    taskENTER_CRITICAL(&cerrojo);
    c.congelado = congelar;
    taskEXIT_CRITICAL(&cerrojo);
}

bool modelo_congelado(void)
{
    taskENTER_CRITICAL(&cerrojo);
    bool r = c.congelado;
    taskEXIT_CRITICAL(&cerrojo);
    return r;
}
