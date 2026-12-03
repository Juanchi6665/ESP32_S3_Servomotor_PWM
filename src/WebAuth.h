#pragma once

#include <Arduino.h>

#include "AccessRules.h"

class UserAccount;

// Autenticación de los dos usuarios de la web: Admin (todo) y Usuario (solo Control).
//
// Conceptos de seguridad que aplica:
//  - Las contraseñas NO están en el firmware: solo su hash PBKDF2-HMAC-SHA256
//    con sal aleatoria (Admin en secrets.h; Usuario en NVS, ver UserAccount).
//    Aunque alguien lea la flash, no obtiene las contraseñas.
//  - Comparaciones en tiempo constante: no se filtra información por cuánto
//    tarda en fallar la comparación (ataque de temporización).
//  - Tokens de sesión y CSRF de 256 bits del generador aleatorio por hardware.
//  - Una sesión por usuario (Admin y Usuario pueden estar a la vez; un login
//    nuevo del mismo usuario cierra su sesión anterior), ligada a la IP del
//    cliente, con caducidad por inactividad y caducidad absoluta.
//  - Bloqueo progresivo por IP tras varios intentos fallidos + freno global
//    (común a los dos usuarios: cambiar de usuario no da más intentos).
//
// No es thread-safe: todas las llamadas deben venir de la tarea del servidor
// HTTPS (esp_http_server atiende las peticiones de una en una en una sola tarea).
class WebAuth {
 public:
  static constexpr size_t kTokenHexLen = 64;  // 32 bytes en hexadecimal
  static constexpr size_t kHashLen = 32;      // PBKDF2-HMAC-SHA256
  static constexpr uint32_t kSessionIdleTimeoutMs = 15UL * 60UL * 1000UL;
  static constexpr uint32_t kSessionMaxLifetimeMs = 12UL * 60UL * 60UL * 1000UL;

  enum class LoginResult : uint8_t { Ok, WrongPassword, LockedOut };

  struct Credentials {
    const uint8_t *salt;
    size_t saltLen;
    const uint8_t *hash;  // kHashLen bytes
    uint32_t iterations;
  };

  // `admin`: hash de secrets.h. `users`: contraseña de Usuario (puede estar desactivado).
  WebAuth(const Credentials &admin, const UserAccount &users);

  // Si devuelve Ok, `sessionIdOut` (kTokenHexLen + 1) recibe el id para la cookie.
  // Si devuelve LockedOut, `retryAfterSecOut` indica cuánto esperar.
  // Usuario desactivado = contraseña incorrecta (cuenta como fallo).
  LoginResult login(Role role, const char *password, uint32_t clientIp, uint32_t nowMs,
                    char *sessionIdOut, uint32_t &retryAfterSecOut);

  // Vuelve a pedir la contraseña de ADMIN para una acción peligrosa (p. ej.
  // restablecer valores de fábrica). Aplica el mismo bloqueo por intentos que el login.
  LoginResult reauthenticate(const char *password, uint32_t clientIp, uint32_t nowMs,
                             uint32_t &retryAfterSecOut);

  // Comprueba cookie + IP + caducidades y dice de quién es la sesión. Con
  // `touch` = true (acción del usuario) renueva el plazo de inactividad; las
  // consultas automáticas de la web (sondeo del estado, hora) pasan false para
  // que la sesión pueda caducar.
  bool validateSession(const char *sessionId, uint32_t clientIp, uint32_t nowMs, bool touch,
                       Role &roleOut);
  // El token CSRF es el de la sesión de ese usuario.
  bool validateCsrf(Role role, const char *token) const;
  const char *csrfToken(Role role) const { return sessions_[index(role)].csrf; }
  void logout(Role role);

  // PBKDF2-HMAC-SHA256 de `password` (kHashLen bytes en `out`). Lo usa también
  // UserAccount para guardar la contraseña de Usuario.
  static bool derive(const char *password, const uint8_t *salt, size_t saltLen, uint32_t iterations,
                     uint8_t *out);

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

  static size_t index(Role role) { return static_cast<size_t>(role); }

  // Bloqueos + PBKDF2 + registro de fallos; no crea sesión.
  LoginResult checkPassword(Role role, const char *password, uint32_t clientIp, uint32_t nowMs,
                            uint32_t &retryAfterSecOut);
  bool verifyPassword(Role role, const char *password) const;
  ClientRecord *recordFor(uint32_t ip, uint32_t nowMs);
  uint32_t shortestLockMs(uint32_t nowMs) const;
  static uint32_t remainingLockMs(const ClientRecord &record, uint32_t nowMs);
  static void randomToken(char *out);

  const Credentials admin_;
  const UserAccount &users_;
  Session sessions_[access_rules::kRoleCount];  // índice = Role
  ClientRecord clients_[kTrackedClients];
  bool hasGlobalFailure_ = false;
  uint32_t lastGlobalFailureMs_ = 0;
};
