/* sensor_fuerza.c - el sensor de fuerza con el ADC. Ver sensor_fuerza.h.
 *
 * Se usa el ADC en modo de un disparo, con atenuación de 12 dB: según la hoja
 * de características del ESP32-S3, mide de 0 a 2900 mV, con un error total de
 * ±50 mV una vez calibrado. El sensor da de 0 a 2500 mV. La calibración por
 * ajuste de curva convierte la lectura en milivoltios.
 */
#include "sensor_fuerza.h"

#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_check.h"
#include "pinza_i2c.h"

static const char *TAG = "sensor_fuerza";

/* Lecturas que se promedian en cada medida, para reducir el ruido y lo que
 * queda del rizado del PWM tras el filtro RC. */
#define LECTURAS 4

static adc_oneshot_unit_handle_t adc;
static adc_cali_handle_t cali;
static adc_channel_t canal;

esp_err_t sensor_fuerza_iniciar(gpio_num_t pin)
{
    adc_unit_t unidad;
    ESP_RETURN_ON_ERROR(adc_oneshot_io_to_channel(pin, &unidad, &canal), TAG,
                        "el pin no es una entrada analogica");
    ESP_RETURN_ON_FALSE(unidad == ADC_UNIT_1, ESP_ERR_INVALID_ARG, TAG,
                        "el pin tiene que ser del ADC1");

    adc_oneshot_unit_init_cfg_t ucfg = { .unit_id = ADC_UNIT_1 };
    ESP_RETURN_ON_ERROR(adc_oneshot_new_unit(&ucfg, &adc), TAG, "unidad ADC1");

    adc_oneshot_chan_cfg_t ccfg = {
        .atten = ADC_ATTEN_DB_12,
        .bitwidth = ADC_BITWIDTH_DEFAULT,
    };
    ESP_RETURN_ON_ERROR(adc_oneshot_config_channel(adc, canal, &ccfg), TAG, "canal");

    adc_cali_curve_fitting_config_t kcfg = {
        .unit_id = ADC_UNIT_1,
        .chan = canal,
        .atten = ADC_ATTEN_DB_12,
        .bitwidth = ADC_BITWIDTH_DEFAULT,
    };
    ESP_RETURN_ON_ERROR(adc_cali_create_scheme_curve_fitting(&kcfg, &cali), TAG,
                        "calibracion");
    return ESP_OK;
}

bool sensor_fuerza_leer(float *fuerza_n)
{
    int suma = 0;
    for (int i = 0; i < LECTURAS; i++) {
        int bruto;
        if (adc_oneshot_read(adc, canal, &bruto) != ESP_OK) {
            return false;
        }
        suma += bruto;
    }
    int mv;
    if (adc_cali_raw_to_voltage(cali, suma / LECTURAS, &mv) != ESP_OK) {
        return false;
    }
    *fuerza_n = (float)mv / PINZA_SENSOR_MV_POR_N;
    return true;
}
