#include "UserAccount.h"

#include <Preferences.h>
#include <cstring>
#include <esp_random.h>
#include <mbedtls/platform_util.h>

#include "Log.h"

namespace {
constexpr char kSaltKey[] = "salt";
constexpr char kHashKey[] = "hash";
constexpr char kIterKey[] = "iter";
constexpr uint32_t kMinIterations = 10000;  // como el mínimo de generate_secrets.py
}  // namespace

void UserAccount::begin() {
  enabled_ = false;
  Preferences prefs;
  if (!prefs.begin(kNvsNamespace, true)) return;  // no existe aún: desactivado
  // isKey() antes de leer: una clave inexistente imprime un error en el monitor.
  if (prefs.isKey(kSaltKey) && prefs.isKey(kHashKey) && prefs.isKey(kIterKey)) {
    const uint32_t iterations = prefs.getUInt(kIterKey, 0);
    if (prefs.getBytes(kSaltKey, salt_, sizeof(salt_)) == sizeof(salt_) &&
        prefs.getBytes(kHashKey, hash_, sizeof(hash_)) == sizeof(hash_) && iterations >= kMinIterations) {
      iterations_ = iterations;
      enabled_ = true;
    }
  }
  prefs.end();
  if (!enabled_) {
    mbedtls_platform_zeroize(hash_, sizeof(hash_));
    mbedtls_platform_zeroize(salt_, sizeof(salt_));
  }
  LOGI("auth", "Usuario (solo Control): %s", enabled_ ? "activado" : "desactivado");
}

bool UserAccount::credentials(WebAuth::Credentials &out) const {
  if (!enabled_) return false;
  out = {salt_, sizeof(salt_), hash_, iterations_};
  return true;
}

bool UserAccount::setPassword(const char *password) {
  uint8_t salt[kSaltLen];
  uint8_t hash[WebAuth::kHashLen];
  esp_fill_random(salt, sizeof(salt));  // sal nueva en cada cambio
  if (!WebAuth::derive(password, salt, sizeof(salt), kPbkdf2Iterations, hash)) {
    mbedtls_platform_zeroize(hash, sizeof(hash));
    LOGE("auth", "PBKDF2 fallo: la contrasena de Usuario no cambia");
    return false;  // nada tocado: sigue como estaba
  }

  bool ok = false;
  Preferences prefs;
  if (prefs.begin(kNvsNamespace, false)) {
    // Primero se borra lo anterior: si se corta a medias, queda desactivado
    // (fallo cerrado), nunca un hash mezclado con otra sal.
    prefs.clear();
    ok = prefs.putBytes(kSaltKey, salt, sizeof(salt)) == sizeof(salt) &&
         prefs.putBytes(kHashKey, hash, sizeof(hash)) == sizeof(hash) &&
         prefs.putUInt(kIterKey, kPbkdf2Iterations) == sizeof(uint32_t);
    if (!ok) prefs.clear();
    prefs.end();
  }

  if (ok) {
    memcpy(salt_, salt, sizeof(salt_));
    memcpy(hash_, hash, sizeof(hash_));
    iterations_ = kPbkdf2Iterations;
    enabled_ = true;
    LOGI("auth", "Contrasena de Usuario cambiada");
  } else {
    // NVS borrado (o no se pudo abrir): en RAM también desactivado (fallo cerrado).
    enabled_ = false;
    mbedtls_platform_zeroize(salt_, sizeof(salt_));
    mbedtls_platform_zeroize(hash_, sizeof(hash_));
    LOGE("auth", "No se pudo guardar la contrasena de Usuario");
  }
  mbedtls_platform_zeroize(hash, sizeof(hash));
  mbedtls_platform_zeroize(salt, sizeof(salt));
  return ok;
}

bool UserAccount::disable() {
  enabled_ = false;
  mbedtls_platform_zeroize(salt_, sizeof(salt_));
  mbedtls_platform_zeroize(hash_, sizeof(hash_));
  Preferences prefs;
  bool ok = prefs.begin(kNvsNamespace, false);
  if (ok) {
    ok = prefs.clear();
    prefs.end();
  }
  LOGI("auth", "Usuario desactivado%s", ok ? "" : " (ERROR al borrar NVS: sigue desactivado hasta reiniciar)");
  return ok;
}
