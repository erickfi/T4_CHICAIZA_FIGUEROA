
# Memoria del Taller 4

| Integrante | Contribución |
|---|---|
| Chicaiza Freddy | Programación y montaje |
| Figueroa Erick | Programación y documentación |

## 1. Integración del sistema

Para el desarrollo del taller utilizamos dos placas ESP32-S3, una como controlador y otra como simulador de la pinza, conectadas a ordenadores independientes con el entorno VS Code y ESP-IDF.

El montaje HIL utiliza comunicación I2C para el intercambio de datos entre ambas placas y una señal PWM filtrada para representar la fuerza del actuador.

Durante la integración detectamos lecturas incorrectas de fuerza. Tras revisar el montaje, identificamos que el filtro RC estaba conectado incorrectamente, con el condensador situado antes de la resistencia.

Corregimos el conexionado colocando la resistencia de 10 kΩ en serie con la señal PWM y el condensador de 100 nF entre la entrada ADC del controlador y masa.

Los parámetros nominales del filtro son:

- Constante de tiempo: 1 ms.
- Frecuencia de corte: 159,15 Hz.

Una vez corregido el montaje, recuperamos el funcionamiento del sistema y realizamos las pruebas experimentales.

El tiempo dedicado a solucionar esta incidencia limitó el número de repeticiones y la documentación previa de las pruebas P2 y P3.

Todas las modificaciones del firmware y las pruebas experimentales se realizaron durante las cuatro horas del taller. Posteriormente se completaron únicamente el análisis de las evidencias y la presente memoria.

## 2. P1 — Tiempo de cómputo y pila

### 2.1. Implementación

Implementamos el comando `ctrl pila` mediante la función `uxTaskGetStackHighWaterMark()` de FreeRTOS, que permite conocer la cantidad mínima de pila libre de cada tarea.

Los archivos modificados fueron:

- `componentes/pinza_control/comandos_control.c`
- `componentes/pinza_control/include/pinza_control.h`
- `controlador/main/controlador.c`

La pila máxima utilizada se obtiene mediante:

$$
P_{usada}=P_{asignada}-P_{libre,min}
$$

El margen disponible se calcula como:

$$
Margen=\frac{P_{libre,min}}{P_{asignada}}\cdot100
$$

### 2.2. Situaciones desfavorables

Realizamos cambios de fuerza, apertura y cierre de la pinza, pulsaciones físicas, activación de telemetría y consultas de consola. También provocamos la congelación del actuador para ejecutar la detección y recuperación del vigilante.

Estas situaciones permiten recorrer diferentes ramas de ejecución y generar competencia por los recursos compartidos, especialmente la UART.

Se realizó un cambio de rigidez del objeto de 2 a 10 N/mm. Algunos comandos posteriores de modificación del objeto fueron rechazados por utilizar una sintaxis incorrecta, por lo que no se consideran pruebas realizadas correctamente.

### 2.3. Resultados

| Tarea | Activación | Prioridad | Plazo (ms) | C medio (µs) | C máximo (µs) |
|---|---|---:|---:|---:|---:|
| Vigilante | 20 ms | 9 | 10 | 33,8 | 80 |
| Apriete | 10 ms | 8 | 10 | 590,2 | 1064 |
| Telemetría | 100 ms | 7 | 10 | 1322,2 | 1917 |
| Pulsador | Evento | 6 | 40 - R_A | 81,0 | 107 |
| Consola | Evento | 2 | Sin plazo | N/D | N/D |

| Tarea | Pila asignada (B) | Mínima libre (B) | Máxima usada (B) | Margen |
|---|---:|---:|---:|---:|
| Vigilante | 3072 | 2364 | 708 | 77,0 % |
| Apriete | 4096 | 2844 | 1252 | 69,4 % |
| Telemetría | 4096 | 2688 | 1408 | 65,6 % |
| Pulsador | 3072 | 2364 | 708 | 77,0 % |
| Consola | 4096 | 2448 | 1648 | 59,8 % |

