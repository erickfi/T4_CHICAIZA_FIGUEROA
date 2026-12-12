# CMakeLists.txt de componente: el control de la pinza.
# Una fuente por tarea y una por cada recurso que tiene un solo dueno.
# REQUIRES lleva lo que usa la cabecera publica: la consola (la tabla de
# comandos) y GPIO (los numeros de pin). PRIV_REQUIRES, lo que solo usa el
# codigo: el mapa de registros, el maestro I2C, el ADC y esp_timer.
idf_component_register(SRCS "pinza_control.c" "apriete.c" "vigilante.c" "pulsador.c"
                            "telemetria.c" "estado.c" "actuador.c" "sensor_fuerza.c"
                            "comandos_control.c" "tiempos.c"
                       INCLUDE_DIRS "include"
                       REQUIRES consola esp_driver_gpio
                       PRIV_REQUIRES pinza_i2c esp_driver_i2c esp_adc esp_timer)
