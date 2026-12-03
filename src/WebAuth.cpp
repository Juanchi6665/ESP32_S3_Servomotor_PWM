#include "WebAuth.h"

#include <cstring>
#include <esp_random.h>
#include <mbedtls/pkcs5.h>
#include <mbedtls/platform_util.h>

#include "Log.h"
#include "UserAccount.h"

namespace {
// Compara dos cadenas en tiempo constante respecto al contenido: recorre
// SIEMPRE los `len` bytes y acumula diferencias con OR, así el tiempo no
// depende de en qué posición aparece la primera diferencia.
bool constantTimeEquals(const char *a, const char *b, size_t len) {
  uint8_t diff = 0;
  for (size_t i = 0; i < len; ++i) diff |= static_cast<uint8_t>(a[i] ^ b[i]);
  return diff == 0;
}
}  // namespace

WebAuth::WebAuth(const Credentials &admin, const UserAccount &users) : admin_(admin), users_(users) {}

void WebAuth::randomToken(char *out) {
  // esp_fill_random usa el RNG por hardware; con la radio Wi-Fi activa es
  // entropía real (ver "Random Number Generation" en la documentación de ESP-IDF).
  uint8_t raw[kTokenHexLen / 2];
  esp_fill_random(raw, sizeof(raw));
  static const char kHex[] = "0123456789abcdef";
  for (size_t i = 0; i < sizeof(raw); ++i) {
    out[2 * i] = kHex[raw[i] >> 4];
    out[2 * i + 1] = kHex[raw[i] & 0x0F];
  }
  out[kTokenHexLen] = '\0';
  mbedtls_platform_zeroize(raw, sizeof(raw));
}

bool WebAuth::derive(const char *password, const uint8_t *salt, size_t saltLen, uint32_t iterations,
                     uint8_t *out) {
  const uint32_t startMs = millis();
  const int rc = mbedtls_pkcs5_pbkdf2_hmac_ext(
      MBEDTLS_MD_SHA256, reinterpret_cast<const unsigned char *>(password), strlen(password), salt,
      saltLen, iterations, kHashLen, out);
  LOGD("auth", "PBKDF2 (%lu iteraciones) tardo %lu ms", static_cast<unsigned long>(iterations),
       static_cast<unsigned long>(millis() - startMs));
  return rc == 0;
}

bool WebAuth::verifyPassword(Role role, const char *password) const {
  Credentials credentials = admin_;
  if (role == Role::User && !users_.credentials(credentials)) return false;  // desactivado
  uint8_t derived[kHashLen];
  const bool ok = derive(password, credentials.salt, credentials.saltLen, credentials.iterations, derived) &&
                  constantTimeEquals(reinterpret_cast<const char *>(derived),
                                     reinterpret_cast<const char *>(credentials.hash), kHashLen);
  mbedtls_platform_zeroize(derived, sizeof(derived));  // no dejar restos en RAM
  return ok;
}

WebAuth::ClientRecord *WebAuth::recordFor(uint32_t ip, uint32_t nowMs) {
  ClientRecord *freeSlot = nullptr;
  ClientRecord *victim = nullptr;  // registro no bloqueado con el fallo más antiguo
  for (ClientRecord &record : clients_) {
    if (record.used && record.ip == ip) return &record;
    if (!record.used) {
      if (freeSlot == nullptr) freeSlot = &record;
    } else if (remainingLockMs(record, nowMs) == 0 &&
               (victim == nullptr ||
                nowMs - record.lastFailureMs > nowMs - victim->lastFailureMs)) {
      victim = &record;
    }
  }
  // Nunca se reutiliza un registro bloqueado: rotar IPs no sirve para "olvidar"
  // un bloqueo. Si todos están bloqueados se devuelve nullptr (fallo cerrado).
  ClientRecord *slot = freeSlot != nullptr ? freeSlot : victim;
  if (slot != nullptr) {
    *slot = ClientRecord{};
    slot->used = true;
    slot->ip = ip;
  }
  return slot;
}

uint32_t WebAuth::shortestLockMs(uint32_t nowMs) const {
  uint32_t shortest = kMaxLockMs;
  for (const ClientRecord &record : clients_) {
    const uint32_t remaining = remainingLockMs(record, nowMs);
    if (remaining > 0 && remaining < shortest) shortest = remaining;
  }
  return shortest;
}

uint32_t WebAuth::remainingLockMs(const ClientRecord &record, uint32_t nowMs) {
  if (!record.used || record.lockDurationMs == 0) return 0;
  const uint32_t elapsed = nowMs - record.lastFailureMs;
  return elapsed >= record.lockDurationMs ? 0 : record.lockDurationMs - elapsed;
}

