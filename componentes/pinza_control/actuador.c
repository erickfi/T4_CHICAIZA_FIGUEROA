/* actuador.c - el maestro I2C hacia el actuador. Ver actuador.h. */
#include "actuador.h"

#include "driver/i2c_master.h"
#include "esp_check.h"
#include "pinza_i2c.h"
#include "sdkconfig.h"

static const char *TAG = "actuador";

static i2c_master_bus_handle_t bus;
static i2c_master_dev_handle_t actuador;

esp_err_t actuador_iniciar(int puerto, gpio_num_t sda, gpio_num_t scl)
{
    i2c_master_bus_config_t bus_cfg = {
        .i2c_port = puerto,
        .sda_io_num = sda,
        .scl_io_num = scl,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        /* Las resistencias de pull-up internas, por si el montaje no lleva
         * externas. Ver la tabla de montaje del README. */
        .flags.enable_internal_pullup = true,
    };
    ESP_RETURN_ON_ERROR(i2c_new_master_bus(&bus_cfg, &bus), TAG, "bus I2C");

    i2c_device_config_t dev_cfg = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = PINZA_I2C_DIRECCION,
        .scl_speed_hz = PINZA_I2C_VELOCIDAD_HZ,
        /* Cuánto espera el maestro mientras el esclavo retiene el reloj
         * para preparar la medida. La documentación de I2C de ESP-IDF avisa
         * de que esa retención puede ser larga. El simulador la prepara en
         * mucho menos. */
        .scl_wait_us = 3000,
    };
    ESP_RETURN_ON_ERROR(i2c_master_bus_add_device(bus, &dev_cfg, &actuador), TAG,
                        "dispositivo I2C");
    return ESP_OK;
}

esp_err_t actuador_leer(actuador_medida_t *m)
{
    const uint8_t reg = PINZA_REG_MEDIDA;
    uint8_t r[PINZA_LARGO_MEDIDA];
    esp_err_t err = i2c_master_transmit_receive(actuador, &reg, 1, r, sizeof r,
                                                CONFIG_PINZA_PLAZO_I2C_MS);
    if (err == ESP_OK) {
        m->posicion = (uint16_t)(r[0] | (r[1] << 8));
        m->corriente = (uint16_t)(r[2] | (r[3] << 8));
        m->contador = r[4];
    }
    return err;
}

esp_err_t actuador_consigna(uint16_t centesimas)
{
    const uint8_t w[3] = { PINZA_REG_CONSIGNA, (uint8_t)(centesimas & 0xFF),
                           (uint8_t)(centesimas >> 8) };
    return i2c_master_transmit(actuador, w, sizeof w, CONFIG_PINZA_PLAZO_I2C_MS);
}
