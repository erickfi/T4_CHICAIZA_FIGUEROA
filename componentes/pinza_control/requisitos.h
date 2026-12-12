/* requisitos.h - los valores de los requisitos temporales, en un solo sitio.
 *
 * La tabla de requisitos del README tiene que decir lo mismo. Son decisiones
 * del ejemplo, no datos de una pinza real. El comando ctrl medidas compara con
 * ellos lo que se ha medido.
 */
#pragma once

/* RT1 (estricto): desde la muestra en la que se detecta la sobrefuerza
 * hasta que está enviada una consigna al menos 0,5 mm más abierta que la
 * posición medida. */
#define RT1_MAX_US      10000

/* RT2 (firme): desde el contacto hasta que la fuerza entra en la banda del
 * ±10 % alrededor del objetivo, con la fuerza objetivo y el objeto iniciales. */
#define RT2_MAX_US      300000

/* RT3 (firme): desde el último ciclo completo del lazo, o desde la primera
 * de las lecturas fallidas seguidas del actuador, hasta que se enciende la
 * alarma. */
#define RT3_MAX_US      50000

/* RT4 (suave): desde el flanco con el que empieza la pulsación hasta que el
 * lazo empieza a atender la orden. Incluye el antirrebote. */
#define RT4_MAX_US      50000

/* RT5 (suave): la línea k de la telemetría sale, como mucho, 10 ms después
 * de su instante nominal, k veces 100 ms desde la primera. */
#define RT5_MAX_US      10000
