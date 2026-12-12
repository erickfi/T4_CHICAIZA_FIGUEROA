/* comandos_simulador.c - los comandos de la consola del simulador: cambiar el
 * objeto y provocar averías.
 *
 * La consola no toca el modelo ni el bus directamente: llama a las funciones
 * de modelo.c y esclavo.c, que son las que aplican la protección. */
#include "pinza_simulador.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "esclavo.h"
#include "modelo.h"
#include "pinza_i2c.h"
#include "simulador_interno.h"

static const char *nombre_sensor(averia_sensor_t a)
{
    switch (a) {
    case SENSOR_CERO:  return "a 0 V";
    case SENSOR_RUIDO: return "con ruido";
    default:           return "normal";
    }
}

void simulador_escribir_estado(bool una_linea)
{
    modelo_medida_t m;
    modelo_medida(&m);
    float w, k;
    modelo_objeto(&w, &k);
    if (una_linea) {
        printf("SIM | pos %5.2f mm | cons %5.2f mm | I %3u mA | F %5.2f N | objeto %4.1f mm"
               " %5.1f N/mm | sensor %s%s\n",
               pinza_mm(m.posicion), pinza_mm(m.consigna), m.corriente, m.fuerza_n, w, k,
               nombre_sensor(simulador_averia_sensor_actual()),
               modelo_congelado() ? " | CONGELADO" : "");
        return;
    }
    uint32_t esc, lec, rech;
    esclavo_cuentas(&esc, &lec, &rech);
    printf("Posicion %.2f mm, consigna %.2f mm, corriente %u mA, fuerza %.2f N\n",
           pinza_mm(m.posicion), pinza_mm(m.consigna), m.corriente, m.fuerza_n);
    if (w > 0.0f) {
        printf("Objeto de %.1f mm y %.1f N/mm. ", w, k);
    } else {
        printf("Sin objeto. ");
    }
    printf("Sensor %s. Modelo %s, contador %u\n",
           nombre_sensor(simulador_averia_sensor_actual()),
           modelo_congelado() ? "CONGELADO" : "en marcha", m.contador);
    printf("Bus: %lu consignas recibidas, %lu medidas enviadas, %lu escrituras rechazadas\n",
           (unsigned long)esc, (unsigned long)lec, (unsigned long)rech);
}

static void cmd_estado(const char *args)
{
    (void)args;
    simulador_escribir_estado(false);
}

static void cmd_objeto(const char *args)
{
    char *fin;
    float w = strtof(args, &fin);
    if (fin == args || !(w >= 0.0f && w < PINZA_APERTURA_MAX / 100.0f)) {
        printf("Uso: pinza objeto <anchura en mm> [rigidez en N/mm]. Anchura 0: sin objeto.\n");
        return;
    }
    float w_anterior, k;
    modelo_objeto(&w_anterior, &k);
    if (w > 0.0f) {
        char *fin2;
        float k_nueva = strtof(fin, &fin2);
        while (*fin2 == ' ' || *fin2 == '\t') {
            fin2++;
        }
        if (fin2 != fin && *fin2 == '\0') {
            if (!(k_nueva > 0.0f)) {
                printf("La rigidez tiene que ser positiva.\n");
                return;
            }
            k = k_nueva;
        } else if (*fin2 != '\0') {
            printf("Uso: pinza objeto <anchura en mm> [rigidez en N/mm].\n");
            return;
        }
    }
    modelo_fijar_objeto(w, k);
    if (w > 0.0f) {
        printf("Objeto de %.1f mm y %.1f N/mm\n", w, k);
    } else {
        printf("Sin objeto\n");
    }
}

static void cmd_congelar(const char *args)
{
    if (strcmp(args, "on") == 0) {
        modelo_congelar(true);
        printf("Actuador congelado: deja de avanzar y su contador no cambia\n");
    } else if (strcmp(args, "off") == 0) {
        modelo_congelar(false);
        printf("Actuador en marcha\n");
    } else {
        printf("Uso: pinza congelar on|off\n");
    }
}

static void cmd_sensor(const char *args)
{
    if (strcmp(args, "normal") == 0) {
        simulador_averia_sensor(SENSOR_NORMAL);
    } else if (strcmp(args, "cero") == 0) {
        simulador_averia_sensor(SENSOR_CERO);
    } else if (strcmp(args, "ruido") == 0) {
        simulador_averia_sensor(SENSOR_RUIDO);
    } else {
        printf("Uso: pinza sensor normal|cero|ruido\n");
        return;
    }
    printf("Sensor de fuerza %s\n", nombre_sensor(simulador_averia_sensor_actual()));
}

static void cmd_panel(const char *args)
{
    if (strcmp(args, "on") == 0) {
        simulador_panel(true);
    } else if (strcmp(args, "off") == 0) {
        simulador_panel(false);
    } else {
        printf("Uso: pinza panel on|off\n");
    }
}

const consola_comando_t pinza_simulador_comandos[] = {
    { "estado", NULL, "Posicion, corriente, fuerza, objeto, averias y bus", cmd_estado },
    { "panel", "on|off", "Escribe el estado cada 500 ms", cmd_panel },
    { "objeto", "<mm> [N/mm]", "Cambia el objeto. Anchura 0: sin objeto", cmd_objeto },
    { "congelar", "on|off", "Averia: el actuador deja de avanzar", cmd_congelar },
    { "sensor", "normal|cero|ruido", "Averia del sensor de fuerza", cmd_sensor },
};

const size_t pinza_simulador_n_comandos =
    sizeof pinza_simulador_comandos / sizeof pinza_simulador_comandos[0];
