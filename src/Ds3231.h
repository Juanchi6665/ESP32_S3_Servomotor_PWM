#pragma once

#include <Arduino.h>

// Reloj DS3231 por I2C (dirección 0x68). Guarda la hora en UTC con su pila
// mientras el ESP32 está sin alimentación. La conversión de registros está en
// RtcCodec (código puro, probado en el PC).
//
// Bit OSF (registro de estado 0x0F, bit 7): el oscilador se paró (pila agotada o
// módulo nuevo): la hora del módulo no vale hasta que se escriba otra.
//
// Solo desde la tarea de loop() (TimeKeeper::update): Wire no se comparte.
class Ds3231 {
 public:
  static constexpr uint8_t kAddress = 0x68;
  static constexpr uint32_t kBusHz = 100000;   // modo estándar: cables largos sin problema
  static constexpr uint16_t kTimeoutMs = 20;   // un módulo ausente no bloquea loop()

  enum class ReadResult : uint8_t {
    Ok,       // hora válida en `utcEpoch`
    Absent,   // no responde en el bus
    Stopped,  // OSF a 1 o registros imposibles: sin hora válida
  };

  Ds3231(uint8_t sdaPin, uint8_t sclPin);

  void begin();    // inicia el bus I2C (no falla si no hay módulo)
  bool present();  // ¿responde en 0x68?
  ReadResult read(int64_t &utcEpoch);
  bool write(int64_t utcEpoch);  // pone en hora, arranca el oscilador y borra OSF

  uint8_t sdaPin() const { return sda_; }
  uint8_t sclPin() const { return scl_; }

 private:
  bool readRegisters(uint8_t first, uint8_t *out, size_t count);
  bool writeRegisters(uint8_t first, const uint8_t *data, size_t count);

  const uint8_t sda_;
  const uint8_t scl_;
  bool busReady_ = false;
};
