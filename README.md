# SEyTR · Pinza con control de fuerza

Ejemplo de aplicación de **Sistemas Empotrados y de Tiempo Real** que
acompaña a la **unidad 5**, «Diseño e integración de un sistema empotrado
de tiempo real». La unidad lo recorre entero: U5-S1 lo diseña con la
metodología de la unidad, U5-S2 lo describe con el modelo de tareas, U5-S3
analiza su planificabilidad y U5-S4 lo toma como modelo de plan de pruebas. Es un sistema completo, con sus requisitos
temporales, su arquitectura de tareas y sus pruebas, documentado como se
pide en la propuesta y el informe del proyecto final.

No es la solución de ningún proyecto final ni coincide con los ejemplos de
la guía del proyecto. Su propósito es enseñar el método de diseño y el
análisis de tiempo real aplicados a un caso completo, y servir de referencia sobre cómo se organizan las tareas, la
sincronización y las medidas.

## 1. El sistema

La pinza de un brazo robótico tiene que coger objetos sin aplastarlos. Cuando
recibe la orden de cerrar, se acerca al objeto, detecta el contacto por la
fuerza medida o por la corriente del actuador y aprieta hasta una fuerza
objetivo, que mantiene con un **lazo de fuerza**. Con la orden de abrir
vuelve a la apertura máxima. Mientras tanto, un **vigilante** comprueba que
el lazo se sigue ejecutando y que el actuador responde. Si algo falla,
enciende una alarma.

El hardware que se supone es sencillo y habitual. En las mordazas hay un
**sensor de fuerza** con salida analógica, que lee el ADC. El actuador lo
gobierna un **controlador hardware** que recibe por I2C una consigna de
posición y al que se pueden pedir, también por I2C, la posición actual y la
corriente que consume. Ese controlador cierra el **lazo de posición**: lleva
las mordazas a la consigna que recibe. Lo que hace el microcontrolador es
decidir la consigna. Durante la aproximación la baja a velocidad constante,
y una vez en contacto la ajusta para cerrar el lazo de fuerza.

### Pinza simulada

En el laboratorio no hay pinza. La simula un programa que responde
por I2C igual que el controlador del actuador y genera la señal del sensor
de fuerza. Lleva dentro un modelo sencillo de la pinza y del objeto y tiene
comandos para cambiar el objeto y provocar averías.

El código se reparte en cuatro **componentes**, dentro de `componentes/`:

| Componente | Qué es |
| --- | --- |
| `pinza_control` | El sistema que se diseña y se analiza: los lazos, el vigilante, el pulsador y la telemetría. Es el código que hablaría con una pinza de verdad |
| `pinza_simulador` | La pinza simulada: el modelo, el esclavo I2C, la salida de fuerza y sus comandos |
| `pinza_i2c` | El mapa de registros que comparten los dos anteriores |
| `consola` | La consola de comandos |

Con ellos se construyen dos **proyectos**: `controlador/`, el programa de la
placa del control, que arranca `pinza_control`, y `simulador/`, el de una
placa que solo hace de pinza y arranca `pinza_simulador`.

### Tres configuraciones

| Configuración | Placas | Qué se graba |
| --- | --- | --- |
| Pinza real | Una, con la pinza | `controlador/`, tal como llega |
| Hardware en el lazo | Dos | `controlador/` en la placa 1 y `simulador/` en la placa 2 |
| Una sola placa | Una | `controlador/` con la opción «Simular la pinza en esta placa» |

La configuración de referencia es el **hardware en el lazo** (*hardware in
the loop*). Como la pinza simulada corre en otra placa, el control no
comparte el chip con ella y los tiempos que mide son solo suyos. Las dos
placas se unen con el bus I2C, la masa y la línea de fuerza, igual que la
placa se uniría a una pinza real.

Con **una sola placa**, la pinza simulada corre en el núcleo 0, con el
segundo controlador I2C del chip y su propia salida PWM, y se conecta al
control con dos puentes para el bus y el filtro RC. El control sigue en el
núcleo 1 y habla con la pinza por el bus, como en las otras configuraciones.
La diferencia es que ahora las dos partes comparten el chip, incluido el
núcleo 0, en el que se atienden también las interrupciones del control:
cada interrupción se atiende en el núcleo desde el que se instala su
controlador, y `app_main`, que los instala todos, se ejecuta en el 0. Por eso los tiempos que mide pueden
variar algo.

## 2. Material, montaje y pines

Además del entorno de la asignatura, hace falta este material:

- **Dos placas** para el hardware en el lazo, o **una** para la
  configuración de una sola placa. Cada una va conectada por su conector
  **USB-a-UART**, el del puente USB-serie, con un cable USB de datos.
- Una resistencia de **10 kΩ** y un condensador de **100 nF** para el
  **filtro RC** de la línea de fuerza, que se calcula en el apartado 6.
- El **pulsador** y un **LED con su resistencia** de los talleres, en la
  placa del control.
- Cables para la protoboard.

El montaje se hace con las placas desconectadas.

### Hardware en el lazo

| Desde la placa 1 (`controlador/`) | Hasta la placa 2 (`simulador/`) | Qué es |
| --- | --- | --- |
| GND | GND | Masa común, la referencia de tensión de las dos placas |
| `PIN_SDA` | `PIN_SDA` | Datos del bus I2C |
| `PIN_SCL` | `PIN_SCL` | Reloj del bus I2C |
| `PIN_FUERZA` | `PIN_FUERZA`, a través del filtro | Línea del sensor de fuerza |

La resistencia del filtro va entre los dos `PIN_FUERZA`, y el condensador,
entre el `PIN_FUERZA` del controlador y masa.

### Una sola placa

Las conexiones son las mismas, pero dentro de la placa, con los pines del
bloque «La pinza simulada en esta placa» de `controlador/main/pines.h`:

| Desde | Hasta | Qué es |
| --- | --- | --- |
| `PIN_SDA` | `PIN_SIM_SDA` | Datos del bus I2C |
| `PIN_SCL` | `PIN_SIM_SCL` | Reloj del bus I2C |
| `PIN_FUERZA` | `PIN_SIM_FUERZA`, a través del filtro | Línea del sensor de fuerza |

El filtro no cambia: la resistencia entre `PIN_SIM_FUERZA` y `PIN_FUERZA`, y
el condensador entre `PIN_FUERZA` y masa.

### En los dos casos

El bus va a 100 kHz, y las dos partes activan las **resistencias de pull-up**
internas del ESP32-S3. La cabecera del controlador I2C de ESP-IDF advierte
de que no bastan a velocidades altas y recomienda unas externas si es
posible. Si se dispone de dos resistencias de 4,7 kΩ a 10 kΩ, pueden hacer
de externas, una de SDA a 3V3 y otra de SCL a 3V3.

El **pulsador** va entre `PIN_PULSADOR` y masa, con la pull-up interna que
activa el programa. El **LED** de alarma, con su resistencia, va entre
`PIN_ALARMA` y masa.

### Los pines

