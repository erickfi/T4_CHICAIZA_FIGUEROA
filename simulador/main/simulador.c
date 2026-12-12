/* simulador.c - la placa que simula la pinza (hardware en el lazo).
 *
 * Esta placa no es el sistema que se analiza: es la planta. Hace de
 * controlador hardware del actuador (esclavo I2C) y de sensor de fuerza
 * (salida PWM y filtro RC), para que la placa del control trabaje como lo
 * haría con una pinza real. Su consola es el panel de la pinza: muestra su
 * estado y provoca averías, con los comandos detrás del prefijo pinza.
 */
#include <stdio.h>

#include "consola.h"
#include "esp_log.h"
#include "pines.h"
#include "pinza_simulador.h"
#include "tareas.h"

static void cmd_help(const char *args)
{
    (void)args;
    consola_ayuda();
}

static void cmd_pinza(const char *args)
{
    consola_grupo("pinza", pinza_simulador_comandos, pinza_simulador_n_comandos, args);
}

/* Los comandos de la pinza llevan el prefijo pinza, como en la placa del
 * control cuando la pinza se simula allí: una orden a la pinza se escribe
 * igual en las dos configuraciones. */
static const consola_comando_t tabla[] = {
    { "help", NULL, "Lista los grupos de comandos", cmd_help },
    { "pinza", "<comando>", "Comandos de la pinza simulada. pinza help los lista", cmd_pinza },
};

void app_main(void)
{
    pinza_simulador_config_t sc = {
        .puerto_i2c = 0,
        .sda = PIN_SDA,
        .scl = PIN_SCL,
        .fuerza = PIN_FUERZA,
        .nucleo = NUCLEO_SIMULADOR,
    };
    /* Sin la pinza simulada en marcha, sus comandos darían datos falsos: la
     * consola solo arranca si ella ha arrancado. */
    if (pinza_simulador_iniciar(&sc) != ESP_OK) {
        printf("La pinza simulada no ha arrancado.\n");
        return;
    }

    consola_config_t cc = {
        .puerto = 0,
        .largo_maximo = 64,
        .tabla = tabla,
        .n_comandos = sizeof tabla / sizeof tabla[0],
        .prioridad = PRIO_CONSOLA,
        .nucleo = NUCLEO_CONSOLA,
        .pila = PILA_CONSOLA,
    };
    ESP_ERROR_CHECK(consola_iniciar(&cc));
    printf("Pinza simulada en marcha. help lista los comandos.\n");
}
