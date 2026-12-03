#include "AccessRules.h"

#include <cstring>

namespace access_rules {

bool allowed(Role minRole, Role role) {
  return static_cast<uint8_t>(role) >= static_cast<uint8_t>(minRole);
}

bool parseRole(const char *text, Role &out) {
  if (text == nullptr) return false;
  if (strcmp(text, "admin") == 0) {
    out = Role::Admin;
    return true;
  }
  if (strcmp(text, "user") == 0) {
    out = Role::User;
    return true;
  }
  return false;
}

const char *roleName(Role role) { return role == Role::Admin ? "admin" : "user"; }

const char *roleLabel(Role role) { return role == Role::Admin ? "Admin" : "Usuario"; }

bool validUserPassword(const char *password) {
  if (password == nullptr) return false;
  size_t chars = 0;
  const auto *p = reinterpret_cast<const unsigned char *>(password);
  while (*p != 0) {
    const unsigned char c = *p;
    size_t extra;
    if (c < 0x80) {
      if (c < 0x20 || c == 0x7F) return false;  // control (tabulador, salto de línea...)
      extra = 0;
    } else if (c >= 0xC2 && c <= 0xDF) {
      extra = 1;
    } else if (c >= 0xE0 && c <= 0xEF) {
      extra = 2;
    } else if (c >= 0xF0 && c <= 0xF4) {
      extra = 3;
    } else {
      return false;  // byte de continuación suelto o inicio no válido
    }
    ++p;
    for (size_t i = 0; i < extra; ++i, ++p) {
      if ((*p & 0xC0) != 0x80) return false;  // secuencia cortada (incluye el '\0')
    }
    if (++chars > kMaxUserPassword) return false;
  }
  return chars >= kMinUserPassword;
}

}  // namespace access_rules