El repositorio llega **sin pines elegidos**, porque elegirlos es parte del
trabajo. Cada placa los declara en el `main/pines.h` de su proyecto. Mientras
falte alguno, la pinza no arranca y lo indica en el monitor. Tampoco se
inicia la consola, porque sus comandos no tendrían a quién dirigirse. Con la
pinza simulada en la misma placa, si es ella la que no arranca, el control
tampoco lo hace, porque se quedaría sin pinza al otro lado del bus.

Para elegirlos hacen falta el esquema de la placa y la tabla de pines de la
hoja de características del ESP32-S3. Quedan descartados los de la memoria
externa, los de arranque, los del USB y la consola y los que ya usa la
placa. El `PIN_FUERZA` del control tiene que ser del **ADC1**, que en el
ESP32-S3 va del GPIO1 al GPIO10. La tabla sirve para anotar los elegidos:

| Fichero | Señal | GPIO |
| --- | --- | --- |
| `controlador/main/pines.h` | `PIN_SDA` | *sin elegir* |
| `controlador/main/pines.h` | `PIN_SCL` | *sin elegir* |
| `controlador/main/pines.h` | `PIN_FUERZA` (ADC1) | *sin elegir* |
| `controlador/main/pines.h` | `PIN_PULSADOR` | *sin elegir* |
| `controlador/main/pines.h` | `PIN_ALARMA` | *sin elegir* |
| `controlador/main/pines.h`, solo con una placa | `PIN_SIM_SDA` | *sin elegir* |
| `controlador/main/pines.h`, solo con una placa | `PIN_SIM_SCL` | *sin elegir* |
| `controlador/main/pines.h`, solo con una placa | `PIN_SIM_FUERZA` (PWM) | *sin elegir* |
| `simulador/main/pines.h` | `PIN_SDA` | *sin elegir* |
| `simulador/main/pines.h` | `PIN_SCL` | *sin elegir* |
| `simulador/main/pines.h` | `PIN_FUERZA` (PWM) | *sin elegir* |

## 3. Compilación y grabación

Conviene clonar el repositorio en una ruta **corta y sin espacios ni
tildes**. Cada proyecto se abre por separado, `controlador/` o `simulador/`,
porque en la raíz del repositorio la extensión no encuentra ningún proyecto.
Los dos localizan los componentes con la línea `EXTRA_COMPONENT_DIRS` de su
`CMakeLists.txt`.

Con **hardware en el lazo**, cada proyecto va en su propia ventana del
editor, con el puerto de **su** placa, y se compila, se graba y se abre el
monitor como en los talleres. Es mejor grabar primero el simulador, para que
el control encuentre una pinza al otro lado del bus desde que arranca.

Con **una sola placa** se abre `controlador/` y, antes de compilar, se
activa «Simular la pinza en esta placa» en el menú «SEyTR - Placa del
control» de SDK Configuration Editor. La opción se guarda en el `sdkconfig`
del proyecto, que no se versiona, de modo que para volver a dos placas basta con
desactivarla.

Los comandos de prueba tienen su propia opción, que se explica en el
apartado 6.

## 4. Uso

Los comandos se agrupan detrás de un prefijo que indica a quién van
dirigidos:

- `ctrl`, al control de la pinza.
- `pinza`, a la pinza simulada. Con la pinza real no existe, porque no tiene
  consola.
- `prueba`, a los fallos provocados del control. Solo está en la compilación
  de prueba (apartado 6).

`help` lista los grupos que tiene la consola, y `ctrl help`, `pinza help` o
`prueba help`, los comandos de cada uno.

Una orden a la pinza se escribe igual con una placa que con dos, por
ejemplo `pinza objeto 40 10`. Solo cambia la consola en la que se teclea: la
de la placa 2 con hardware en el lazo, y la de la placa 1, que reúne los dos
grupos, con una sola placa.

**Control** (`ctrl`). Las órdenes del operario y lo necesario para observar
el sistema y comprobar sus requisitos:

| Comando | Qué hace |
| --- | --- |
| `ctrl cerrar` | Cierra la pinza y aprieta el objeto con la fuerza objetivo |
| `ctrl abrir` | Abre la pinza |
| `ctrl fuerza <N>` | Cambia la fuerza objetivo, entre 0,5 y 14 N |
| `ctrl reconocer` | Sale de FALLO. La pinza queda quieta donde está |
| `ctrl estado` | Modo, fuerza, posición, consigna, corriente y alarma |
| `ctrl telemetria on\|off` | Escribe el estado cada 100 ms |
| `ctrl medidas [borrar]` | Tiempos medidos de RT1 a RT5, comparados con su límite |
| `ctrl tiempos [borrar]` | Tiempo de CPU medio y máximo de cada activación de cada tarea, y su cociente con el periodo |

El pulsador equivale a `ctrl cerrar` y `ctrl abrir`: cierra si la pinza está
en espera o abriéndose, y abre en los demás casos.

**Pinza simulada** (`pinza`). Es el banco de pruebas: muestra lo que el
control no ve y cambia el entorno en el que trabaja.

| Comando | Qué hace |
| --- | --- |
| `pinza estado` | Posición, consigna, corriente y fuerza del modelo, el objeto, las averías y lo recibido por el bus |
| `pinza panel on\|off` | Escribe el estado en una línea cada 500 ms |
| `pinza objeto <mm> [N/mm]` | Cambia el objeto: su anchura y su rigidez. Anchura 0 es sin objeto |
| `pinza congelar on\|off` | Avería del actuador: deja de avanzar, como uno que se ha atascado |
| `pinza sensor normal\|cero\|ruido` | Avería del sensor de fuerza: su salida queda a 0 V, o lleva un ruido de ±1 N |

**Prueba** (`prueba`). Fallos provocados del propio control:

| Comando | Qué hace |
| --- | --- |
| `prueba bloquear <ms>` | En su próximo ciclo, el lazo ocupa el procesador ese tiempo, entre 1 y 1000 ms, como un lazo colgado. Sirve para ver actuar al vigilante |

Una primera prueba: `ctrl telemetria on` y `ctrl cerrar`. La pinza se acerca
al objeto, pasa a APRETANDO al tocarlo y llega a la fuerza objetivo. Después,
`ctrl medidas` da los tiempos medidos.

## 5. Requisitos

Los valores son **decisiones del ejemplo**, no datos de una pinza real, en
la que dependerían del objeto que se manipula y del análisis de riesgos.
Están en `componentes/pinza_control/requisitos.h`, de donde los toma
`ctrl medidas` para comparar.

### Funcionales

- **RF1.** Con la orden de cerrar, la pinza se acerca al objeto y, al
  detectar el contacto, aprieta con la fuerza objetivo.
- **RF2.** Con la orden de abrir, vuelve a la apertura máxima.
- **RF3.** Si la fuerza medida pasa de la máxima admisible, 15 N, o la
  corriente de 450 mA, la pinza deja de cerrar. No puede evitar un golpe del
  propio objeto, pero no empuja más contra él.
- **RF4.** Si el lazo de apriete deja de ejecutarse o el actuador no
  responde, la pinza pasa a FALLO y enciende la alarma, y solo sale de FALLO
  con la orden de reconocer.

### Temporales

Cada requisito tiene un valor medible y una clase, que depende de la
consecuencia de incumplirlo y no de su magnitud (U1).

