#include "FormParser.h"

#include <cstring>

namespace form {

namespace {
int hexValue(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return -1;
}
}  // namespace

bool urlDecodeInPlace(char *text) {
  char *out = text;
  for (const char *in = text; *in != '\0'; ++in) {
    if (*in == '+') {
      *out++ = ' ';
    } else if (*in == '%') {
      const int hi = hexValue(in[1]);
      const int lo = hi >= 0 ? hexValue(in[2]) : -1;
      if (lo < 0) return false;
      const char decoded = static_cast<char>((hi << 4) | lo);
      if (decoded == '\0') return false;  // rechaza bytes nulos incrustados
      *out++ = decoded;
      in += 2;
    } else {
      *out++ = *in;
    }
  }
  *out = '\0';
  return true;
}

bool parseUnsigned(const char *text, size_t maxDigits, uint64_t maxValue, uint64_t &out) {
  const size_t len = strlen(text);
  // 19 cifras caben siempre en 64 bits: así el cálculo nunca desborda.
  if (len == 0 || len > maxDigits || len > 19) return false;
  uint64_t value = 0;
  for (size_t i = 0; i < len; ++i) {
    if (text[i] < '0' || text[i] > '9') return false;
    value = value * 10 + static_cast<uint64_t>(text[i] - '0');
  }
  if (value > maxValue) return false;
  out = value;
  return true;
}

bool parseSigned(const char *text, size_t maxDigits, int64_t minValue, int64_t maxValue, int64_t &out) {
  const bool negative = text[0] == '-';
  uint64_t magnitude = 0;
  if (!parseUnsigned(text + (negative ? 1 : 0), maxDigits, INT64_MAX, magnitude)) return false;
  const int64_t value = negative ? -static_cast<int64_t>(magnitude) : static_cast<int64_t>(magnitude);
  if (value < minValue || value > maxValue) return false;
  out = value;
  return true;
}

bool parseClock(const char *text, uint16_t &minuteOfDay) {
  if (strlen(text) != 5 || text[2] != ':') return false;
  const char hh[3] = {text[0], text[1], '\0'};
  const char mm[3] = {text[3], text[4], '\0'};
  uint64_t h = 0, m = 0;
  if (!parseUnsigned(hh, 2, 23, h) || !parseUnsigned(mm, 2, 59, m)) return false;
  minuteOfDay = static_cast<uint16_t>(h * 60 + m);
  return true;
}

bool parseDate(const char *text, size_t len, uint32_t &ymd) {
  if (len != 10 || text[4] != '-' || text[7] != '-') return false;
  char digits[9];
  memcpy(digits, text, 4);
  memcpy(digits + 4, text + 5, 2);
  memcpy(digits + 6, text + 8, 2);
  digits[8] = '\0';
  uint64_t value = 0;
  if (!parseUnsigned(digits, 8, 99999999, value)) return false;
  ymd = static_cast<uint32_t>(value);
  return true;
}

bool parseDateList(const char *text, uint32_t *out, size_t maxCount, size_t &count) {
  count = 0;
  const char *p = text;
  while (*p != '\0') {
    const char *comma = strchr(p, ',');
    const size_t len = comma != nullptr ? static_cast<size_t>(comma - p) : strlen(p);
    if (count >= maxCount) return false;
    if (!parseDate(p, len, out[count])) return false;
    ++count;
    if (comma == nullptr) break;
    p = comma + 1;
  }
  return true;
}

bool parseFlag(const char *text, bool &out) {
  if (strcmp(text, "1") == 0) {
    out = true;
    return true;
  }
  if (strcmp(text, "0") == 0) {
    out = false;
    return true;
  }
  return false;
}

}  // namespace form
