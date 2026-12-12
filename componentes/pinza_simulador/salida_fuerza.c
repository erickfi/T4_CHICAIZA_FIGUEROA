/* salida_fuerza.c - el sensor de fuerza simulado con LEDC. Ver salida_fuerza.h. */
#include "salida_fuerza.h"

#include "driver/ledc.h"
#include "esp_check.h"
#include "pinza_i2c.h"

static const char *TAG = "salida_fuerza";

/* 40 kHz con 10 bits de resolución. La frecuencia por 2^bits no puede pasar
 * de la del reloj de LEDC: 40 kHz por 1024 son 40,96 MHz. De los relojes que
 * la documentación de LEDC da para el ESP32-S3, el único que llega es el APB,
 * de 80 MHz, y es el que elige LEDC_AUTO_CLK. El cálculo del rizado está en
 * el README. */
#define FRECUENCIA_HZ   40000
#define BITS            LEDC_TIMER_10_BIT
#define CUENTAS         1024

/* Tensión alta de la salida, la de alimentación de la placa. La tensión
 * real puede diferir un poco, y con ella la escala del sensor simulado. */
#define VDD_MV          3300

static bool iniciada;

esp_err_t salida_fuerza_iniciar(gpio_num_t pin)
{
    ledc_timer_config_t t = {
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .duty_resolution = BITS,
        .timer_num = LEDC_TIMER_0,
        .freq_hz = FRECUENCIA_HZ,
        .clk_cfg = LEDC_AUTO_CLK,
    };
    ESP_RETURN_ON_ERROR(ledc_timer_config(&t), TAG, "temporizador de LEDC");

    ledc_channel_config_t ch = {
        .gpio_num = pin,
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .channel = LEDC_CHANNEL_0,
        .intr_type = LEDC_INTR_DISABLE,
        .timer_sel = LEDC_TIMER_0,
        .duty = 0,
        .hpoint = 0,
    };
    ESP_RETURN_ON_ERROR(ledc_channel_config(&ch), TAG, "canal de LEDC");
    iniciada = true;
    return ESP_OK;
}

void salida_fuerza_fijar(float fuerza_n)
{
    if (!iniciada) {
        return;
    }
    /* El sensor satura en su fondo de escala, como uno real. */
    if (fuerza_n < 0.0f) {
        fuerza_n = 0.0f;
    }
    if (fuerza_n > PINZA_SENSOR_F_MAX_N) {
        fuerza_n = PINZA_SENSOR_F_MAX_N;
    }
    float mv = fuerza_n * PINZA_SENSOR_MV_POR_N;
    uint32_t ciclo = (uint32_t)(mv * CUENTAS / VDD_MV + 0.5f);
    ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, ciclo);
    ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
}