| Id | Requisito | Clase | Por qué esa clase |
| --- | --- | --- | --- |
| RT1 | Con sobrefuerza (fuerza medida por encima de 15 N o corriente por encima de 450 mA), una consigna de posición al menos 0,5 mm más abierta que la posición medida está enviada antes de 10 ms desde la muestra en la que se detecta | Estricto | Un apriete excesivo daña el objeto o la pinza: un resultado tardío es un fallo del sistema |
| RT2 | Tras el contacto, la fuerza entra en el ±10 % de la fuerza objetivo antes de 300 ms, para la fuerza objetivo inicial (5 N) y el objeto inicial de la pinza simulada (40 mm, 2 N/mm) | Firme | Un agarre tardío no sirve para ese ciclo de trabajo, pero no daña nada |
| RT3 | Desde el último ciclo completo del lazo, o desde la primera de las lecturas fallidas seguidas que dan el actuador por averiado, la alarma se enciende antes de 50 ms | Firme | Una detección tardía deja la pinza sin control durante ese tiempo, pero un retraso aislado no es una avería |
| RT4 | La orden del pulsador se atiende antes de 50 ms desde el flanco con el que empieza la pulsación | Suave | Una orden atendida tarde sigue sirviendo: solo resulta más lenta |
| RT5 | La línea k de la telemetría sale, como mucho, 10 ms después de su instante nominal, k veces 100 ms desde la primera | Suave | Solo informa |

La muestra es la lectura de la fuerza (ADC) y de la posición y la corriente
(I2C) con la que empieza cada ciclo del lazo. Una lectura del actuador es
fallida si la transacción I2C da error o si el contador interno del
controlador no ha cambiado desde la lectura anterior. Con tres lecturas
fallidas seguidas (`CONFIG_PINZA_ERRORES_PARA_FALLO`), el actuador se da por
averiado.

### Separación mínima de las tareas por evento

El análisis de planificabilidad de la U5 necesita saber cuánto pueden
acercarse dos activaciones de una tarea por evento. El entorno no lo
garantiza, porque un pulsador rebota y un carácter puede llegar en
cualquier momento, así que lo decide el diseño:

- **Pulsador.** La tarea solo se activa con los flancos del pulsador, y cada
  activación incluye la espera del antirrebote, `vTaskDelay()` de 30 ticks.
  La espera cuenta los ticks desde el tick en curso, que ya ha empezado, así
  que dura entre 29 y 30 ms: es la resolución de la espera. Dos activaciones
  quedan separadas, como mínimo, unos 29 ms.
- **Consola.** No tiene separación mínima: se activa con cada carácter que
  llega. Además, su espera en la UART tiene un plazo de 100 ms
  (`componentes/consola/consola.c`), y cuando vence sin ningún carácter la
  tarea se despierta y vuelve a esperar. Como es la tarea de menos prioridad
  del control, no retrasa por apropiación a ninguna otra. Sí puede retener
  el mutex del estado y los cerrojos de la UART, que comparte con la
  telemetría y que tienen herencia de prioridad. Mientras los retiene puede
  heredar la prioridad de una tarea que los espera y retrasar a las que
  están por debajo, como el pulsador. Ese bloqueo se trata en el análisis de
  la U5. Con la UART, además, la herencia no basta (apartado 6, «La
  telemetría y la UART»).

### Hipótesis sobre el entorno

El comportamiento del sistema depende también de una hipótesis sobre el
actuador, que por eso se escribe junto a los requisitos: **el actuador
avanza entre dos lecturas**. El control da por muerto un actuador cuyo
contador no cambia, de modo que uno que avanzara más despacio provocaría
falsas alarmas. En un controlador real, el ritmo de ese contador vendría en
su hoja de características.

## 6. Arquitectura

![Arquitectura del control y de la pinza simulada](docs/arquitectura.svg)

La figura muestra la configuración de hardware en el lazo con los caminos
principales. Todos están en la tabla de mecanismos de este apartado.

### Tareas del control

La prioridad, la pila y el periodo de las tareas del control están en
`componentes/pinza_control/tareas_control.h`. El proyecto decide en
`controlador/main/tareas.h` los de la consola y el núcleo de todas: el 1,
que deja el 0 para las tareas del sistema y permite hacer el análisis de la
U5 sobre un solo procesador.

| Tarea | Se activa | Plazo | Prioridad | Pila | Qué hace |
| --- | --- | --- | --- | --- | --- |
| `vigilante` | Periódica, 20 ms | 10 ms, por RT3 | 9 | 3072 | Comprueba el latido del lazo y las respuestas del actuador. Si fallan, enciende la alarma y ordena FALLO |
| `apriete` | Periódica, 10 ms | 10 ms, por RT1 | 8 | 4096 | Lee fuerza, posición y corriente, ejecuta la máquina de estados y envía la consigna |
| `telemetria` | Periódica, 100 ms | 10 ms, por RT5 | 7 | 4096 | Escribe el estado si se le pide |
| `pulsador` | Por evento: los flancos del pulsador, separación mínima de unos 29 ms | 40 ms desde el flanco, menos el tiempo de respuesta del lazo, por RT4 | 6 | 3072 | Confirma la pulsación y envía la orden |
| `consola` | Por evento: llega un carácter. También cada 100 ms, sin trabajo, al vencer su espera | Sin plazo | 2 | 4096 | Atiende los comandos |

**De dónde sale cada plazo.** El plazo de una tarea es el tiempo que tiene,
desde que se activa, para terminar su trabajo de esa activación. Se deduce
del requisito al que responde:

- **Lazo de apriete.** Lee la muestra y envía la consigna en la misma
  activación. Si termina antes de 10 ms desde que se activa, la consigna
  está enviada antes de 10 ms desde la muestra, como pide RT1.
- **Vigilante.** Si el último ciclo completo del lazo termina justo después
  de una comprobación, la siguiente todavía ve que el latido ha cambiado, y
  el fallo se ve en la posterior, dos periodos después: 40 ms. De los 50 ms
  de RT3 quedan 10 para que el vigilante termine. Cuando lo que falla es el
  actuador hacen falta, con el valor por omisión de la opción, tres ciclos
  fallidos seguidos: también 40 ms, más lo que varíe dentro del ciclo el
  instante en que el lazo comprueba la respuesta. Con ese término, que el
  vigilante cumpla su plazo no asegura por sí solo RT3, y lo comprueba el
  análisis de la U5.
- **Telemetría.** RT5 da a cada línea 10 ms sobre su instante nominal, que
  se cuenta desde la primera línea y no desde la activación. Si cada
  activación termina antes de 10 ms, se cumple. Que termine a tiempo
  depende de la UART (más abajo, «La telemetría y la UART»).
- **Pulsador.** La orden espera en la cola a que el lazo la lea: como mucho
  un ciclo, 10 ms, más lo que el lazo tarde en llegar a leerla, que no pasa
  de su tiempo de respuesta. Al pulsador le quedan 40 ms desde el flanco
  menos ese tiempo, y entre 29 y 30 de ellos son la espera del antirrebote,
  dentro de la activación. En el peor caso, descontada esa espera, le quedan
  10 ms menos el tiempo de respuesta del lazo. El análisis de la U5 tiene que
  tratar esa espera.
