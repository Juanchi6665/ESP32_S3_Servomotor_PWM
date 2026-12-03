#pragma once

#include <Arduino.h>

#include "WebAuth.h"

// Contraseña del usuario "Usuario" (solo pantalla Control). La pone Admin desde
// la web; se guarda en NVS solo como hash PBKDF2-HMAC-SHA256 con sal aleatoria
// (nunca la contraseña). Sin contraseña guardada, Usuario está DESACTIVADO.
// "Valores de fábrica: todo" borra su espacio de NVS (vuelve a desactivado).
//
// Hilos: begin() en la tarea de loop() ANTES de que arranque el servidor web;
// después solo la usa la tarea HTTPS (login y /api/user), como WebAuth.
class UserAccount {
 public:
  static constexpr char kNvsNamespace[] = "users";
  static constexpr size_t kSaltLen = 16;
  static constexpr uint32_t kPbkdf2Iterations = 20000;  // como Admin (generate_secrets.py)

  void begin();  // lee NVS
  bool enabled() const { return enabled_; }
  // Rellena `out` con el hash guardado (punteros a esta clase). false = desactivado.
  bool credentials(WebAuth::Credentials &out) const;

  // `password` ya validada (access_rules::validUserPassword). false si falla NVS o
  // PBKDF2 (entonces no cambia nada).
  bool setPassword(const char *password);
  bool disable();

 private:
  bool enabled_ = false;
  uint8_t salt_[kSaltLen] = {};
  uint8_t hash_[WebAuth::kHashLen] = {};
  uint32_t iterations_ = 0;
};
