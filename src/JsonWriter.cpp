#include "JsonWriter.h"

#include <algorithm>
#include <cstdio>
#include <cstring>

void JsonWriter::beginObject(const char *key) { open(key, '{', '}'); }

void JsonWriter::beginArray(const char *key) { open(key, '[', ']'); }

void JsonWriter::open(const char *key, char opener, char closer) {
  prefix(key);
  if (depth_ >= kMaxDepth) {
    ok_ = false;  // anidamiento demasiado profundo: error de programación
    return;
  }
  put(opener);
  ++depth_;
  first_[depth_] = true;
  closers_[depth_] = closer;
}

void JsonWriter::end() {
  if (depth_ == 0) {
    ok_ = false;  // end() sin begin: error de programación
    return;
  }
  put(closers_[depth_]);
  --depth_;
}

void JsonWriter::prefix(const char *key) {
  if (depth_ > 0) {
    if (!first_[depth_]) put(',');
    first_[depth_] = false;
  }
  if (key != nullptr) {
    quoted(key);
    put(':');
  }
}

void JsonWriter::string(const char *key, const char *value) {
  prefix(key);
  quoted(value != nullptr ? value : "");
}

void JsonWriter::number(const char *key, int64_t value) {
  prefix(key);
  char text[24];
  const int n = snprintf(text, sizeof(text), "%lld", static_cast<long long>(value));
  if (n > 0) append(text, static_cast<size_t>(n));
}

void JsonWriter::boolean(const char *key, bool value) {
  prefix(key);
  append(value ? "true" : "false");
}

void JsonWriter::quoted(const char *text) {
  static const char kHex[] = "0123456789abcdef";
  put('"');
  for (const unsigned char *p = reinterpret_cast<const unsigned char *>(text); *p != '\0'; ++p) {
    const unsigned char c = *p;
    if (c < 0x20 || c == '<' || c == '>' || c == '&' || c == 0x7F) {
      const char escaped[6] = {'\\', 'u', '0', '0', kHex[c >> 4], kHex[c & 0x0F]};
      append(escaped, sizeof(escaped));
    } else {
      if (c == '"' || c == '\\') put('\\');
      put(static_cast<char>(c));
    }
  }
  put('"');
}

void JsonWriter::append(const char *text) { append(text, strlen(text)); }

void JsonWriter::append(const char *data, size_t len) {
  while (len > 0) {
    if (used_ == kBufferSize && !flush()) return;
    const size_t chunk = std::min(len, kBufferSize - used_);
    memcpy(buffer_ + used_, data, chunk);
    used_ += chunk;
    data += chunk;
    len -= chunk;
  }
}

bool JsonWriter::flush() {
  if (used_ > 0 && ok_) ok_ = write(buffer_, used_);
  used_ = 0;
  return ok_;
}

bool JsonWriter::finish() {
  if (depth_ != 0) ok_ = false;
  flush();
  return ok_;
}