- **Consola.** No tiene requisito temporal.

**Por qué estas prioridades.** La regla de partida es la de la U3, a plazo
más corto más prioridad. El vigilante, el lazo y la telemetría tienen el
mismo plazo, y entre ellos el orden se justifica por lo que protege cada
tarea y por lo que pasa si se retrasa. El vigilante va primero porque **si
el lazo deja de ejecutarse, el vigilante tiene que poder ejecutarse para
darse cuenta**. Si fuera por debajo del lazo, un lazo que se quedara
ocupando el procesador tampoco dejaría ejecutarse a quien lo vigila. El lazo
va después, con el único requisito estricto, y la telemetría, que solo
informa, la última de los tres. El pulsador, con un plazo más largo, va
debajo. La asignación *rate monotonic*, por periodo, pondría el lazo por
encima del vigilante y el pulsador por encima de la telemetría. Las dos se
apartan de ella, pero no de la asignación por plazos. A cambio,
el vigilante interfiere con el lazo, pero su trabajo es corto, y el análisis
de tiempo de respuesta de la U5 permite comprobar que el lazo sigue
cumpliendo su plazo.

**Si una tarea periódica se retrasa.** Las tareas periódicas esperan con
`xTaskDelayUntil()`, que calcula cada despertar como el despertar previsto
anterior más un periodo. Si ese instante ya ha llegado, la tarea no espera:
la función vuelve enseguida, avanza la referencia un solo periodo y devuelve
`pdFALSE`. Tras un retraso de varios periodos, la tarea ejecuta seguidas las
activaciones atrasadas hasta alcanzar el tiempo real. En el lazo ocurre al
terminar `prueba bloquear` (apartado 9). Recuperar así los ciclos es una
decisión de diseño, no la única posible. En un lazo de control supone tomar
varias muestras casi a la vez, con un periodo de muestreo que deja de ser el
previsto. La alternativa es comprobar el valor que devuelve la función. Si
es `pdFALSE`, se toma como referencia el instante actual: la activación
atrasada se ejecuta, las demás se pierden y el periodo se conserva desde
ella, con otra fase (reto 8).

**La telemetría y la UART.** La consola instala la UART sin buffer de
transmisión: el tamaño es 0 en `uart_driver_install()`
(`componentes/consola/consola.c`). Sin buffer, cada escritura espera a que
sus caracteres entren en la FIFO de transmisión, de 128 bytes. Si un carácter
no cabe, la tarea se suspende hasta que en la FIFO quedan menos de 10 bytes.
A 115 200 baudios cada byte tarda 86,8 µs, y una línea de telemetría tiene
unos 90 bytes.

- Si la FIFO está vacía, la línea cabe y `printf()` vuelve enseguida.
- Si otra escritura ha dejado la FIFO tan llena que la línea no cabe, la
  telemetría espera a que salga por la UART: algo más de 10 ms, más que su
  plazo.
- Si otra tarea está a mitad de un `printf()`, la telemetría espera además a
  que termine, porque `stdout` tiene un solo cerrojo.

La otra escritura puede ser una respuesta de la consola, su eco o una traza
de ESP-IDF. Los cerrojos de `stdout` y de la UART tienen herencia de
prioridad, pero la herencia no acorta la espera: quien retiene la UART no
espera al procesador, espera a que salgan los bytes. RT5 es un requisito
suave: incumplirlo no causa daño, pero solo se puede asegurar cuando nada más
escribe en la UART.

Mientras espera a la UART, la telemetría no ocupa el procesador. Pero si
espera el cerrojo de `stdout` y lo tiene la consola, la consola hereda su
prioridad y retrasa al pulsador lo que tarde en terminar su `printf()`. La U5
analiza el caso y las formas de resolverlo, entre ellas dar a la UART un
buffer de transmisión.

### Máquina de estados

| Modo | Qué hace la consigna | Sale a |
| --- | --- | --- |
| ESPERA | No cambia | CERRANDO con la orden de cerrar, ABRIENDO con la de abrir |
| CERRANDO | Baja a la velocidad de aproximación, 20 mm/s | APRETANDO al detectar el contacto. ESPERA si se cierra del todo sin tocar nada. ABRIENDO con la orden de abrir |
| APRETANDO | Lazo de fuerza: baja si falta fuerza y sube si sobra | ABRIENDO con la orden de abrir |
| ABRIENDO | Va a la apertura máxima | ESPERA al llegar. CERRANDO con la orden de cerrar |
| FALLO | Queda en la posición medida | ESPERA con la orden de reconocer, si se dio después de entrar en FALLO |

La orden de FALLO del vigilante lleva a FALLO desde cualquier modo. También
en cualquier modo, si la fuerza pasa de 15 N o la corriente de 450 mA, la
consigna no baja de la posición medida más 0,5 mm, y la pinza deja de cerrar
en ese mismo ciclo (RT1). La corriente hace de segunda protección por si
falla el sensor de fuerza. Para que RT1 quepa en 10 ms, cada transacción I2C
tiene un plazo de 4 ms, y una lectura y una escritura por ciclo suman como
mucho 8 ms.

### Mecanismos

| Qué se comparte o se comunica | Entre | Mecanismo | Por qué ese |
| --- | --- | --- | --- |
| Las órdenes | `pulsador`, `consola` y `vigilante` → `apriete` | Cola de 4 elementos | Varias fuentes y un solo consumidor, que la vacía en cada ciclo sin esperar. La orden de FALLO va en cabeza, porque es la más urgente |
| El bus hacia el actuador y el ADC | Solo `apriete` | Un solo dueño | Ninguna otra tarea los toca, así que no necesitan cerrojo. Quien quiera algo del actuador se lo pide al lazo por su cola, como a una tarea guardiana (U4-S6) |
| El latido del lazo y los fallos del actuador | `apriete` → `vigilante` | Variables atómicas | Contadores e instantes que escribe una tarea y lee otra. Informar no espera ni toma cerrojos, así que no retrasa el lazo |
| El modo de la pinza | `apriete` → `vigilante`, `pulsador` | Variable atómica | Un solo dato que escribe solo el lazo |
| El estado y las medidas | `apriete`, `vigilante` y `telemetria` → `consola`, `telemetria` | Mutex con plazo de 2 ms | Varios datos que se leen juntos. Quien lo retiene solo copia unos números, sin escribir en la consola dentro (U4-S1) |
| La pulsación | Rutina de interrupción → `pulsador` | Notificación con valor | Avisa y lleva el instante del flanco, para medir RT4. La rutina no hace nada más (U4-S5) |
| Las entradas del lazo en FALLO | `apriete` → `vigilante` | Variable atómica | Un contador. El vigilante mira el modo cada 20 ms y el lazo puede entrar y salir de FALLO entre dos miradas, así que el vigilante consulta cuántas veces ha entrado |
| Los tiempos de CPU | `vigilante`, `apriete`, `pulsador` y `telemetria` → `consola` | Sección crítica | Cada tarea suma unos pocos números al empezar cada activación, y la consola los copia juntos o los borra. Son operaciones de microsegundos, como las del modelo de la pinza simulada (U4-S1) |

### Tareas de la pinza simulada

