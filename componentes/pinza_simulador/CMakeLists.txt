# CMakeLists.txt de componente: la pinza simulada.
# REQUIRES lleva lo que usa la cabecera publica: la consola (la tabla de
# comandos) y GPIO (los numeros de pin). PRIV_REQUIRES, lo que solo usa el
# codigo: el mapa de registros, el esclavo I2C, LEDC y esp_hw_support, que
# declara esp_random().
idf_component_register(SRCS "pinza_simulador.c" "modelo.c" "esclavo.c" "salida_fuerza.c"
                            "comandos_simulador.c"
                       INCLUDE_DIRS "include"
                       REQUIRES consola esp_driver_gpio
                       PRIV_REQUIRES pinza_i2c esp_driver_i2c esp_driver_ledc esp_hw_support)
