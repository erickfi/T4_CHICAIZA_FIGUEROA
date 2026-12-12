/* modelo.h - el modelo de la pinza y del objeto que coge.
 *
 * Una tarea llama a modelo_paso() cada milisegundo. La tarea del esclavo
 * escribe la consigna y lee la medida, y la consola cambia el objeto. Las tres
 * comparten el estado del modelo, que se protege con una sección crítica: son
 * unos pocos números que se copian en microsegundos (U4-S1).
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint16_t posicion;      /* apertura, en centésimas de mm               */
    uint16_t corriente;     /* corriente del actuador, en mA                */
    uint8_t contador;       /* pasos del modelo, módulo 256                 */
    float fuerza_n;         /* fuerza sobre el objeto, en N                 */
    uint16_t consigna;      /* la última consigna recibida                  */
} modelo_medida_t;

void modelo_iniciar(void);

/* Avanza el modelo dt_s segundos. Devuelve la fuerza sobre el objeto, que la
 * tarea del modelo lleva a la salida PWM. */
float modelo_paso(float dt_s);

void modelo_fijar_consigna(uint16_t centesimas);
void modelo_medida(modelo_medida_t *m);

/* Cambia el objeto. anchura_mm 0 es sin objeto. */
void modelo_fijar_objeto(float anchura_mm, float rigidez_n_mm);
void modelo_objeto(float *anchura_mm, float *rigidez_n_mm);

/* Congela el modelo: deja de avanzar y su contador no cambia. Sirve para
 * que el controlador detecte un actuador que ha dejado de responder. */
void modelo_congelar(bool congelar);
bool modelo_congelado(void);
