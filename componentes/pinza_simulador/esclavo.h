/* esclavo.h - el controlador del actuador, visto desde el bus.
 *
 * El ESP32-S3 hace de esclavo I2C en PINZA_I2C_DIRECCION y responde como lo
 * haría el controlador hardware de la pinza: guarda la consigna de posición
 * que le escriben y devuelve la posición y la corriente cuando se las piden.
 * El mapa de registros está en pinza_i2c.h, que comparte con el controlador.
 */
#pragma once

#include <stdint.h>
#include "esp_err.h"
#include "driver/gpio.h"

esp_err_t esclavo_iniciar(int puerto, gpio_num_t sda, gpio_num_t scl, int nucleo);

/* Escrituras y lecturas atendidas, y escrituras con un formato que no es el
 * del mapa de registros. */
void esclavo_cuentas(uint32_t *escrituras, uint32_t *lecturas, uint32_t *rechazadas);
