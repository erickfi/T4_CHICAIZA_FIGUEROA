# CMakeLists.txt de componente: el main de la placa que simula la pinza.
idf_component_register(SRCS "simulador.c"
                       INCLUDE_DIRS "."
                       PRIV_REQUIRES pinza_simulador consola esp_driver_gpio)