Todas las tareas presentan un margen de pila superior al 50 %. La consola registra la mayor ocupación relativa, con un 40,2 % de la pila asignada.

Los tiempos de cómputo máximos son superiores a los medios debido a las diferentes ramas de ejecución de las tareas. Para el análisis temporal utilizamos los máximos observados, aunque estos no constituyen WCET demostrados.

La consola no dispone de instrumentación de tiempo de cómputo mediante `ctrl tiempos`.

### 2.4. Requisitos temporales registrados

| Requisito | Peor observado (ms) | Límite (ms) | Resultado |
|---|---:|---:|---|
| RT1 | 2,1 | 10 | Cumple |
| RT2 | 180,0 | 300 | Cumple |
| RT3 | 28,8 | 50 | Cumple |
| RT4 | 39,4 | 50 | Cumple |
| RT5 | 10,3 | 10 | No cumple |

Se observa un incumplimiento de RT5 de 0,3 ms. Este resultado demuestra que una utilización reducida del procesador no garantiza por sí sola el cumplimiento de todos los requisitos temporales.

**Evidencias:**

- [P1 - Controlador](docs/evidencias/Pruebas_P1_controlador.txt)
- [P1 - Simulador](docs/evidencias/Pruebas_P1_Simulador.txt)

## 3. P2 — RT4 desde el flanco

### 3.1. Ficha de prueba retrospectiva

| Campo | Descripción |
|---|---|
| Requisito | RT4 |
| Aspecto | Temporal |
| Estímulo | Flanco del pulsador físico |
| Respuesta | Atención de la orden por la tarea apriete |
| Instrumentación | Comando `ctrl medidas` |
| Criterio de aceptación | RT4 ≤ 50 ms |
| Condición normal | Telemetría desactivada |
| Condición desfavorable | Telemetría activa y carga de consola |
| Resultado esperado en reposo | Aproximadamente 29-43 ms |
| Resultado esperado con carga | Posible incremento de la latencia por interferencias y bloqueos |

El intervalo esperado en reposo se obtiene considerando el antirrebote de aproximadamente 30 ms, el periodo de apriete de 10 ms y el procesamiento de las tareas.

La condición desfavorable se justifica porque la telemetría tiene mayor prioridad que el pulsador y comparte los recursos de salida UART con la consola, pudiendo introducir esperas y bloqueos indirectos.

La ficha se documentó posteriormente debido al tiempo empleado en solucionar los problemas de integración. Por tanto, no se cumplió el requisito de formalizarla antes de realizar las pruebas.

### 3.2. Resultados experimentales

| Pulsación | RT4 en reposo (ms) |
|---:|---:|
| 1 | 33,2 |
| 2 | 32,0 |
| 3 | 32,8 |
| 4 | 33,0 |
| 5 | 38,5 |
| 6 | 33,1 |
| 7 | 34,3 |
| 8 | 38,9 |
| 9 | 33,2 |
| 10 | 37,4 |

| Condición | Medidas | Valor típico (mediana) | Peor observado | Margen |
|---|---:|---:|---:|---:|
| Reposo | 10 | 33,2 ms | 38,9 ms | 11,1 ms |
| Desfavorable | 4 | N/D | 37,8 ms | 12,2 ms |

Todas las medidas registradas cumplen el requisito RT4.

En reposo, los resultados se encuentran dentro del intervalo esperado. La variación de las medidas se debe, entre otros factores, a la posición temporal del flanco respecto al siguiente ciclo de apriete.

El máximo observado en la condición desfavorable es inferior al obtenido en reposo. Sin embargo, esto no permite afirmar que la carga mejore el tiempo de respuesta, debido al reducido número de muestras.

No fue posible completar las tres series de diez pulsaciones por condición exigidas en el guion. Se realizó una serie completa en reposo y una serie incompleta con carga.

**Evidencia:**

