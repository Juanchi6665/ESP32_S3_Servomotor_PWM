#pragma once

#include <Arduino.h>
#include <esp_ota_ops.h>
#include <mbedtls/sha256.h>
#include <atomic>

// Actualización del firmware desde la web (OTA) con firma digital.
//
// El archivo que se sube es un paquete .sgota (tools/sign_firmware.py):
// cabecera + firma ECDSA P-256 + firmware. Mientras llega, el firmware se
// escribe en la partición OTA libre (borrando bloque a bloque, sin un borrado
// largo al principio) y se calcula su SHA-256. Al terminar, SOLO si la firma
// corresponde a la clave pública compilada (include/ota_key.h) se marca para
// arrancar. Si no, el equipo sigue con el firmware actual.
//
// Vuelta atrás automática: el firmware nuevo arranca "a prueba". update() lo
// confirma tras kConfirmAfterMs funcionando con la web en marcha. Si se cuelga
// o se reinicia antes, el bootloader vuelve solo al anterior; si no llega a
// estar sano en kGiveUpAfterMs, se fuerza esa vuelta atrás.
//
// Hilos: start/write/finish/abort desde la tarea HTTPS (una subida a la vez);
// begin()/update() desde setup()/loop(); el resto, desde cualquiera.
class FirmwareUpdater {
 public:
  enum class Result : uint8_t {
    Ok,
    NotConfigured,  // no hay clave pública compilada
    Busy,           // ya hay otra subida en curso
    BadPackage,     // no es un .sgota válido
    TooLarge,       // no cabe en la partición
    FlashError,
    BadImage,       // el firmware no es una imagen válida para este chip
    BadSignature,   // firma incorrecta o de otra clave
  };
  static const char *resultText(Result result);  // texto fijo para la web

  static bool configured();  // ¿se compiló con include/ota_key.h?

  void begin();                              // ¿arrancamos un firmware nuevo a prueba?
  void update(uint32_t nowMs, bool healthy);  // confirmación y reinicio pendiente

  Result start(size_t packageSize);
  Result write(const uint8_t *data, size_t len);
  Result finish();  // verifica la firma, marca para arrancar y pide el reinicio
  void abort();

  bool pendingVerify() const { return pendingVerify_.load(); }

 private:
  static constexpr size_t kHeaderSize = 16;
  static constexpr size_t kMaxSignature = 72;  // ECDSA P-256 en DER
  static constexpr uint32_t kConfirmAfterMs = 60000;
  static constexpr uint32_t kGiveUpAfterMs = 5UL * 60UL * 1000UL;
  static constexpr uint32_t kRestartDelayMs = 1500;  // deja que la web envíe su respuesta

  Result parseHeader();
  void reset();

  // Subida en curso (solo la tarea HTTPS mientras active_).
  std::atomic<bool> active_{false};
  const esp_partition_t *partition_ = nullptr;
  esp_ota_handle_t handle_ = 0;
  bool otaOpen_ = false;
  mbedtls_sha256_context sha_{};
  size_t packageSize_ = 0;
  size_t received_ = 0;  // bytes del paquete recibidos
  uint8_t head_[kHeaderSize + kMaxSignature] = {};
  size_t headSize_ = kHeaderSize;  // cabecera + firma, conocido tras leer la cabecera
  uint32_t firmwareSize_ = 0;
  uint16_t signatureSize_ = 0;

  std::atomic<bool> restartRequested_{false};
  std::atomic<uint32_t> restartRequestMs_{0};

  // Firmware a prueba (solo loop()).
  std::atomic<bool> pendingVerify_{false};
  bool healthy_ = false;
  uint32_t healthySinceMs_ = 0;
};
