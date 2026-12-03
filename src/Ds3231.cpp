#include "Ds3231.h"

#include <Wire.h>

#include "Log.h"
#include "RtcCodec.h"

namespace {
constexpr uint8_t kRegTime = 0x00;     // 0x00-0x06: segundos ... año
constexpr uint8_t kRegControl = 0x0E;  // bit 7 EOSC: 1 = oscilador parado con pila
constexpr uint8_t kRegStatus = 0x0F;   // bit 7 OSF: el oscilador se paró
constexpr uint8_t kEosc = 0x80;
constexpr uint8_t kOsf = 0x80;
}  // namespace

Ds3231::Ds3231(uint8_t sdaPin, uint8_t sclPin) : sda_(sdaPin), scl_(sclPin) {}

void Ds3231::begin() {
  busReady_ = Wire.begin(sda_, scl_, kBusHz);
  if (!busReady_) {
    LOGE("rtc", "no se pudo iniciar I2C en GPIO%u (SDA) / GPIO%u (SCL)", sda_, scl_);
    return;
  }
  Wire.setTimeOut(kTimeoutMs);
}

bool Ds3231::present() {
  if (!busReady_) return false;
  Wire.beginTransmission(kAddress);
  return Wire.endTransmission() == 0;  // 0 = el módulo respondió (ACK)
}

Ds3231::ReadResult Ds3231::read(int64_t &utcEpoch) {
  uint8_t status = 0;
  if (!readRegisters(kRegStatus, &status, 1)) return ReadResult::Absent;
  if (status & kOsf) return ReadResult::Stopped;
  rtc_codec::Registers regs;
  if (!readRegisters(kRegTime, regs, sizeof(regs))) return ReadResult::Absent;
  return rtc_codec::decode(regs, utcEpoch) ? ReadResult::Ok : ReadResult::Stopped;
}

bool Ds3231::write(int64_t utcEpoch) {
  rtc_codec::Registers regs;
  if (!rtc_codec::encode(utcEpoch, regs)) return false;
  // Los 7 registros en una sola transacción: el DS3231 reinicia su divisor al
  // escribir los segundos, así la hora queda coherente.
  if (!writeRegisters(kRegTime, regs, sizeof(regs))) return false;
  uint8_t control = 0;
  uint8_t status = 0;
  if (!readRegisters(kRegControl, &control, 1) || !readRegisters(kRegStatus, &status, 1)) return false;
  if (control & kEosc) {  // que siga contando con la pila
    control = static_cast<uint8_t>(control & ~kEosc);
    if (!writeRegisters(kRegControl, &control, 1)) return false;
  }
  if (status & kOsf) {  // hora nueva: ya es válida
    status = static_cast<uint8_t>(status & ~kOsf);
    if (!writeRegisters(kRegStatus, &status, 1)) return false;
  }
  return true;
}

bool Ds3231::readRegisters(uint8_t first, uint8_t *out, size_t count) {
  if (!busReady_) return false;
  Wire.beginTransmission(kAddress);
  Wire.write(first);
  if (Wire.endTransmission(false) != 0) return false;  // sin STOP: lectura a continuación
  if (Wire.requestFrom(kAddress, count) != count) return false;
  for (size_t i = 0; i < count; ++i) out[i] = static_cast<uint8_t>(Wire.read());
  return true;
}

bool Ds3231::writeRegisters(uint8_t first, const uint8_t *data, size_t count) {
  if (!busReady_) return false;
  Wire.beginTransmission(kAddress);
  Wire.write(first);
  Wire.write(data, count);
  return Wire.endTransmission() == 0;
}
