# Componente `pinza_i2c`

Una sola cabecera, `pinza_i2c.h`, con lo que el control y la pinza
simulada tienen que acordar: la dirección I2C del controlador del actuador, sus dos registros, el
formato de cada dato y la escala del sensor de fuerza.

La usan el control de la pinza y la pinza simulada. Así el mapa de
registros existe en un solo sitio: si se cambia, se recompilan los dos
proyectos y no pueden discrepar.

En un sistema real, esta cabecera se escribiría a partir de la hoja de datos
del controlador y del sensor. Aquí las cifras son decisiones del ejemplo.
