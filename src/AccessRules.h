#pragma once

#include <cstddef>
#include <cstdint>

// Usuarios de la web y sus permisos (código puro, sin Arduino: se prueba en el PC).
//   Admin    todo (contraseña en secrets.h)
//   Usuario  solo la pantalla Control (contraseña que pone Admin desde la web)
// El orden importa: un rol "mayor" puede todo lo de los menores.
enum class Role : uint8_t { User = 0, Admin = 1 };

namespace access_rules {

constexpr size_t kRoleCount = 2;
constexpr size_t kMinUserPassword = 8;    // caracteres
constexpr size_t kMaxUserPassword = 128;  // = maxlength de los formularios

// ¿Puede `role` usar algo que exige como mínimo `minRole`?
bool allowed(Role minRole, Role role);

// "admin" | "user" (valor del campo `user` del login). Otro texto -> false.
bool parseRole(const char *text, Role &out);
const char *roleName(Role role);   // "admin" | "user" (JSON)
const char *roleLabel(Role role);  // "Admin" | "Usuario" (monitor serie)

// Contraseña de Usuario: 8-128 caracteres (UTF-8 válido, cuenta caracteres, no
// bytes) y sin caracteres de control.
bool validUserPassword(const char *password);

}  // namespace access_rules
