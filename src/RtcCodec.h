#pragma once

#include <cstddef>
#include <cstdint>

// Conversión entre un instante UTC (segundos desde 1970) y los 7 registros de
// hora del reloj DS3231 (código puro, probado en el PC).
//
// Registros 0x00-0x06, todos en BCD (cada cifra decimal en 4 bits: 59 = 0x59):
//   0 segundos   1 minutos   2 horas (bit 6 = modo 12 h; ahí bit 5 = PM)
//   3 día de la semana (1-7, lo elige quien escribe: aquí 1 = domingo)
//   4 día del mes   5 mes (bit 7 = siglo)   6 año (00-99)
// El DS3231 guarda la hora en UTC (así no le afectan la zona horaria ni el
// horario de verano). Solo 2000-2099: el bit de siglo a 1 se rechaza.
namespace rtc_codec {

constexpr size_t kRegisterCount = 7;
using Registers = uint8_t[kRegisterCount];

// false si el instante está fuera de 2000-01-01 .. 2099-12-31.
bool encode(int64_t utcEpoch, Registers &out);

// false si algún registro es imposible (BCD no válido, mes 13, 31 de abril,
// 25 h, siglo siguiente...): la hora del módulo no es de fiar.
bool decode(const Registers &regs, int64_t &utcEpoch);

}  // namespace rtc_codec