WebAuth::LoginResult WebAuth::login(Role role, const char *password, uint32_t clientIp,
                                    uint32_t nowMs, char *sessionIdOut, uint32_t &retryAfterSecOut) {
  const LoginResult result = checkPassword(role, password, clientIp, nowMs, retryAfterSecOut);
  if (result != LoginResult::Ok) return result;

  // Una sesión por usuario: un login nuevo invalida la anterior de ESE usuario.
  // Tokens nuevos en cada login (evita "session fixation").
  Session &session = sessions_[index(role)];
  session.active = true;
  randomToken(session.id);
  randomToken(session.csrf);
  session.clientIp = clientIp;
  session.createdMs = nowMs;
  session.lastSeenMs = nowMs;
  memcpy(sessionIdOut, session.id, kTokenHexLen + 1);
  LOGI("auth", "Sesion de %s iniciada desde %s", access_rules::roleLabel(role),
       IPAddress(clientIp).toString().c_str());
  return LoginResult::Ok;
}

WebAuth::LoginResult WebAuth::reauthenticate(const char *password, uint32_t clientIp,
                                             uint32_t nowMs, uint32_t &retryAfterSecOut) {
  return checkPassword(Role::Admin, password, clientIp, nowMs, retryAfterSecOut);
}

WebAuth::LoginResult WebAuth::checkPassword(Role role, const char *password, uint32_t clientIp,
                                            uint32_t nowMs, uint32_t &retryAfterSecOut) {
  ClientRecord *found = recordFor(clientIp, nowMs);
  if (found == nullptr) {
    retryAfterSecOut = (shortestLockMs(nowMs) + 999) / 1000;
    return LoginResult::LockedOut;
  }
  ClientRecord &record = *found;
  if (record.failures > 0 && remainingLockMs(record, nowMs) == 0 &&
      nowMs - record.lastFailureMs > kForgetFailuresAfterMs) {
    record = ClientRecord{};
    record.used = true;
    record.ip = clientIp;
  }

  // 1) ¿Esta IP está bloqueada? 2) ¿Hubo un fallo (de cualquiera) hace < 1 s?
  uint32_t waitMs = remainingLockMs(record, nowMs);
  if (waitMs == 0 && hasGlobalFailure_ && nowMs - lastGlobalFailureMs_ < kGlobalFailureGapMs) {
    waitMs = kGlobalFailureGapMs - (nowMs - lastGlobalFailureMs_);
  }
  if (waitMs > 0) {
    retryAfterSecOut = (waitMs + 999) / 1000;
    return LoginResult::LockedOut;
  }

  if (!verifyPassword(role, password)) {
    record.failures = record.failures < 255 ? record.failures + 1 : 255;
    record.lastFailureMs = nowMs;
    hasGlobalFailure_ = true;
    lastGlobalFailureMs_ = nowMs;
    if (record.failures >= kFailuresBeforeLock) {
      // 5 fallos -> 1 min, 6 -> 2 min, 7 -> 4 min ... hasta 1 h.
      const uint8_t doublings = min<uint8_t>(record.failures - kFailuresBeforeLock, 6);
      record.lockDurationMs = min(kBaseLockMs << doublings, kMaxLockMs);
    }
    LOGW("auth", "Contrasena de %s incorrecta desde %s (fallo %u)", access_rules::roleLabel(role),
         IPAddress(clientIp).toString().c_str(), record.failures);
    return LoginResult::WrongPassword;
  }

  record = ClientRecord{};  // éxito: borra el historial de fallos de esa IP
  return LoginResult::Ok;
}

bool WebAuth::validateSession(const char *sessionId, uint32_t clientIp, uint32_t nowMs, bool touch,
                              Role &roleOut) {
  if (strlen(sessionId) != kTokenHexLen) return false;
  for (size_t i = 0; i < access_rules::kRoleCount; ++i) {
    Session &session = sessions_[i];
    if (!session.active || !constantTimeEquals(sessionId, session.id, kTokenHexLen)) continue;

    const Role role = static_cast<Role>(i);
    if (session.clientIp != clientIp || nowMs - session.lastSeenMs > kSessionIdleTimeoutMs ||
        nowMs - session.createdMs > kSessionMaxLifetimeMs) {
      logout(role);  // cookie válida pero desde otra IP o caducada: se invalida
      return false;
    }
    if (touch) session.lastSeenMs = nowMs;
    roleOut = role;
    return true;
  }
  return false;
}

bool WebAuth::validateCsrf(Role role, const char *token) const {
  const Session &session = sessions_[index(role)];
  return session.active && strlen(token) == kTokenHexLen &&
         constantTimeEquals(token, session.csrf, kTokenHexLen);
}

void WebAuth::logout(Role role) {
  Session &session = sessions_[index(role)];
  mbedtls_platform_zeroize(&session, sizeof(session));
  session.active = false;
}
