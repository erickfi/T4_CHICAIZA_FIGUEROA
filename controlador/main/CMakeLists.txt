# CMakeLists.txt de componente: el main de la placa del control.
# Requiere el simulador aunque la opcion de simular la pinza en esta placa
# este desactivada. La documentacion del sistema de construccion de ESP-IDF
# dice que REQUIRES y PRIV_REQUIRES no deben depender de la configuracion,
# porque se resuelven antes de cargarla. Si la opcion esta desactivada, nada
# llama al simulador y el enlazador lo deja fuera del programa.
idf_component_register(SRCS "controlador.c"
                       INCLUDE_DIRS "."
                       PRIV_REQUIRES pinza_control pinza_simulador consola esp_driver_gpio)
