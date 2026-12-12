/* esclavo.c - el controlador del actuador, visto desde el bus. Ver esclavo.h.
 *
 * El controlador de esclavo de ESP-IDF avisa con dos retrollamadas, que se
 * ejecutan en la rutina de interrupción del I2C:
 *
 *   on_receive  el maestro ha escrito unos bytes: un registro y sus datos.
 *   on_request  el maestro empieza una lectura. Mientras la tarea no
 *               prepara los datos, el esclavo retiene la línea de reloj y
 *               el maestro espera.
 *
 * Como en cualquier rutina de interrupción, lo que se hace en ellas es lo
 * mínimo: copiar lo recibido y avisar a una tarea por una cola (U4-S5). La
 * tarea es la que habla con el modelo y prepara los datos. Es el mismo
 * esquema que el ejemplo i2c_slave_network_sensor de ESP-IDF.
 */
#include "esclavo.h"

#include <stdatomic.h>
#include <string.h>

#include "driver/i2c_slave.h"
#include "esp_check.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "modelo.h"
#include "pinza_i2c.h"
#include "tareas_simulador.h"

static const char *TAG = "esclavo";

typedef enum { EV_ESCRITURA, EV_PETICION } tipo_evento_t;

typedef struct {
    tipo_evento_t tipo;
    uint8_t datos[3];       /* lo escrito: registro y hasta dos bytes      */
    uint8_t largo;
} evento_t;

static i2c_slave_dev_handle_t esclavo;
static QueueHandle_t cola;

/* Las escribe solo la tarea del esclavo y las lee la consola. */
static atomic_uint_fast32_t n_escrituras;
static atomic_uint_fast32_t n_lecturas;
static atomic_uint_fast32_t n_rechazadas;

/* ---- En la rutina de interrupción ---------------------------------------- */

static bool al_recibir(i2c_slave_dev_handle_t h, const i2c_slave_rx_done_event_data_t *d,
                       void *arg)
{
    (void)h;
    (void)arg;
    evento_t e = { .tipo = EV_ESCRITURA };
    if (d->length > sizeof e.datos) {
        e.largo = 0;    /* más larga que cualquier escritura válida */
    } else {
        e.largo = (uint8_t)d->length;
        memcpy(e.datos, d->buffer, e.largo);
    }
    BaseType_t despierta = pdFALSE;
    xQueueSendFromISR(cola, &e, &despierta);
    return despierta == pdTRUE;
}

static bool al_pedir(i2c_slave_dev_handle_t h, const i2c_slave_request_event_data_t *d,
                     void *arg)
{
    (void)h;
    (void)d;
    (void)arg;
    evento_t e = { .tipo = EV_PETICION };
    BaseType_t despierta = pdFALSE;
    xQueueSendFromISR(cola, &e, &despierta);
    return despierta == pdTRUE;
}

/* ---- En la tarea --------------------------------------------------------- */

static void atender_escritura(const evento_t *e)
{
    if (e->largo == 3 && e->datos[0] == PINZA_REG_CONSIGNA) {
        uint16_t consigna = (uint16_t)(e->datos[1] | (e->datos[2] << 8));
        modelo_fijar_consigna(consigna);
        atomic_fetch_add(&n_escrituras, 1);
    } else if (e->largo == 1 && e->datos[0] == PINZA_REG_MEDIDA) {
        /* Es la primera mitad de una lectura: el maestro elige el registro
         * y, tras el inicio repetido, lee. Lo atiende al_pedir. */
    } else {
        atomic_fetch_add(&n_rechazadas, 1);
    }
}

static void atender_peticion(void)
{
    modelo_medida_t m;
    modelo_medida(&m);
    uint8_t datos[PINZA_LARGO_MEDIDA] = {
        (uint8_t)(m.posicion & 0xFF), (uint8_t)(m.posicion >> 8),
        (uint8_t)(m.corriente & 0xFF), (uint8_t)(m.corriente >> 8),
        m.contador,
    };
    /* No se vacía antes la FIFO con i2c_slave_reset_tx_fifo(): esa función
     * reinicia también la máquina de estados del controlador I2C, y aquí el
     * maestro está a mitad de la lectura, con SCL retenido. Con la llamada
     * aquí, en la prueba en placa el control recibía 0xFF en todos los bytes. */
    uint32_t escritos = 0;
    esp_err_t err = i2c_slave_write(esclavo, datos, sizeof datos, &escritos, 10);
    if (err == ESP_OK && escritos == sizeof datos) {
        atomic_fetch_add(&n_lecturas, 1);
    } else {
        ESP_LOGW(TAG, "no se pudo preparar la medida: %s", esp_err_to_name(err));
    }
}

static void tarea_esclavo(void *arg)
{
    (void)arg;
    for (;;) {
        evento_t e;
        xQueueReceive(cola, &e, portMAX_DELAY);
        if (e.tipo == EV_ESCRITURA) {
            atender_escritura(&e);
        } else {
            atender_peticion();
        }
    }
}

esp_err_t esclavo_iniciar(int puerto, gpio_num_t sda, gpio_num_t scl, int nucleo)
{
    cola = xQueueCreate(8, sizeof(evento_t));
    ESP_RETURN_ON_FALSE(cola, ESP_ERR_NO_MEM, TAG, "sin memoria para la cola");

    i2c_slave_config_t cfg = {
        .i2c_port = puerto,
        .sda_io_num = sda,
        .scl_io_num = scl,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .send_buf_depth = 32,
        .receive_buf_depth = 32,
        .slave_addr = PINZA_I2C_DIRECCION,
        .addr_bit_len = I2C_ADDR_BIT_LEN_7,
        /* Las resistencias de pull-up internas, por si el montaje no lleva
         * externas. Ver la tabla de montaje del README. */
        .flags.enable_internal_pullup = 1,
    };
    ESP_RETURN_ON_ERROR(i2c_new_slave_device(&cfg, &esclavo), TAG, "esclavo I2C");

    i2c_slave_event_callbacks_t cbs = {
        .on_receive = al_recibir,
        .on_request = al_pedir,
    };
    ESP_RETURN_ON_ERROR(i2c_slave_register_event_callbacks(esclavo, &cbs, NULL), TAG,
                        "retrollamadas del esclavo");

    BaseType_t ok = xTaskCreatePinnedToCore(tarea_esclavo, "esclavo", PILA_ESCLAVO, NULL,
                                            PRIO_ESCLAVO, NULL, nucleo);
    ESP_RETURN_ON_FALSE(ok == pdPASS, ESP_ERR_NO_MEM, TAG, "no se pudo crear la tarea");
    return ESP_OK;
}

void esclavo_cuentas(uint32_t *escrituras, uint32_t *lecturas, uint32_t *rechazadas)
{
    *escrituras = (uint32_t)atomic_load(&n_escrituras);
    *lecturas = (uint32_t)atomic_load(&n_lecturas);
    *rechazadas = (uint32_t)atomic_load(&n_rechazadas);
}