Aunque no es el sistema que se analiza, la pinza simulada también está
diseñada. Los datos de sus tareas están en
`componentes/pinza_simulador/tareas_simulador.h`. Van en el núcleo 0 en las
dos configuraciones. Así la interrupción del esclavo I2C, que se atiende en
el 0 por lo dicho en el apartado 1, y su tarea comparten núcleo tanto con
una placa como con dos. La consola del proyecto `simulador/` va en el
núcleo 1, como la del control.

| Tarea | Se activa | Prioridad | Qué hace |
| --- | --- | --- | --- |
| `esclavo` | Por evento: las retrollamadas del I2C, por una cola | 12 | Guarda la consigna y prepara la medida que pide el control |
| `modelo` | Periódica, 1 ms | 10 | Avanza el modelo, aplica la avería del sensor y actualiza la salida de fuerza |
| `panel` | Periódica, 500 ms | 3 | Escribe el estado si se le pide |
| `consola` | Por evento | 2 | Solo en el proyecto `simulador/`. Con una sola placa, los comandos `pinza` llegan por la consola del control |

El esclavo tiene la prioridad más alta porque, mientras no prepara la
medida, retiene la línea de reloj y el control espera. Esa espera la limita
`scl_wait_us` a 3 ms en `componentes/pinza_control/actuador.c`, y el
controlador I2C del ESP32-S3 la redondea a unos 3,3 ms, que caben en los
4 ms de la transacción. El maestro lee siempre los cinco bytes de la
medida, así que la FIFO de transmisión del esclavo queda vacía al terminar
cada lectura. La tarea no la vacía con `i2c_slave_reset_tx_fifo()` antes de
preparar la medida: esa función reinicia también la máquina de estados del
controlador I2C, y la documentación de ESP-IDF recomienda llamarla cuando el
maestro ya ha terminado la lectura. Llamada con la lectura en curso, el
esclavo deja de transmitir y el control recibe 0xFF en todos los bytes, sin
ningún error en la transacción.

El estado del modelo lo comparten el esclavo, el modelo, el panel y la
consola. Se protege con una sección crítica porque son unos pocos números
que se copian en microsegundos (U4-S1). La avería del sensor y el estado
del panel, activo o no, son datos sueltos y van en variables atómicas.

### Lo que decide cada proyecto

Los componentes no eligen pines, núcleos, puertos ni el prefijo de sus
comandos. Los reciben al iniciarse, y cada proyecto los fija en su `main`:

| | `controlador/` | `controlador/`, una sola placa | `simulador/` |
| --- | --- | --- | --- |
| Control de la pinza | Núcleo 1, I2C 0 | Núcleo 1, I2C 0 | No está |
| Pinza simulada | No está | Núcleo 0, I2C 1 | Núcleo 0, I2C 0 |
| Consola | Núcleo 1 | Núcleo 1 | Núcleo 1 |
| Grupos de la consola | `ctrl` | `ctrl` y `pinza` | `pinza` |
| Con «Incluir los comandos de prueba» | Además, `prueba` | Además, `prueba` | No hay opción |

La opción «Simular la pinza en esta placa» se declara en
`controlador/main/Kconfig.projbuild`, y `controlador/main/controlador.c` la
usa con `#if CONFIG_PINZA_SIMULAR_EN_ESTA_PLACA`. El componente
`pinza_simulador` se compila aunque la opción esté desactivada, porque la
documentación del sistema de construcción de ESP-IDF pide que `REQUIRES` y
`PRIV_REQUIRES` no dependan de la configuración. Pero como nada lo llama, el
enlazador lo deja fuera del programa.

La opción de los comandos de prueba es distinta: la declara el componente
del control, aunque su valor va en el `sdkconfig` de cada proyecto, y el
grupo `prueba` lo añade `controlador.c`.

### El código de prueba, solo en la compilación de prueba

Los comandos de prueba se activan con la opción «Incluir los comandos de
prueba» del menú «SEyTR - Control de la pinza», que viene desactivada.
`prueba bloquear` tiene dos partes: el comando y una comprobación dentro del
lazo que, cuando se le pide, lo deja ocupando el procesador. Las dos solo se
compilan con la opción. El código va entre
`#if CONFIG_PINZA_COMANDOS_DE_PRUEBA` y `#endif` en `apriete.c`,
`apriete.h`, `comandos_control.c` e `include/pinza_control.h`, y en
`controlador/main/controlador.c`, que añade el grupo `prueba` a la consola.

El código que provoca fallos para probar un sistema se suele insertar en el
código normal y activar con un interruptor en ejecución o con compilación
condicional. Aquí se usa la compilación condicional, para que ese código no
llegue al programa que se pone en servicio. Si la comprobación del lazo se
compilara siempre y solo se quitara el comando, se ejecutaría en cada ciclo
sin ningún efecto. Eso es código muerto, que la regla 2.2 de MISRA C:2012
prohíbe. Además, que el lazo no se colgara dependería de que nada escribiera
la variable que lo activa. El enlazador no elimina la comprobación, como hace
con la pinza simulada, porque está dentro del lazo, que sí se usa.

El lazo de la compilación de prueba no es, por tanto, exactamente el del
programa definitivo. Por eso los tiempos de respuesta se miden con la opción
desactivada.

### El tiempo de cómputo de cada tarea

El análisis de la U5 necesita el tiempo de cómputo de cada tarea: lo que
ocupa el procesador en cada activación, sin el tiempo que pasa bloqueada ni
el que la expulsan tareas de más prioridad. El comando `ctrl tiempos` da el
medio y el máximo de cada tarea del control, salvo la consola, que está en
otro componente y tiene la prioridad más baja. El máximo es el peor caso
observado, no el peor caso.

Lo mide `tiempos.c` con las estadísticas de ejecución de FreeRTOS (U3), que
`sdkconfig.defaults` activa con `esp_timer` como reloj, de 1 µs. FreeRTOS
acumula en cada tarea el tiempo que ha estado en ejecución, pero lo suma
cuando la tarea deja el procesador. Por eso cada tarea lee su acumulado al
empezar cada activación, justo después de la espera que la activa: en ese
momento ya incluye todo lo que consumió en la activación anterior, y la
diferencia entre dos lecturas seguidas es el tiempo de CPU de esa
activación. El tiempo medido incluye las interrupciones que llegan mientras
la tarea se ejecuta, como la del tick, y parte de los cambios de contexto,
que el análisis de la U5 trata aparte.

El lazo de apriete se bloquea en cada ciclo mientras espera a que terminen
sus dos transacciones I2C. A 100 kHz, cada byte con su confirmación ocupa unos
90 µs, y la lectura y la escritura suman unos 12 bytes, algo más de 1 ms,
sin contar lo que el esclavo retenga el reloj. Ese tiempo no cuenta como
tiempo de CPU, porque el procesador queda libre para otras tareas. El modelo
de tareas de la U5 da a cada tarea un tiempo de cómputo que se ejecuta sin
bloquearse a mitad, así que el análisis tiene que decidir cómo tratar esas
esperas.

