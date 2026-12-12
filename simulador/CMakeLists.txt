# CMakeLists.txt de proyecto: la placa que simula la pinza.
# cmake_minimum_required() tiene que ser la primera ORDEN del fichero: los
# comentarios de encima no cuentan.
cmake_minimum_required(VERSION 3.22)

# Solo los componentes de ../componentes que usa esta placa: la pinza
# simulada, el mapa de registros y la consola. El control de la pinza no
# entra en este proyecto. Tiene que ir antes de project.cmake.
set(EXTRA_COMPONENT_DIRS "../componentes/pinza_simulador"
                         "../componentes/pinza_i2c"
                         "../componentes/consola")

include($ENV{IDF_PATH}/tools/cmake/project.cmake)

project(simulador_pinza)
