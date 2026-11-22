#include "FirmwareUpdater.h"

#include <cstring>
#include <mbedtls/pk.h>

#include "Log.h"

#if __has_include("ota_key.h")
#include "ota_key.h"
#define SERVO_HAS_OTA_KEY 1
#else
#define SERVO_HAS_OTA_KEY 0  // sin `tools/sign_firmware.py init`: OTA desactivada
#endif

// El core Arduino confirma un firmware nuevo nada más arrancar (antes de
// setup()). Devolviendo true aquí la confirmación la hace FirmwareUpdater::update()
// cuando el equipo demuestra que funciona; si no, el bootloader vuelve al anterior.
// (Función débil del core en C: hace falta extern "C".)
extern "C" bool verifyRollbackLater() { return true; }

namespace {
constexpr uint8_t kMagic[8] = {'S', 'G', 'O', 'T', 'A', 1, 0, 0};

uint32_t readLe32(const uint8_t *p) {
  return static_cast<uint32_t>(p[0]) | static_cast<uint32_t>(p[1]) << 8 |
         static_cast<uint32_t>(p[2]) << 16 | static_cast<uint32_t>(p[3]) << 24;
}

uint16_t readLe16(const uint8_t *p) { return static_cast<uint16_t>(p[0] | p[1] << 8); }

bool verifySignature(const uint8_t hash[32], const uint8_t *signature, size_t size) {
#if SERVO_HAS_OTA_KEY
  mbedtls_pk_context pk;
  mbedtls_pk_init(&pk);
  // mbedTLS exige que la longitud del PEM incluya el '\0' final (sizeof lo incluye).
  const bool ok =
      mbedtls_pk_parse_public_key(&pk, reinterpret_cast<const unsigned char *>(ota_key::kPublicKeyPem),
                                  sizeof(ota_key::kPublicKeyPem)) == 0 &&
      mbedtls_pk_can_do(&pk, MBEDTLS_PK_ECKEY) &&
      mbedtls_pk_verify(&pk, MBEDTLS_MD_SHA256, hash, 32, signature, size) == 0;
  mbedtls_pk_free(&pk);
  return ok;
#else
  (void)hash;
  (void)signature;
  (void)size;
  return false;
#endif
}
}  // namespace

const char *FirmwareUpdater::resultText(Result result) {
  switch (result) {
    case Result::Ok: return "ok";
    case Result::NotConfigured: return "OTA no configurada (falta la clave de firma)";
    case Result::Busy: return "ya hay una actualización en curso";
    case Result::BadPackage: return "el archivo no es un paquete .sgota válido";
    case Result::TooLarge: return "el firmware no cabe en la partición";
    case Result::FlashError: return "error al escribir en la flash";
    case Result::BadImage: return "el firmware no es válido para este equipo";
    case Result::BadSignature: return "firma no válida: no es un firmware tuyo";
  }
  return "error";
}

bool FirmwareUpdater::configured() { return SERVO_HAS_OTA_KEY != 0; }

void FirmwareUpdater::begin() {
  const esp_partition_t *running = esp_ota_get_running_partition();
  esp_ota_img_states_t state;
  const bool pending = running != nullptr && esp_ota_get_state_partition(running, &state) == ESP_OK &&
                       state == ESP_OTA_IMG_PENDING_VERIFY;
  pendingVerify_ = pending;
  if (pending) {
    LOGW("ota", "Firmware nuevo a prueba: se confirma tras %lu s funcionando (si no, vuelve al anterior)",
         static_cast<unsigned long>(kConfirmAfterMs / 1000));
  }
  if (!configured()) LOGI("ota", "Actualizacion web desactivada (tools/sign_firmware.py init)");
}

void FirmwareUpdater::update(uint32_t nowMs, bool healthy) {
  if (restartRequested_.load() && nowMs - restartRequestMs_.load() >= kRestartDelayMs) {
    LOGI("ota", "Reiniciando con el firmware nuevo...");
    Serial.flush();
    ESP.restart();
  }
  if (!pendingVerify_.load()) return;

  if (healthy && !healthy_) healthySinceMs_ = nowMs;
  healthy_ = healthy;
  if (healthy_ && nowMs - healthySinceMs_ >= kConfirmAfterMs) {
    if (esp_ota_mark_app_valid_cancel_rollback() == ESP_OK) {
      pendingVerify_ = false;
      LOGI("ota", "Firmware nuevo confirmado");
    }
    return;
  }
  if (!healthy_ && nowMs >= kGiveUpAfterMs) {
    LOGE("ota", "el firmware nuevo no llega a funcionar: volviendo al anterior");
    Serial.flush();
    esp_ota_mark_app_invalid_rollback_and_reboot();  // no vuelve si hay versión anterior
    pendingVerify_ = false;  // no había anterior válida: seguir con esta
  }
}

