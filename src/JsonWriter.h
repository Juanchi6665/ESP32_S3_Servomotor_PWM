#pragma once

#include <cstddef>
#include <cstdint>

// Escribe JSON de forma incremental: pone las comas, las comillas y los cierres,
// y escapa SIEMPRE el texto. Imprescindible con datos ajenos como los SSID:
// cualquiera cerca puede crear una red llamada  "};alert(1)//  o  <script>.
// Además de " y \ se escapan < > & y los caracteres de control como \u00XX,
// para que nunca se interpreten como HTML.
//
// Es una clase abstracta: el destino lo decide la clase hija implementando
// write() (HttpJsonWriter lo envía por trozos HTTP; en las pruebas, a una
// cadena). Usa un búfer pequeño fijo: el tamaño del JSON no tiene límite.
//
//   w.beginObject();
//   w.string("state", "open");  w.number("angle", 90);  w.boolean("ok", true);
//   w.beginArray("dates");  w.item("2026-01-01");  w.end();
//   w.end();
//   bool ok = w.finish();
//
// Sin dependencias de Arduino ni ESP-IDF: se prueba en el PC.
class JsonWriter {
 public:
  virtual ~JsonWriter() = default;

  // `key` = nullptr dentro de un array o para la raíz.
  void beginObject(const char *key = nullptr);
  void beginArray(const char *key = nullptr);
  void end();  // cierra el último objeto o array abierto

  void string(const char *key, const char *value);  // nullptr se escribe como ""
  void number(const char *key, int64_t value);
  void boolean(const char *key, bool value);
  void item(const char *value) { string(nullptr, value); }  // texto dentro de un array

  // Vacía el búfer. false si alguna escritura falló o quedó algo sin cerrar.
  bool finish();
  bool ok() const { return ok_; }

 protected:
  // Recibe el JSON por trozos, en orden. Devuelve false si no pudo escribirlo.
  virtual bool write(const char *data, size_t len) = 0;

 private:
  static constexpr size_t kBufferSize = 256;
  static constexpr size_t kMaxDepth = 8;

  void open(const char *key, char opener, char closer);
  void prefix(const char *key);  // coma (si no es el primero) + "clave":
  void quoted(const char *text);
  void put(char c) { append(&c, 1); }
  void append(const char *text);
  void append(const char *data, size_t len);
  bool flush();

  char buffer_[kBufferSize];
  size_t used_ = 0;
  size_t depth_ = 0;
  bool first_[kMaxDepth + 1] = {};  // ¿aún no hay elementos en ese nivel?
  char closers_[kMaxDepth + 1] = {};
  bool ok_ = true;
};
