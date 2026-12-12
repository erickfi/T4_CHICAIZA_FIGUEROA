# CMakeLists.txt de proyecto: la placa del control de la pinza.
# cmake_minimum_required() tiene que ser la primera ORDEN del fichero: los
# comentarios de encima no cuentan.
cmake_minimum_required(VERSION 3.22)

# Los componentes del repositorio estan en ../componentes, que comparten los
# dos proyectos. Esta linea le dice a ESP-IDF que los busque alli. Tiene que ir
# antes de project.cmake.
set(EXTRA_COMPONENT_DIRS "../componentes")

include($ENV{IDF_PATH}/tools/cmake/project.cmake)

project(controlador_pinza)