Si el `sdkconfig` del proyecto tiene desactivadas las estadísticas, la
compilación se detiene con un mensaje que lo dice. Se activan en el menú de
configuración, en FreeRTOS > Kernel (configGENERATE_RUN_TIME_STATS) y en
FreeRTOS > Port (el reloj ESP Timer). También se puede borrar `sdkconfig`,
pero entonces hay que volver a activar las opciones propias del proyecto.

### El mapa de registros

Está en `componentes/pinza_i2c/include/pinza_i2c.h`, que comparten el
control y la pinza simulada para que no puedan discrepar.

| Registro | Sentido | Datos |
| --- | --- | --- |
| `0x01` consigna | Escritura | Posición objetivo en centésimas de mm, 2 bytes, el bajo primero. 0 es cerrada y 8000, abierta del todo |
| `0x10` medida | Lectura, con inicio repetido | Posición (2 bytes), corriente en mA (2 bytes) y un contador que avanza en cada paso del actuador (1 byte) |

La dirección del controlador del actuador, `0x2A`, es distinta de las del
BME280 (0x76 y 0x77), por si se cuelga del mismo bus.

### El sensor de fuerza y su filtro

El sensor da **125 mV por newton**, de 0 a 20 N, es decir, de 0 a 2500 mV.
Según la hoja de características del ESP32-S3, el ADC con atenuación de
12 dB mide de 0 a 2900 mV con un error total de ±50 mV una vez calibrado.
El rango cabe, y el error equivale a ±0,4 N.

La pinza simulada genera esa tensión como el valor medio de una señal PWM de
40 kHz con 10 bits de resolución, que el filtro RC alisa:

- **Constante de tiempo.** R·C = 10 kΩ · 100 nF = 1 ms. La salida llega al
  1 % de un escalón en unos 4,6 ms, menos que el periodo del lazo, 10 ms.
- **Rizado.** Con un periodo del PWM mucho menor que R·C, el rizado pico a
  pico es aproximadamente V·D·(1 − D)/(f·R·C), máximo con D = 0,5:
  3,3 V · 0,25/(40 000 Hz · 1 ms) ≈ 21 mV, unos ±0,08 N.
- **Resolución.** 3,3 V/1024 ≈ 3,2 mV por paso, unos 0,03 N.

La tensión alta del PWM es la de alimentación de la placa que genera la
señal, que puede diferir algo de 3,3 V y cambia en la misma proporción la
escala del sensor simulado.

## 7. Recorrido de lectura

Un orden posible, de lo más sencillo a lo más elaborado:

1. `componentes/pinza_i2c/include/pinza_i2c.h`: lo que acuerdan el control y
   la pinza.
2. `componentes/pinza_control/requisitos.h` y `tareas_control.h`, y
   `controlador/main/pines.h` y `tareas.h`: los requisitos, las tareas y los
   pines, cada cosa en un solo sitio.
3. `componentes/pinza_control/ordenes.h`: qué se le puede pedir a la pinza.
4. `componentes/pinza_control/apriete.c`, el lazo, que es el fichero
   central.
5. `actuador.c` y `sensor_fuerza.c`: los dos recursos que solo toca el lazo.
6. `vigilante.c`: quién vigila al lazo y por qué va por encima de él.
7. `pulsador.c`: una rutina de interrupción mínima y su tarea.
8. `estado.c`, `telemetria.c`, `tiempos.c` y `comandos_control.c`: lo que
   se comparte, lo que se mide y cómo se consulta.
9. `include/pinza_control.h`, `pinza_control.c` y `Kconfig.projbuild`: lo
   que ve quien usa el componente, en qué orden se crea todo y sus opciones,
   entre ellas la de los comandos de prueba.
10. `controlador/main/controlador.c` y `controlador/main/Kconfig.projbuild`:
    cómo arranca un proyecto el control, y la pinza simulada si se le pide,
    y cómo arma su consola con un grupo de comandos por destinatario.
11. `componentes/pinza_simulador/`: `modelo.c`, `esclavo.c`,
    `salida_fuerza.c`, `pinza_simulador.c` y `comandos_simulador.c`.
12. `simulador/main/simulador.c`: la placa que solo hace de pinza.

## 8. Dónde está cada concepto

| Unidad | Concepto | Dónde |
| --- | --- | --- |
| U1 | Requisito temporal con valor y clase | Apartado 5 y `componentes/pinza_control/requisitos.h` |
| U1 | Componentes propios, con cabecera pública y dependencias declaradas | `componentes/` y sus `CMakeLists.txt` |
| U1 | Opción propia en el menú de configuración, usada para incluir o no una parte del programa | `controlador/main/Kconfig.projbuild` y `controlador.c` |
| U1 | Compilación condicional del código de prueba | `componentes/pinza_control/Kconfig.projbuild` y `apriete.c` |
| U2 | Entrada con interrupción y antirrebote por confirmación | `componentes/pinza_control/pulsador.c` |
| U2 | ADC en modo de un disparo, con calibración | `componentes/pinza_control/sensor_fuerza.c` |
| U2 | I2C como maestro: escritura, y lectura de un registro con inicio repetido | `componentes/pinza_control/actuador.c` |
| U2 | I2C como esclavo | `componentes/pinza_simulador/esclavo.c` |
| U2 | PWM con LEDC | `componentes/pinza_simulador/salida_fuerza.c` |
| U2 | Consola de comandos con tabla, y grupos de comandos con prefijo | `componentes/consola/`, `comandos_control.c`, `comandos_simulador.c` y los `main` |
| U3 | Tareas periódicas con espera absoluta | `apriete.c`, `vigilante.c`, `telemetria.c` y `pinza_simulador.c` |
| U3 | Activaciones atrasadas de una tarea periódica | Apartado 6, «Si una tarea periódica se retrasa», y `apriete.c` |
| U3 | Prioridad, pila y periodo de cada tarea, en un solo sitio | `tareas_control.h` y `tareas_simulador.h` |
| U3 | Núcleo de cada tarea, decidido por el proyecto | Los `main/tareas.h` |
| U3 | Estadísticas de ejecución de FreeRTOS, para el tiempo de CPU de cada tarea | `componentes/pinza_control/tiempos.c` |
| U4 | Sección crítica con *spinlock* | `componentes/pinza_simulador/modelo.c` y `componentes/pinza_control/tiempos.c` |
| U4 | Operaciones atómicas | `vigilante.c`, `estado.c` y `pinza_simulador.c` |
| U4 | Mutex con plazo | `componentes/pinza_control/estado.c` |
| U4 | Cola entre tareas, y orden urgente en cabeza | `apriete.c` y `vigilante.c` |
| U4 | Cola desde una rutina de interrupción | `componentes/pinza_simulador/esclavo.c` |
| U4 | Notificación con valor desde una rutina de interrupción | `componentes/pinza_control/pulsador.c` |
| U4 | Un solo dueño de un recurso | `actuador.c` y `sensor_fuerza.c` |

## 9. Qué se espera ver

Lo esperado en las filas del cierre, del objeto rígido, de la fuerza de
12 N, del ensanchamiento del objeto y de las averías del sensor sale de una
simulación del lazo y del modelo en el PC, con los valores por omisión. El
resto se deduce de los periodos de las tareas. La última columna recoge lo
observado en la prueba en placa.

