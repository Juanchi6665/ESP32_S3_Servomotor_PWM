#pragma once

#include <Arduino.h>
#include <atomic>

#include "DebouncedInput.h"

// Restablecer valores de fábrica, en dos niveles:
//   Wifi: olvida la red Wi-Fi cliente guardada (vuelve la red propia «Servo»).
//         El reinicio cierra además las sesiones y levanta los bloqueos de login.
//   All:  además borra el tipo de servo, ángulos, horario, fechas anuladas,
//         zona horaria, nombres y asociaciones de actuadores y entradas, y el
//         último estado del servo y de los relés.
// En ambos casos se reinicia el ESP32.
//
// NO borra la contraseña de administrador, la red propia ni el certificado:
// están grabados en el firmware (secrets.h). Así, quien tenga acceso físico al
// pin puede restablecer la configuración, pero no adueñarse de la web.
//
// Pin (pull-up interno, activo en BAJO, con antirrebote de kDebounceMs):
//   soltar antes de wifiHoldMs        -> cancelado
//   soltar entre wifiHoldMs y allHoldMs -> Wifi
//   mantener hasta allHoldMs          -> All (sin esperar a soltar)
// Si ya está en bajo al arrancar, se ignora hasta que vuelva a alto (evita un
// bucle de borrados si el pin queda conectado a GND por error).
//
// Web: request() (la web exige antes la contraseña de administrador).
class FactoryReset {
 public:
  enum class Scope : uint8_t { None = 0, Wifi = 1, All = 2 };
  // Lo que pasaría con el botón ahora (para el LED). WifiReady/AllReady también
  // mientras hay un borrado pedido (pin o web) esperando a ejecutarse.
  enum class Stage : uint8_t { Idle, Holding, WifiReady, AllReady };

  FactoryReset(uint8_t pin, uint32_t wifiHoldMs, uint32_t allHoldMs)
      : input_(pin, kDebounceMs), wifiHoldMs_(wifiHoldMs), allHoldMs_(allHoldMs) {}

  void begin();
  void request(Scope scope, const char *source);  // thread-safe
  void update(uint32_t nowMs);  // solo desde loop(): lee el pin y ejecuta el borrado
  Stage stage(uint32_t nowMs) const;  // solo desde loop()

  uint8_t pin() const { return input_.pin(); }
  uint32_t wifiHoldSeconds() const { return wifiHoldMs_ / 1000; }
  uint32_t allHoldSeconds() const { return allHoldMs_ / 1000; }
  static const char *scopeName(Scope scope);

 private:
  // Margen entre la petición y el borrado: deja que la web envíe su respuesta.
  static constexpr uint32_t kExecuteDelayMs = 1500;
  // Un botón rebota unos pocos ms al pulsarlo y al soltarlo.
  static constexpr uint32_t kDebounceMs = 50;

  void readPin(uint32_t nowMs);
  void perform(Scope scope);

  DebouncedInput input_;
  const uint32_t wifiHoldMs_;
  const uint32_t allHoldMs_;

  // Lectura del pin (solo loop()).
  bool armed_ = false;  // se ha visto el pin en alto desde el arranque
  bool warned_ = false;
  bool holding_ = false;
  bool wifiStageAnnounced_ = false;
  uint32_t lowSinceMs_ = 0;
  uint32_t lastCountdownSec_ = 0;

  std::atomic<uint8_t> requested_{0};  // Scope pedido (el mayor gana)
  std::atomic<const char *> source_{nullptr};
  uint32_t requestSeenMs_ = 0;
  bool requestSeen_ = false;
};
