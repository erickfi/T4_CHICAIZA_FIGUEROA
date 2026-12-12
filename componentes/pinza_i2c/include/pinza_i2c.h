/* pinza_i2c.h - lo que el control y la pinza simulada tienen que acordar.
 *
 * Es el «contrato» entre las dos partes: la dirección I2C del controlador del
 * actuador, sus registros, el formato de cada dato y la escala del sensor de
 * fuerza. Está en un solo sitio para que las dos partes no puedan discrepar:
 * si se cambia algo aquí, se recompilan los dos proyectos.
 *
 * En un sistema real, este fichero se escribiría a partir de la hoja de datos
 * del controlador y del sensor. Aquí las cifras son decisiones del ejemplo.
 */
#pragma once

#include <stdint.h>

/* ---- El bus ------------------------------------------------------------- */

/* Dirección de 7 bits del controlador del actuador. Distinta de las del
 * BME280 (0x76 y 0x77), por si se cuelga del mismo bus. */
#define PINZA_I2C_DIRECCION     0x2A

/* Velocidad del bus. 100 kHz es el modo estándar: con las resistencias de
 * pull-up internas y cables de protoboard no conviene ir más deprisa. */
#define PINZA_I2C_VELOCIDAD_HZ  100000

/* ---- Los registros ------------------------------------------------------ */

/* Escritura: [PINZA_REG_CONSIGNA, byte bajo, byte alto].
 * La consigna de posición, en centésimas de milímetro de apertura:
 * 0 es la pinza cerrada del todo y PINZA_APERTURA_MAX, abierta del todo. */
#define PINZA_REG_CONSIGNA      0x01

/* Lectura: se escribe [PINZA_REG_MEDIDA] y se leen PINZA_LARGO_MEDIDA bytes,
 * con inicio repetido entre las dos partes (i2c_master_transmit_receive):
 *   bytes 0 y 1: posición actual, en centésimas de mm, byte bajo primero
 *   bytes 2 y 3: corriente consumida, en mA, byte bajo primero
 *   byte 4:      contador que el controlador incrementa en cada paso de su
 *                modelo. Si no cambia entre lecturas, el controlador no avanza */
#define PINZA_REG_MEDIDA        0x10
#define PINZA_LARGO_MEDIDA      5

/* Apertura máxima de las mordazas: 80,00 mm. */
#define PINZA_APERTURA_MAX      8000

/* ---- El sensor de fuerza ------------------------------------------------ */

/* El sensor da una tensión proporcional a la fuerza: 125 mV por newton, de
 * 0 a 20 N, es decir, de 0 a 2500 mV. Queda dentro del rango de medida del
 * ADC del ESP32-S3 con atenuación de 12 dB, de 0 a 2900 mV según su hoja de
 * características. */
#define PINZA_SENSOR_MV_POR_N   125
#define PINZA_SENSOR_F_MAX_N    20

/* Conversiones de las unidades del bus a unidades de trabajo. */
static inline float pinza_mm(uint16_t centesimas)
{
    return centesimas / 100.0f;
}

static inline uint16_t pinza_centesimas(float mm)
{
    if (mm < 0.0f) {
        mm = 0.0f;
    }
    if (mm > PINZA_APERTURA_MAX / 100.0f) {
        mm = PINZA_APERTURA_MAX / 100.0f;
    }
    return (uint16_t)(mm * 100.0f + 0.5f);
}
