
/* controlador.c - la placa del control de la pinza.
 *
 * Arranca el control con los pines de pines.h y pone sus comandos en la
 * consola, detrás del prefijo ctrl. Con la opción «Simular la pinza en esta
 * placa», arranca también la pinza simulada, en el otro núcleo y con el otro
 * controlador I2C, y pone sus comandos detrás del prefijo pinza, como en su
 * propia placa. Con la opción «Incluir los comandos de prueba» del
 * componente del control, añade el grupo prueba.
 *
 * Es el único sitio donde el control y la pinza simulada se encuentran: el
 * código de cada uno no sabe nada del otro.
 */
#include <stdio.h>

#include "consola.h"
#include "esp_log.h"
#include "pines.h"
#include "pinza_control.h"
#include "pinza_simulador.h"
#include "sdkconfig.h"
#include "tareas.h"

static void cmd_help(const char *args)
{
    (void)args;
    consola_ayuda();
}

static void cmd_ctrl(const char *args)
{
    consola_grupo("ctrl", pinza_control_comandos, pinza_control_n_comandos, args);
}

#if CONFIG_PINZA_SIMULAR_EN_ESTA_PLACA
static void cmd_pinza(const char *args)
{
    consola_grupo("pinza", pinza_simulador_comandos, pinza_simulador_n_comandos, args);
}
#endif

#if CONFIG_PINZA_COMANDOS_DE_PRUEBA
static void cmd_prueba(const char *args)
{
    consola_grupo("prueba", pinza_control_comandos_prueba, pinza_control_n_comandos_prueba,
                  args);
}
#endif

/* La consola de esta placa: un grupo de comandos por destinatario. */
static const consola_comando_t tabla[] = {
    { "help", NULL, "Lista los grupos de comandos", cmd_help },
    { "ctrl", "<comando>", "Comandos del control. ctrl help los lista", cmd_ctrl },
#if CONFIG_PINZA_SIMULAR_EN_ESTA_PLACA
    { "pinza", "<comando>", "Comandos de la pinza simulada. pinza help los lista", cmd_pinza },
#endif
#if CONFIG_PINZA_COMANDOS_DE_PRUEBA
    { "prueba", "<comando>", "Fallos provocados. prueba help los lista", cmd_prueba },
#endif
};

void app_main(void)
{
#if CONFIG_PINZA_SIMULAR_EN_ESTA_PLACA
    /* La pinza simulada, antes que el control: así el control encuentra una
     * pinza al otro lado del bus desde su primer ciclo. */
    pinza_simulador_config_t sc = {
        .puerto_i2c = 1,
        .sda = PIN_SIM_SDA,
        .scl = PIN_SIM_SCL,
        .fuerza = PIN_SIM_FUERZA,
        .nucleo = NUCLEO_SIMULADOR,
    };
    if (pinza_simulador_iniciar(&sc) != ESP_OK) {
        printf("La pinza simulada no ha arrancado.\n");
        return;
    }
#endif

    pinza_control_config_t pc = {
        .puerto_i2c = 0,
        .sda = PIN_SDA,
        .scl = PIN_SCL,
        .fuerza = PIN_FUERZA,
        .pulsador = PIN_PULSADOR,
        .alarma = PIN_ALARMA,
        .nucleo = NUCLEO_CONTROL,
    };
    if (pinza_control_iniciar(&pc) != ESP_OK) {
        printf("El control de la pinza no ha arrancado.\n");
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

    /* Taller 4 - P1.
     * El comando ctrl pila necesita conocer la pila asignada a la consola.
     * Se comunica antes de arrancar la tarea. */
    pinza_control_configurar_pila_consola(cc.pila);

    ESP_ERROR_CHECK(consola_iniciar(&cc));
    printf("Control de la pinza en marcha%s. help lista los comandos.\n",
#if CONFIG_PINZA_SIMULAR_EN_ESTA_PLACA
           ", con la pinza simulada en esta placa"
#else
           ""
#endif
    );
}
