# Pines de la placa — consultar SIEMPRE antes de asignar o cambiar un GPIO

> Fuente: datos de la placa aportados por el usuario (2026-11-22).
> La comprobación automática está en `src/BoardPins.h` (un `static_assert` en
> `src/main.cpp` impide compilar con un pin no recomendado o repetido).

## Placa

- **ESP32-S3 HW-678 V0.0.0** — clon de la **ESP32-S3-DevKitC-1**: 44 pines, doble USB-C.
- Módulo **N16R8** (16 MB de flash QIO + 8 MB de PSRAM **octal**). En PlatformIO se usa la
  definición `4d_systems_esp32s3_gen4_r8n16` (`memory_type = qio_opi`, 16 MB), que encaja
  con este módulo.
- **Voltaje lógico: 3,3 V en todos los GPIO. NO toleran 5 V** en pines de señal.

## Distribución física (vista superior, conectores USB hacia abajo)

### Lado izquierdo — J1 (de arriba abajo)

| Pin | Señal | Notas | Uso en ServoGate |
|---:|---|---|---|
| 01 | 3V3 | Salida regulada 3,3 V | |
| 02 | 3V3 | | |
| 03 | RST | EN / Reset | |
| 04 | GPIO 4 | ADC1_CH3, Touch 4 | **Entrada 1** (antigua alarma) |
| 05 | GPIO 5 | ADC1_CH4, Touch 5 | **Sensor de cierre** (polaridad elegible; por defecto BAJO = puerta cerrada) |
| 06 | GPIO 6 | ADC1_CH5, Touch 6 | **Entrada 2** |
| 07 | GPIO 7 | ADC1_CH6, Touch 7 | **Entrada 3** |
| 08 | GPIO 15 | ADC2_CH4, XTAL_32K_P | libre |
| 09 | GPIO 16 | ADC2_CH5, XTAL_32K_N | libre |
| 10 | GPIO 17 | ADC2_CH6, UART1 TX | **Relé 1 / salida 1 (abrir; relé o PWM)** |
| 11 | GPIO 18 | ADC2_CH7, UART1 RX | **Relé 2 / salida 2 (cerrar; relé o PWM)** |
| 12 | GPIO 8 | I2C SDA por defecto, Touch 8 | **Reloj DS3231** (I2C) |
| 13 | GPIO 3 | Strapping JTAG, Touch 3 | NO USAR |
| 14 | GPIO 46 | SOLO ENTRADA, strapping | NO USAR |
| 15 | GPIO 9 | I2C SCL por defecto, Touch 9 | **Reloj DS3231** (I2C) |
| 16 | GPIO 10 | SPI CS, Touch 10 | libre |
| 17 | GPIO 11 | SPI MOSI, Touch 11 | libre |
| 18 | GPIO 12 | SPI CLK, Touch 12 | libre |
| 19 | GPIO 13 | SPI MISO, Touch 13 | **Botón de valores de fábrica** |
| 20 | GPIO 14 | Touch 14 | **Servo (señal PWM)** |
| 21 | 5V | Entrada/salida 5 V | (masa común del servo: pin 22) |
| 22 | GND | | |

### Lado derecho — J3 (de arriba abajo)

