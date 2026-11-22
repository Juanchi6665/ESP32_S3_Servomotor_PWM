#pragma once

#include <cstddef>
#include <cstdint>

// Validación estricta de campos de formularios web: solo se acepta el formato
// exacto esperado (nunca atoi, que acepta "12abc" o desborda en silencio).
// Funciones puras sin dependencias de Arduino ni ESP-IDF: se prueban en el PC.
namespace form {

// Decodifica application/x-www-form-urlencoded en el sitio ("%41" -> "A",
// "+" -> " "). Devuelve false si hay un %XX mal formado o un byte nulo incrustado.
bool urlDecodeInPlace(char *text);

// Entero sin signo: solo dígitos, 1..maxDigits cifras (máx. 19), dentro de [0, maxValue].
bool parseUnsigned(const char *text, size_t maxDigits, uint64_t maxValue, uint64_t &out);

// Entero con '-' opcional delante, dentro de [minValue, maxValue].
bool parseSigned(const char *text, size_t maxDigits, int64_t minValue, int64_t maxValue, int64_t &out);

// "HH:MM" (00:00-23:59) -> minutos desde medianoche.
bool parseClock(const char *text, uint16_t &minuteOfDay);

// "AAAA-MM-DD" (exactamente `len` = 10 caracteres) -> AAAAMMDD. Solo comprueba
// el formato: si la fecha existe lo decide quien llama (isValidDate).
bool parseDate(const char *text, size_t len, uint32_t &ymd);

// Lista "AAAA-MM-DD,AAAA-MM-DD,..." (puede estar vacía) -> out[0..count).
// Devuelve false si algún elemento está mal o hay más de maxCount.
bool parseDateList(const char *text, uint32_t *out, size_t maxCount, size_t &count);

// "1" -> true, "0" -> false; cualquier otra cosa no es válida.
bool parseFlag(const char *text, bool &out);

}  // namespace form