La fila de `prueba bloquear` necesita la compilación de prueba. Las demás, y
sobre todo las que miden tiempos, se hacen sin ella.

Lo observado se tomó con un ESP32-S3 por placa y con un condensador de
10 nF en el filtro, en lugar de los 100 nF del apartado 2. Con 10 nF, R·C
es de 0,1 ms y el rizado de la tensión del sensor es unas diez veces mayor
que el calculado en el apartado 6. Por eso la fuerza leída se dispersa más
de lo esperado. Salvo en la última fila, las cifras son de la configuración
de hardware en el lazo.

| Prueba | Esperado | Observado en placa |
| --- | --- | --- |
| `ctrl cerrar` con el objeto por omisión (40 mm, 2 N/mm) | Unos 2 s de aproximación desde 80 mm. Contacto, APRETANDO y 5 N en la banda unos 150 ms después del contacto. Corriente final de unos 165 mA | Aproximación de 80 a unos 39 mm en 1,9 s. RT2 de 140 a 150 ms. Corriente final de 160 a 166 mA. Equilibrio a 37,5 mm |
| `pinza objeto 40 10` y `ctrl cerrar` | La fuerza llega antes a la banda, en unos 40 ms: con un objeto más rígido, cada milímetro de consigna da más fuerza | RT2 de 50 ms. La diferencia con los 40 ms esperados está por debajo de un periodo del lazo, 10 ms, que es la resolución con que se anota RT2 |
| `ctrl fuerza 12` con el objeto por omisión | RT2 de unos 300 ms, justo en el límite, así que `ctrl medidas` puede darlo como cumplido o no. El requisito vale para la fuerza y el objeto por omisión | RT2 de 300,0 ms, cumplido justo en el límite (con una sola placa salió incumplido por microsegundos). La fuerza leída queda entre 11,4 y 12,5 N, con una corriente de 328 a 340 mA |
| `pinza objeto 40 10`, `ctrl cerrar` y, con la pinza apretando, `pinza objeto 42 10` | El objeto se ensancha de golpe y la fuerza salta a unos 24 N, con el sensor en su fondo de escala, 20 N. Hay sobrefuerza durante unos dos ciclos, la consigna se abre y la fuerza vuelve a 5 N. RT1 de pocos milisegundos | 2 ciclos con sobrefuerza y RT1 de 1,7 a 1,8 ms. La telemetría, cada 100 ms, no llega a mostrar el pico: en la línea siguiente la pinza ya está a 41,5 mm y unos 5 N |
| `pinza panel on` | Una línea con su estado cada 500 ms | Una línea cada 500 ms |
| `pinza sensor cero` con la pinza apretando | El control lee 0 N y sigue cerrando hasta que la corriente pasa de 450 mA. A partir de ahí la protección por corriente deja de cerrar: la corriente oscila entre unos 380 y 460 mA, y la fuerza real, la que da `pinza estado`, entre unos 13,5 y 16,8 N, por encima de la máxima en los picos. La alarma no se enciende | El control lee 0 N. La corriente oscila entre 384 y 462 mA y la fuerza real llega a 16,4 N, sin alarma |
| `pinza sensor ruido` con la pinza abierta, y `ctrl cerrar` | El ruido supera el umbral de contacto, 0,5 N, y la pinza detecta un contacto falso casi al empezar, hacia 79 mm. En APRETANDO sigue cerrando a 20 mm/s hasta tocar el objeto, y RT2 queda anotado como incumplido. Al final, la fuerza real está entre unos 4,8 y 5,3 N, y la leída, entre unos 4,1 y 5,9 N | Contacto falso a 79,4 mm, aproximación a 20 mm/s hasta el objeto y RT2 de 310 ms, incumplido. Fuerza real de 4,8 a 5,0 N. Fuerza leída de 3,5 a 6,1 N, más ancha que lo esperado por el filtro de 10 nF |
| `pinza sensor ruido` con la pinza apretando | La fuerza real se mantiene entre unos 4,7 y 5,4 N | Fuerza real de 4,6 a 5,0 N. El extremo bajo queda algo por debajo de lo esperado, porque en este montaje el control lee unos 0,1 N por encima de la fuerza real y aprieta algo menos |
| `prueba bloquear 100` | Alarma entre 20 y 40 ms después del último ciclo del lazo, y modo FALLO. Al acabar el bloqueo, el lazo ejecuta seguidos los ciclos atrasados, unos diez (apartado 6). Con la telemetría activada antes de la prueba, y con alguna línea ya escrita, la línea que tocaba durante el bloqueo sale tarde, porque la telemetría tiene menos prioridad que el lazo. `ctrl medidas` da RT5 incumplido, salvo que su instante nominal caiga en los últimos 10 ms del bloqueo. `ctrl reconocer` apaga la alarma | Alarma y FALLO con RT3 de 28,4 ms. Con la telemetría activa, la línea que tocaba durante el bloqueo sale 39 ms tarde y RT5 da 41,2 ms, incumplido. `ctrl reconocer` apaga la alarma |
| `pinza congelar on` | Alarma entre 20 y 40 ms después de la primera lectura sin avance. Con `pinza congelar off` y `ctrl reconocer`, la alarma se apaga | Alarma y FALLO con RT3 de 28,8 ms. `ctrl reconocer` con el actuador aún congelado deja la pinza en FALLO. Con `pinza congelar off` y `ctrl reconocer`, ESPERA |
| Desconectar SDA, o quitar su puente con una sola placa | Lo mismo que al congelar: el actuador no responde | Alarma y FALLO cada vez. Al reconectar y reconocer, las medidas vuelven a ser correctas. La pinza simulada cuenta alguna escritura rechazada, de las consignas cortadas a medias. En un caso, el maestro escribe `I2C bus is still busy but software timeout detected`: tras un NACK, `i2c_master.c` espera a que el bus quede libre durante el plazo de la transacción y, si no lo queda, reinicia la máquina de estados |
| El pulsador | RT4 entre unos 29 ms y algo más de 40 ms: el antirrebote, de 29 a 30 ms, más la espera en la cola, que llega a un periodo del lazo más lo que el lazo tarda en leerla | RT4 con un peor caso de 39,0 a 39,4 ms en tres series |
| `ctrl telemetria on` durante unos segundos, sin usar la consola | RT5 de pocos milisegundos | RT5 de 0,0 a 0,1 ms |
| `ctrl telemetria on` y, a la vez, `ctrl help` repetido en la consola | RT5 puede pasar de 10 ms: la línea espera a que salga por la UART lo que la consola ha dejado en la FIFO, y a que termine su `printf()` (apartado 6, «La telemetría y la UART») | RT5 de 5,7 ms con 6 `ctrl help` y de 10,9 ms, incumplido, con 7. El resultado depende de que una salida larga coincida con el instante de una línea |
| `ctrl tiempos` después de cerrar y abrir varias veces con el pulsador y con `ctrl telemetria on` | El tiempo de CPU medio y máximo de cada tarea, por debajo de su periodo o de su separación mínima. El máximo es el peor caso observado del tiempo de cómputo de cada tarea | C máximo: `vigilante` 52 µs, `apriete` 1,08 ms, `pulsador` 110 µs, `telemetria` 1,92 ms. La telemetría tarda unos 1,8 ms en las activaciones en las que escribe una línea y unos 20 µs en las demás, así que su media no representa a ninguna de las dos. Suma de C máx/periodo de las periódicas: 12,5 a 13 % |
| Las pruebas anteriores con una sola placa | La pinza se comporta igual. Los tiempos de `ctrl medidas` y de `ctrl tiempos` se comparan con los de dos placas | La pinza se comporta igual en todas las filas, y los requisitos cumplen o no como con dos placas. Los tiempos de CPU suben: `apriete` tiene un C máximo de 1,30 ms y la suma de C máx/periodo va del 14 al 15,5 %. Con `pinza panel on` y `ctrl telemetria on` a la vez, RT5 llega a 11,5 ms. El control lee la fuerza alrededor de un 4 % por debajo de la real. La pinza simulada cuenta entre 4 y 6 escrituras rechazadas por cada 10 000 consignas: el controlador de esclavo entrega en esos casos la consigna, completa y válida, junto con el byte siguiente del bus, y la tarea la rechaza por su largo |

