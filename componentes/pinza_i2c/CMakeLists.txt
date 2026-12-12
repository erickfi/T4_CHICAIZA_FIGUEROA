# CMakeLists.txt de componente. Este componente solo tiene una cabecera, el
# mapa de registros que comparten el controlador y el simulador, asi que no
# registra fuentes: solo su carpeta de cabeceras.
idf_component_register(INCLUDE_DIRS "include")