- [P2 - Controlador](docs/evidencias/Pruebas_P2_controlador.txt)

## 4. P3 — Prueba de robustez

### 4.1. Ficha de prueba retrospectiva

| Campo | Descripción |
|---|---|
| Requisito | RT3 y detección de fallo |
| Aspecto | Funcional, temporal y robustez |
| Avería | Congelación del actuador |
| Estímulo | `pinza congelar on` |
| Respuesta esperada | Activación de alarma y transición a FALLO |
| Criterio de aceptación | RT3 ≤ 50 ms y detección correcta |
| Recuperación | Descongelación y reconocimiento de alarma |
| Repeticiones realizadas | 2 |

Al congelar el actuador, su contador deja de avanzar. La tarea apriete detecta esta situación y el vigilante activa la alarma y envía la orden de FALLO.

Se espera que el sistema permanezca en FALLO mientras persista la avería y que recupere el estado ESPERA después de eliminarla y reconocer la alarma.

El tiempo RT3 se mide desde el inicio de la secuencia de lecturas fallidas, no desde el envío del comando de congelación.

La ficha se documentó después de realizar las pruebas, por las limitaciones de tiempo anteriormente descritas.

### 4.2. Resultados

| Comprobación | Repetición 1 | Repetición 2 |
|---|---|---|
| Detección del fallo | Correcta | Correcta |
| Activación de alarma | Sí | Sí |
| Transición a FALLO | Sí | Sí |
| RT3 observado | 28,8 ms | 28,8 ms |
| Cumplimiento RT3 | Sí | Sí |
| Reconocimiento con avería activa | No ensayado | Permanece en FALLO |
| Recuperación a ESPERA | Correcta | Correcta |
| Desactivación de alarma | Sí | Sí |

Los resultados coinciden con el comportamiento esperado. El sistema detecta la congelación del actuador y recupera su funcionamiento después de eliminar la avería.

Se realizaron dos de las tres repeticiones previstas. La prueba verifica la detección de falta de avance del contador, pero no permite generalizar los resultados a todas las posibles averías del sensor o del actuador.

**Evidencias:**

- [P1 - Controlador](docs/evidencias/Pruebas_P1_controlador.txt)
- [P1 - Simulador](docs/evidencias/Pruebas_P1_Simulador.txt)
- [P2 - Controlador](docs/evidencias/Pruebas_P2_controlador.txt)
- [P2 - Simulador](docs/evidencias/Pruebas_P2_Simulador.txt)

## 5. P4 — Contraste con el análisis temporal

### 5.1. Datos de partida

Aplicamos el análisis de tiempos de respuesta de prioridades fijas estudiado en U5-S3, utilizando los tiempos máximos observados durante P1.

| Parámetro | Valor (ms) |
|---|---:|
| C_V - Vigilante | 0,080 |
| C_A - Apriete | 1,064 |
| C_T - Telemetría | 1,917 |
| C_P - Pulsador | 0,107 |

Los tiempos de espera y bloqueo no fueron instrumentados durante el taller. Para completar el análisis utilizamos estimaciones con márgenes explícitos, diferenciándolas de los valores medidos.

### 5.2. Estimación de esperas y bloqueos

Para la comunicación I2C, considerando 12 bytes, nueve ciclos de reloj por byte y una frecuencia de 100 kHz:

$$
S_{A,min}=\frac{12\cdot9}{100000}=1,08\ ms
$$

Se añade un margen de 0,92 ms para representar los costes adicionales del protocolo y del driver.

Para la UART se consideran dos condiciones: salida sin competencia significativa y salida compartida con la consola.

| Parámetro | Base (ms) | Margen (ms) | Reposo (ms) | Carga (ms) |
|---|---|---|---:|---:|
| S_A | 1,08 | 0,92 | 2,00 | 2,00 |
| S_T | 0 / 10 | 0,20 / 2 | 0,20 | 12,00 |
| b_V | 0,10 | 0,10 | 0,20 | 0,20 |
| b_A | 0,10 | 0,10 | 0,20 | 0,20 |
| b_T | 0,10 / 10 | 0,10 / 2 | 0,20 | 12,00 |
| b_P | 0,10 | 0,10 | 0,20 | 0,20 |