void FirmwareUpdater::reset() {
  if (otaOpen_) esp_ota_abort(handle_);
  otaOpen_ = false;
  handle_ = 0;
  mbedtls_sha256_free(&sha_);
  partition_ = nullptr;
  packageSize_ = received_ = 0;
  headSize_ = kHeaderSize;
  firmwareSize_ = 0;
  signatureSize_ = 0;
  memset(head_, 0, sizeof(head_));
}

FirmwareUpdater::Result FirmwareUpdater::start(size_t packageSize) {
  if (!configured()) return Result::NotConfigured;
  bool expected = false;
  if (!active_.compare_exchange_strong(expected, true)) return Result::Busy;
  if (restartRequested_.load()) {  // ya hay uno instalado esperando el reinicio
    active_ = false;
    return Result::Busy;
  }
  reset();
  if (packageSize <= kHeaderSize) {
    active_ = false;
    return Result::BadPackage;
  }
  partition_ = esp_ota_get_next_update_partition(nullptr);
  if (partition_ == nullptr) {
    active_ = false;
    return Result::FlashError;
  }
  if (packageSize > partition_->size + kHeaderSize + kMaxSignature) {
    active_ = false;
    return Result::TooLarge;
  }
  packageSize_ = packageSize;
  mbedtls_sha256_init(&sha_);
  mbedtls_sha256_starts(&sha_, 0);  // 0 = SHA-256 (no SHA-224)
  LOGI("ota", "Recibiendo firmware (%u bytes) en la particion %s", static_cast<unsigned>(packageSize),
       partition_->label);
  return Result::Ok;
}

FirmwareUpdater::Result FirmwareUpdater::parseHeader() {
  if (memcmp(head_, kMagic, sizeof(kMagic)) != 0) return Result::BadPackage;
  firmwareSize_ = readLe32(head_ + 8);
  signatureSize_ = readLe16(head_ + 12);
  if (readLe16(head_ + 14) != 0 || signatureSize_ == 0 || signatureSize_ > kMaxSignature ||
      firmwareSize_ == 0) {
    return Result::BadPackage;
  }
  if (firmwareSize_ > partition_->size) return Result::TooLarge;
  headSize_ = kHeaderSize + signatureSize_;
  if (packageSize_ != headSize_ + firmwareSize_) return Result::BadPackage;

  // Borra la partición bloque a bloque según se escribe (sin una espera larga ahora).
  if (esp_ota_begin(partition_, OTA_WITH_SEQUENTIAL_WRITES, &handle_) != ESP_OK) {
    return Result::FlashError;
  }
  otaOpen_ = true;
  return Result::Ok;
}

FirmwareUpdater::Result FirmwareUpdater::write(const uint8_t *data, size_t len) {
  if (!active_.load()) return Result::BadPackage;
  if (received_ + len > packageSize_) return Result::BadPackage;

  // 1) Cabecera y firma: se guardan en head_.
  while (len > 0 && received_ < headSize_) {
    const size_t take = min(len, headSize_ - received_);
    memcpy(head_ + received_, data, take);
    const bool headerJustCompleted = received_ < kHeaderSize && received_ + take >= kHeaderSize;
    received_ += take;
    data += take;
    len -= take;
    if (headerJustCompleted) {
      const Result r = parseHeader();  // ahora se conoce headSize_ (cabecera + firma)
      if (r != Result::Ok) return r;
    }
  }
  // 2) Firmware: a la flash y al SHA-256.
  if (len > 0) {
    if (esp_ota_write(handle_, data, len) != ESP_OK) return Result::FlashError;
    mbedtls_sha256_update(&sha_, data, len);
    received_ += len;
  }
  return Result::Ok;
}

FirmwareUpdater::Result FirmwareUpdater::finish() {
  if (!active_.load() || !otaOpen_ || received_ != packageSize_) {
    abort();
    return Result::BadPackage;
  }
  uint8_t hash[32];
  mbedtls_sha256_finish(&sha_, hash);

  // esp_ota_end comprueba que la imagen es válida para este chip (cabecera, sumas).
  const esp_err_t end = esp_ota_end(handle_);
  otaOpen_ = false;
  if (end != ESP_OK) {
    abort();
    return end == ESP_ERR_OTA_VALIDATE_FAILED ? Result::BadImage : Result::FlashError;
  }
  if (!verifySignature(hash, head_ + kHeaderSize, signatureSize_)) {
    LOGW("ota", "Firma no valida: firmware rechazado");
    abort();
    return Result::BadSignature;
  }
  if (esp_ota_set_boot_partition(partition_) != ESP_OK) {
    abort();
    return Result::FlashError;
  }
  LOGI("ota", "Firmware verificado (%lu bytes): arrancara desde %s",
       static_cast<unsigned long>(firmwareSize_), partition_->label);
  reset();
  restartRequestMs_ = millis();
  restartRequested_ = true;
  active_ = false;
  return Result::Ok;
}

void FirmwareUpdater::abort() {
  reset();
  active_ = false;
}
