#pragma once

#include <Arduino.h>

// Mensajes del firmware por el monitor serie, con etiqueta y nivel:
//   LOGE("wifi", "no se pudo ... %s", x);  ->  [wifi] ERROR: no se pudo ...
//   LOGW("sta", "...");                     ->  [sta] AVISO: ...
//   LOGI("puerta", "...");                  ->  [puerta] ...
//   LOGD("auth", "...");                    ->  [auth] ...   (solo depuración)
// La etiqueta y el formato deben ser textos literales; el salto de línea lo
// añade la macro. Nunca registrar claves ni contraseñas.
//
// El nivel se elige al compilar con SERVO_LOG_LEVEL (platformio.ini): lo que
// queda por encima ni siquiera se compila (no ocupa flash ni CPU).
//   1 = errores, 2 = + avisos, 3 = + información (por defecto), 4 = + depuración.
//
// Los bloques de informe (WifiReport, resumen y latido de App) no son mensajes
// de log: usan Serial directamente y se imprimen siempre.
#ifndef SERVO_LOG_LEVEL
#define SERVO_LOG_LEVEL 3
#endif

#define SERVO_LOG_PRINT(tag, prefix, fmt, ...) \
  Serial.printf("[" tag "] " prefix fmt "\n", ##__VA_ARGS__)

#if SERVO_LOG_LEVEL >= 1
#define LOGE(tag, fmt, ...) SERVO_LOG_PRINT(tag, "ERROR: ", fmt, ##__VA_ARGS__)
#else
#define LOGE(tag, fmt, ...) ((void)0)
#endif

#if SERVO_LOG_LEVEL >= 2
#define LOGW(tag, fmt, ...) SERVO_LOG_PRINT(tag, "AVISO: ", fmt, ##__VA_ARGS__)
#else
#define LOGW(tag, fmt, ...) ((void)0)
#endif

#if SERVO_LOG_LEVEL >= 3
#define LOGI(tag, fmt, ...) SERVO_LOG_PRINT(tag, "", fmt, ##__VA_ARGS__)
#else
#define LOGI(tag, fmt, ...) ((void)0)
#endif

#if SERVO_LOG_LEVEL >= 4
#define LOGD(tag, fmt, ...) SERVO_LOG_PRINT(tag, "", fmt, ##__VA_ARGS__)
#else
#define LOGD(tag, fmt, ...) ((void)0)
#endif