Los bloqueos de 0,20 ms representan una hipótesis de secciones críticas breves y acceso al estado compartido. Los valores de 12 ms representan un escenario desfavorable de competencia por la salida UART.

Estas estimaciones permiten estudiar la influencia de las esperas y los bloqueos sobre la planificación. No constituyen cotas máximas verificadas experimentalmente.

Para el escenario de reposo se conserva el coste de telemetría activa como aproximación pesimista, aunque durante la prueba experimental estaba desactivada.

### 5.3. Ecuaciones de tiempo de respuesta

Según el modelo estudiado en U5-S3:

$$
R_V=C_V+b_V
$$

$$
R_A=C_A+S_A+3b_A+C_V
$$

$$
R_T=C_T+S_T+2b_T+C_V+C_A+S_A
$$

$$
R_P=30+C_P+2b_P+2C_V+4(C_A+S_A)+C_T+S_T
$$

El requisito RT4 establece:

$$
RT4=R_P+10+R_A\leq50\ ms
$$

Cuando los tiempos de respuesta superan los intervalos considerados en las expresiones simplificadas, recalculamos la interferencia mediante la ecuación iterativa general:

$$
R_i^{(k+1)}=E_i+B_i+
\sum_{j\in hp(i)}
\left\lceil\frac{R_i^{(k)}}{T_j}\right\rceil E_j
$$

Donde E representa el coste de ejecución incluyendo las esperas consideradas como cómputo, B el bloqueo total y hp(i) las tareas de mayor prioridad.

Para vigilante:

$$
R_V=0,080+0,200=0,280\ ms
$$

Para apriete:

$$
R_A=1,064+2+3(0,200)+0,080
$$

$$
R_A=3,744\ ms
$$

Para telemetría y pulsador se aplica el cálculo iterativo hasta alcanzar la convergencia.

En reposo:

$$
R_T=1,917+0,200+0,400+0,080+3,064
$$

$$
R_T=5,661\ ms
$$

$$
R_P=30,107+0,400+3(0,080)+5(3,064)+2,117
$$

$$
R_P=48,184\ ms
$$

En condición desfavorable:

$$
R_T=13,917+24+3(0,080)+6(3,064)
$$

$$
R_T=56,541\ ms
$$

$$
R_P=30,107+0,400+4(0,080)+7(3,064)+13,917
$$

$$
R_P=66,192\ ms
$$

### 5.4. Resultados del análisis

| Parámetro | Plazo (ms) | Reposo (ms) | Carga (ms) |
|---|---:|---:|---:|
| R_V | 10 | 0,280 | 0,280 |
| R_A | 10 | 3,744 | 3,744 |
| R_T | 10 | 5,661 | 56,541 |
| R_P | 36,256 | 48,184 | 66,192 |
| RT4 estimado | 50 | 61,928 | 79,936 |
| RT4 observado | 50 | 38,900 | 37,800 |
| Diferencia estimado-observado | — | 23,028 | 42,136 |

Los tiempos estimados de vigilante y apriete cumplen sus respectivos plazos en ambas condiciones.

La telemetría supera su plazo en el escenario desfavorable. El modelo tampoco permite garantizar RT4 en ninguna de las dos condiciones analizadas, aunque todas las medidas experimentales disponibles cumplen dicho requisito.

La diferencia entre los resultados estimados y observados se explica parcialmente por el carácter pesimista del modelo, que considera las suspensiones como cómputo y acumula las interferencias de las tareas de mayor prioridad.

El antirrebote representa el mayor término fijo de RT4, mientras que las esperas UART tienen una influencia significativa en la condición desfavorable.

