#pragma once

#include <cstdint>

// Estado de la puerta. Se guarda en NVS como número: no cambiar los valores.
enum class DoorState : uint8_t { Closed = 0, Open = 1, Manual = 2 };