## 10. Retos para seguir

1. **La ganancia del lazo de fuerza**, que se cambia en el menú de
   configuración. Con un objeto rígido, `pinza objeto 40 50`, ¿a partir de
   qué ganancia oscila la fuerza? ¿Por qué depende de la rigidez del objeto?
2. **La duración del ciclo del lazo**, medida con `esp_timer_get_time()`
   desde que empieza hasta que vuelve a esperar. ¿Cuánto más dura que el
   tiempo de CPU que da `ctrl tiempos`, y a qué se debe la diferencia? Con
   los tiempos de CPU, ¿qué utilización tiene el núcleo 1, y cómo se compara
   con la que da el análisis de la U5?
3. **El vigilante por debajo del lazo.** En la compilación de prueba, con
   esas prioridades, ¿qué pasa con RT3 al repetir `prueba bloquear 100`, y
   por qué?
4. **Un sensor de fuerza a 0 V.** Con `pinza sensor cero` y la pinza
   apretando, la fuerza real pasa de la máxima sin que se encienda la
   alarma. ¿Qué protección actúa y por qué no basta? ¿Cómo se podría
   detectar la avería con lo que el lazo ya lee en cada ciclo?
5. **Un sensor con ruido.** Con `pinza sensor ruido`, la pinza detecta un
   contacto que no existe. ¿Por qué? ¿Qué cambio en la detección del
   contacto lo evita, y cuánto tarda entonces en detectar el contacto real?
6. **La cola de órdenes.** Las órdenes de la consola, del pulsador y del
   vigilante llegan por la misma cola. ¿Qué pasaría si el lazo esperara en
   ella en lugar de leerla sin esperar?
7. **Una placa frente a dos.** El control y la pinza simulada van en núcleos
   distintos. ¿Qué comparten cuando están en la misma placa, y cómo cambia
   eso los tiempos de `ctrl medidas` y de `ctrl tiempos`?
8. **Los ciclos atrasados del lazo.** En la compilación de prueba, tras
   `prueba bloquear 100`, el lazo ejecuta seguidos los ciclos que perdió
   (apartado 6). ¿Cuántos son, y cuánto tarda en volver a su periodo? Para
   contarlos basta un contador de las veces que `xTaskDelayUntil()` devuelve
   `pdFALSE` en `tarea_apriete()`, de `apriete.c`. Con el lazo cambiado para
   que, en ese caso, la variable `ultimo` tome el valor de
   `xTaskGetTickCount()`, ¿cuántas activaciones se ejecutan al repetir la
   prueba, y cuándo vuelve el lazo a su periodo? En esta prueba la pinza
   está en FALLO y la consigna no cambia, así que solo cambia la
   temporización. Con la pinza apretando, ¿qué convendría más en un lazo de
   control, y por qué?

## 11. Fuentes

- Controlador I2C de ESP-IDF para el ESP32-S3, maestro y esclavo:
  [documentación](https://docs.espressif.com/projects/esp-idf/en/v6.1/esp32s3/api-reference/peripherals/i2c.html)
  y la cabecera
  [`i2c_slave.h`](https://github.com/espressif/esp-idf/blob/v6.1/components/esp_driver_i2c/include/driver/i2c_slave.h),
  con la nota sobre las resistencias de pull-up internas.
- Ejemplo de ESP-IDF de esclavo I2C que responde por registros,
  [`i2c_slave_network_sensor`](https://github.com/espressif/esp-idf/tree/v6.1/examples/peripherals/i2c/i2c_slave_network_sensor):
  el esquema de retrollamadas, cola y tarea que sigue `esclavo.c`.
- ADC de un disparo y su calibración:
  [ADC Oneshot Mode Driver](https://docs.espressif.com/projects/esp-idf/en/v6.1/esp32s3/api-reference/peripherals/adc/adc_oneshot.html)
  y
  [ADC Calibration Driver](https://docs.espressif.com/projects/esp-idf/en/v6.1/esp32s3/api-reference/peripherals/adc/adc_calibration.html).
- [LEDC](https://docs.espressif.com/projects/esp-idf/en/v6.1/esp32s3/api-reference/peripherals/ledc.html),
  con los relojes del ESP32-S3.
- [Sistema de construcción de ESP-IDF](https://docs.espressif.com/projects/esp-idf/en/v6.1/esp32s3/api-guides/build-system.html):
  `EXTRA_COMPONENT_DIRS`, y por qué `REQUIRES` y `PRIV_REQUIRES` no deben
  depender de la configuración.
- [API de FreeRTOS en ESP-IDF](https://docs.espressif.com/projects/esp-idf/en/v6.1/esp32s3/api-reference/system/freertos_idf.html):
  `xTaskDelayUntil()` no espera si el siguiente despertar ya ha pasado, y
  devuelve `pdFALSE` en ese caso. Que la referencia avance un solo periodo,
  espere o no, está en su implementación,
  [`tasks.c`](https://github.com/espressif/esp-idf/blob/v6.1/components/freertos/FreeRTOS-Kernel/tasks.c).
- [MISRA C:2012, regla 2.2](https://www.mathworks.com/help/bugfinder/ref/misrac2012rule2.2.html),
  en la documentación de Polyspace: la definición de código muerto.
- Patente [US 8 863 094](https://image-ppubs.uspto.gov/dirsearch-public/print/downloadPdf/8863094),
  «Framework for a software error inject tool»: en sus antecedentes describe
  como enfoque habitual insertar el código de inyección de errores en el
  código normal y activarlo con interruptores en ejecución o con
  compilación condicional.
- [Hoja de características del ESP32-S3](https://documentation.espressif.com/esp32-s3_datasheet_en.pdf):
  los pines del ADC1 (tabla 2-8) y el rango y el error del ADC con cada
  atenuación (tabla 5-6).
- El componente `consola` es una copia del de
  [SEyTR_bus_i2c_y_consola](https://github.com/SEyTR-MURA/SEyTR_bus_i2c_y_consola),
  con dos cambios: la prioridad, el núcleo y la pila de su tarea como
  parámetros, y `consola_grupo()` para los grupos de comandos con prefijo.

## Licencia

MIT. Ver `LICENSE`.