El incumplimiento experimental de RT5 es compatible con la existencia de retrasos en la ejecución y salida de datos, aunque no se dispone de instrumentación suficiente para identificar su causa exacta.

### 5.5. Utilización del procesador

Considerando las tres tareas periódicas y sus tiempos máximos observados:

$$
U=\frac{C_V}{T_V}+\frac{C_A}{T_A}+\frac{C_T}{T_T}
$$

$$
U=\frac{0,080}{20}+\frac{1,064}{10}+\frac{1,917}{100}
$$

$$
U=0,12957=12,957\%
$$

El resultado coincide con el 12,96 % mostrado mediante `ctrl tiempos` al finalizar P1.

Al finalizar todas las pruebas, el tiempo máximo de apriete aumentó a 1094 µs, obteniéndose una utilización del 13,26 %.

Esta utilización corresponde únicamente a las tres tareas periódicas analizadas y no incluye las tareas activadas por eventos, las esperas ni los bloqueos.

Por tanto, una utilización reducida no garantiza la planificabilidad del sistema cuando existen recursos compartidos y restricciones temporales.

## 6. Conclusiones

La integración del sistema permitió aplicar los conocimientos adquiridos sobre multitarea, sincronización, comunicación entre dispositivos y análisis temporal con FreeRTOS.

La principal dificultad durante el taller fue el conexionado incorrecto del filtro RC. Una vez solucionada, pudimos ejecutar las pruebas y obtener las evidencias experimentales.

Los resultados muestran que:

- Todas las tareas presentan un margen de pila superior al 50 %.
- Los requisitos RT1, RT2, RT3 y RT4 se cumplen en las medidas registradas.
- RT5 presenta un incumplimiento de 0,3 ms.
- El sistema detecta correctamente la congelación del actuador y recupera su funcionamiento.
- El análisis temporal no permite garantizar RT4 con las estimaciones consideradas.
- Las pruebas P2 y P3 quedaron incompletas en número de repeticiones y sus fichas se documentaron posteriormente.

Las principales limitaciones del trabajo se deben al tiempo empleado en resolver los problemas de integración y a la ausencia de medidas específicas de esperas y bloqueos.

No se realizaron modificaciones del firmware ni pruebas adicionales después del taller. El análisis se ha completado utilizando exclusivamente las evidencias disponibles y las estimaciones identificadas en P4.

## 7. Autoevaluación

| Criterio | Puntuación | Justificación |
|---|---:|---|
| C1 - Tiempo de cómputo y pila | 2/2 | Implementación de la instrumentación y obtención de resultados. |
| C2 - RT4 desde el flanco | 1/2 | Medidas correctas, pero series incompletas y ficha posterior. |
| C3 - Robustez | 1/2 | Detección y recuperación correctas, con repeticiones incompletas y ficha posterior. |
| C4 - Análisis temporal | 2/2 | Análisis y contraste realizados con esperas y bloqueos estimados. |
| C5 - Memoria y evidencias | 2/2 | Evidencias y documentación disponibles, sin planificación previa formalizada de P2 y P3. |
| **Total** | **8/10** | |

## 8. Fuentes y herramientas utilizadas

- T4_1_Guion_del_taller_V01-01.
- T4_3_Apoyo_alumno_V01-02.
- U3-S6: Depuración e instrumentación de tareas.
- U5-S2: Análisis de planificación.
- U5-S3: Análisis temporal de sistemas reales.
- U5-S4: Verificación e integración del proyecto.
- Repositorio original de la pinza con control de fuerza, versión V01-00.
- Documentación de ESP-IDF y FreeRTOS.
- [Referencia de pines ESP32-S3](http://wiki.fluidnc.com/en/hardware/ESP32-S3_Pin_Reference).

Se utilizó ChatGPT como herramienta de asistencia para la revisión del código y la redacción de la memoria.

El montaje físico, la implementación en el entorno de desarrollo, la ejecución de las pruebas y la obtención de las evidencias fueron realizados por los integrantes del equipo.