| Pin | Señal | Notas | Uso en ServoGate |
|---:|---|---|---|
| 01 | GND | | |
| 02 | TX | GPIO 43 / UART0 TX | NO USAR (consola UART0) |
| 03 | RX | GPIO 44 / UART0 RX | NO USAR (consola UART0) |
| 04 | GPIO 1 | ADC1_CH0, Touch 1 | libre |
| 05 | GPIO 2 | ADC1_CH1, Touch 2 | libre |
| 06 | GPIO 42 | MTMS / JTAG | libre |
| 07 | GPIO 41 | MTDI / JTAG | libre |
| 08 | GPIO 40 | MTDO / JTAG | libre |
| 09 | GPIO 39 | MTCK / JTAG | libre |
| 10 | GPIO 38 | LED RGB integrado en algunas variantes | libre (alternativa del LED) |
| 11 | GPIO 37 | PSRAM octal | NO USAR |
| 12 | GPIO 36 | PSRAM octal | NO USAR |
| 13 | GPIO 35 | PSRAM octal | NO USAR |
| 14 | GPIO 0 | Botón BOOT, strapping | NO USAR |
| 15 | GPIO 45 | Strapping VDD_SPI | NO USAR |
| 16 | GPIO 48 | LED RGB WS2812 integrado (la mayoría de lotes) | **LED de estado** |
| 17 | GPIO 47 | | libre |
| 18 | GPIO 21 | | libre |
| 19 | GPIO 20 | USB nativo D+ | NO USAR (consola USB CDC) |
| 20 | GPIO 19 | USB nativo D− | NO USAR (consola USB CDC) |
| 21 | GND | | |
| 22 | GND | | |

## Restricciones

- **PSRAM octal:** GPIO 35, 36 y 37 están ocupados internamente en los módulos R8 (N8R8, N16R8).
- **USB nativo:** GPIO 19 y 20 van al USB-C marcado «USB». Este firmware usa la consola USB
  nativa (CDC): no tocarlos.
- **UART0:** GPIO 43 (TX) y 44 (RX), consola/programación por el puerto COM.
- **Strapping:** GPIO 0, 3, 45 y 46 definen el modo de arranque. No conectar cargas que
  fuercen un nivel al encender.
- **Solo entrada:** GPIO 46 no puede ser salida.
- **ADC:** si algún día se lee una señal analógica, usar ADC1 (GPIO 1–10); ADC2 (GPIO 11–20)
  da conflictos con el Wi-Fi activo.
- **XTAL_32K:** GPIO 15 y 16 pueden llevar un cristal de 32 kHz; en esta placa están en el
  conector y son de uso general, pero se dejan libres mientras haya otros pines.

**Pines seguros de propósito general:** GPIO 1, 2, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15,
16, 17, 18, 21, 38, 39, 40, 41, 42, 47 (lista copiada en `board::isGeneralPurpose`).

## Asignación de ServoGate (criterios)

| Función | GPIO | Conector | Por qué |
|---|---:|---|---|
| Entradas 1–3 | 4, 6, 7 | J1 pines 04, 06, 07 | Sin función especial. La 1 conserva GPIO4 (antigua alarma) |
| Sensor de cierre | 5 | J1 pin 05 | Entre las entradas; por defecto BAJO = puerta cerrada (pull-up interno: cable cortado = puerta abierta; invertible en la web) |
| Relé 1, relé 2 (par por pulsos, relé o PWM) | 17, 18 | J1 pines 10–11 | Seguidos, sin función especial en uso (UART1 no se usa) ni pines de arranque; cualquier GPIO admite LEDC (PWM) |
| Servo | 14 | J1 pin 20 | Al lado de 5V (pin 21) y GND (pin 22): señal y masa del servo juntas |
| Valores de fábrica | 13 | J1 pin 19 | Cerca de GND; pulsador a GND (pull-up interno) |
| LED de estado | 48 | J3 pin 16 | LED RGB integrado (si no enciende: 38) |
| Reloj DS3231 (SDA, SCL) | 8, 9 | J1 pines 12, 15 | Pines I2C por defecto del ESP32-S3. Módulo a 3,3 V (sus pull-up van a su VCC) |

Todo el cableado externo queda en el conector izquierdo **J1**.

## Al cambiar un pin

1. Elegir un GPIO de la lista de seguros que esté **libre** en la tabla de arriba.
2. Cambiar la constante en `src/main.cpp` (la compilación comprueba que sea seguro y no repetido).
3. Actualizar las tablas de este documento (columna «Uso en ServoGate» y criterios) y la
   sección *Conexiones* del README.
