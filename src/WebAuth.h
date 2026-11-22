#pragma once

#include <Arduino.h>

// Autenticación de un único administrador.
//
// Conceptos de seguridad que aplica:
//  - La contraseña NO está en el firmware: solo su hash PBKDF2-HMAC-SHA256 con
//    sal aleatoria. Aunque alguien lea la flash, no obtiene la contraseña.
//  - Comparaciones en tiempo constante: no se filtra información por cuánto
//    tarda en fallar la comparación (ataque de temporización).
//  - Tokens de sesión y CSRF de 256 bits del generador aleatorio por hardware.
//  - Sesión única, ligada a la IP del cliente, con caducidad por inactividad y
//    caducidad absoluta.
//  - Bloqueo progresivo por IP tras varios intentos fallidos + freno global.
//
// No es thread-safe: todas las llamadas deben venir de la tarea del servidor
// HTTPS (esp_http_server atiende las peticiones de una en una en una sola tarea).
class WebAuth {
 public:
  static constexpr size_t kTokenHexLen = 64;  // 32 bytes en hexadecimal
  static constexpr uint32_t kSessionIdleTimeoutMs = 15UL * 60UL * 1000UL;
  static constexpr uint32_t kSessionMaxLifetimeMs = 12UL * 60UL * 60UL * 1000UL;

  enum class LoginResult : uint8_t { Ok, WrongPassword, LockedOut };

  struct Credentials {
    const uint8_t *salt;
    size_t saltLen;
    const uint8_t *hash;  // 32 bytes
    uint32_t iterations;
  };

  explicit WebAuth(const Credentials &credentials);

  // Si devuelve Ok, `sessionIdOut` (kTokenHexLen + 1) recibe el id para la cookie.
  // Si devuelve LockedOut, `retryAfterSecOut` indica cuánto esperar.
  LoginResult login(const char *password, uint32_t clientIp, uint32_t nowMs,
                    char *sessionIdOut, uint32_t &retryAfterSecOut);

  // Vuelve a pedir la contraseña para una acción peligrosa (p. ej. restablecer
  // valores de fábrica). Aplica el mismo bloqueo por intentos fallidos que el login.
  LoginResult reauthenticate(const char *password, uint32_t clientIp, uint32_t nowMs,
                             uint32_t &retryAfterSecOut);

  // Comprueba cookie + IP + caducidades. Con `touch` = true (acción del
  // usuario) renueva el plazo de inactividad; las consultas automáticas de la
  // web (sondeo del estado, hora) pasan false para que la sesión pueda caducar.
  bool validateSession(const char *sessionId, uint32_t clientIp, uint32_t nowMs, bool touch);
  bool validateCsrf(const char *token) const;
  const char *csrfToken() const { return session_.csrf; }
  void logout();

 private:
  static constexpr uint8_t kFailuresBeforeLock = 5;
  static constexpr uint32_t kBaseLockMs = 60UL * 1000UL;        // 1 min, se duplica
  static constexpr uint32_t kMaxLockMs = 60UL * 60UL * 1000UL;  // tope 1 h
  static constexpr uint32_t kForgetFailuresAfterMs = 60UL * 60UL * 1000UL;
  static constexpr uint32_t kGlobalFailureGapMs = 1000;  // máx. 1 fallo/s en total
  static constexpr size_t kTrackedClients = 8;

  struct Session {
    bool active = false;
    char id[kTokenHexLen + 1] = {};
    char csrf[kTokenHexLen + 1] = {};
    uint32_t clientIp = 0;
    uint32_t createdMs = 0;
    uint32_t lastSeenMs = 0;
  };

  struct ClientRecord {
    bool used = false;
    uint32_t ip = 0;
    uint8_t failures = 0;
    uint32_t lastFailureMs = 0;
    uint32_t lockDurationMs = 0;  // 0 = sin bloqueo
  };

  // Bloqueos + PBKDF2 + registro de fallos; no crea sesión.
  LoginResult checkPassword(const char *password, uint32_t clientIp, uint32_t nowMs,
                            uint32_t &retryAfterSecOut);
  bool verifyPassword(const char *password) const;
  ClientRecord *recordFor(uint32_t ip, uint32_t nowMs);
  uint32_t shortestLockMs(uint32_t nowMs) const;
  static uint32_t remainingLockMs(const ClientRecord &record, uint32_t nowMs);
  static void randomToken(char *out);

  const Credentials credentials_;
  Session session_;
  ClientRecord clients_[kTrackedClients];
  bool hasGlobalFailure_ = false;
  uint32_t lastGlobalFailureMs_ = 0;
};
