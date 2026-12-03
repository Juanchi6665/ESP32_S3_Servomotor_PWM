#pragma once

#include <cstddef>
#include <cstdint>

// Configuración editable desde la web. Código puro (sin Arduino): la struct y
// su validación se prueban en el PC (test/). El guardado en NVS y el acceso
// entre tareas están en SettingsStore.h.
//
// OJO: se guarda en NVS como copia binaria. Para cambiarla sin perder la
// configuración del usuario, ver SettingsMigration.h.

// Versión del formato guardado. v2: tipo de servo. v3: relés y 4 entradas.
// v4: relés en par (el 2 sigue al 1), sensor de cierre en GPIO5 y 3 entradas.
// v5: días de apertura y días de cierre por separado.
// v6: el par de relés trabaja por pulsos (tiempos) y puede ser relé o PWM.
// v7: cada entrada se puede deshabilitar.
// v8: cada entrada elige su nivel activo (ALTO o BAJO).
// v9: brillo y modo noche del LED. v10: polaridad del sensor de cierre.
// v11: qué hace el par con una orden contraria durante un pulso.
// Cambiar Settings exige subirla (ver SettingsMigration.h; un static_assert lo vigila).
constexpr uint16_t kSettingsFormatVersion = 11;

constexpr size_t kActuatorCount = 3;     // salidas con nombre: servo, relé 1, relé 2
constexpr size_t kCommandableCount = 2;  // reciben órdenes: servo y el par de relés
constexpr size_t kInputCount = 3;        // entradas digitales configurables
constexpr size_t kIoNameSize = 25;       // nombre de hasta 24 bytes + '\0'

// Actuadores (salidas). El valor es el índice en Settings::actuators.
// Servo y Relay1 reciben órdenes (índice < kCommandableCount). Relay1 representa
// el PAR de salidas (relé 1 = abrir, relé 2 = cerrar): el relé 2 no tiene órdenes,
// horario ni "habilitado" propios (solo nombre y nivel activo).
enum class ActuatorId : uint8_t { Servo = 0, Relay1 = 1, Relay2 = 2 };

// Orden para un actuador. Servo: ángulo de abierto/cerrado. Par de salidas:
// abrir = pulso en la salida 1; cerrar = pulso en la salida 2 (ver PairOutputSettings).
enum class ActuatorCommand : uint8_t { None = 0, Open = 1, Close = 2 };

// Qué hace una entrada al dejar de estar activa. "Activa" = su nivel activo
// (ALTO por defecto; BAJO con InputSettings::activeLow).
enum class InputMode : uint8_t {
  WithReturn = 0,  // al activarse hace la acción; al desactivarse, la contraria
  HighOnly = 1,    // solo actúa al activarse (nombre histórico: "solo ALTO")
};

struct ActuatorSettings {
  char name[kIoNameSize];
  bool enabled;    // deshabilitado: ignora todas las órdenes (par: las dos salidas apagadas)
  bool scheduled;  // lo controla el horario automático
  bool activeLow;  // solo relés en modo Relé: el módulo se activa con nivel BAJO
  // (Relé 2: `enabled` y `scheduled` no se usan; manda el relé 1, que es el par.)
};

struct InputBinding {
  ActuatorCommand action = ActuatorCommand::None;  // None = no asociado
  InputMode mode = InputMode::WithReturn;
};

struct InputSettings {
  char name[kIoNameSize];
  bool holidaysOnly = true;  // solo actúa en fechas anuladas
  InputBinding bindings[kCommandableCount] = {};  // índice = ActuatorId (servo, par de relés)
  bool enabled = true;  // deshabilitada: ignora sus cambios y no se muestra en Control
  // Nivel activo: false = activa en ALTO (por defecto; con el pull-up, cable cortado =
  // activa); true = activa en BAJO (contacto a GND = activa; cable cortado = inactiva).
  bool activeLow = false;
};

// Tipo de las dos salidas del par (las dos iguales).
enum class OutputKind : uint8_t {
  Relay = 0,  // encendido/apagado (con "activo en BAJO" de cada relé)
  Pwm = 1,    // MOSFET: PWM con frecuencia, ciclo útil y rampa (activo = ALTO)
};

// Salidas del par por pulsos: abrir = salida 1 encendida durante `openTenths`;
// cerrar = salida 2 encendida durante el tiempo de cierre. En reposo, las dos apagadas.
struct PairOutputSettings {
  static constexpr uint16_t kMinTenths = 1;       // 0,1 s
  static constexpr uint16_t kMaxTenths = 6000;    // 600,0 s
  static constexpr uint32_t kMinPwmHz = 100;
  static constexpr uint32_t kMaxPwmHz = 40000;
  static constexpr uint16_t kMaxRampMs = 10000;

  uint32_t pwmFrequencyHz = 20000;  // 20 kHz: no se oye en el motor
  uint16_t openTenths = 50;         // tiempo de apertura en décimas de segundo
  uint16_t closeTenths = 50;        // tiempo de cierre (si no se usa el mismo)
  uint16_t pwmRampMs = 0;           // subida al empezar y bajada al terminar (dentro del pulso)
  OutputKind kind = OutputKind::Relay;
  bool sameTime = true;             // cerrar usa el tiempo de apertura
  uint8_t pwmDutyPercent = 100;     // 1-100 %

  uint16_t closePulseTenths() const { return sameTime ? openTenths : closeTenths; }
};

// Qué hace el par de salidas si llega la orden contraria mientras da un pulso (v11).
enum class ReverseMode : uint8_t {
  Wait = 0,    // la guarda y la hace al terminar el pulso en curso (de fábrica)
  Return = 1,  // corta y vuelve solo lo recorrido (el tiempo que llevaba moviéndose)
  Cut = 2,     // corta y da el pulso completo de la orden nueva (como hasta v10)
};
constexpr uint8_t kReverseModeCount = 3;

// LED RGB de estado (v9). Qué muestra: LedRules.h.
struct LedSettings {
  static constexpr uint8_t kMaxBrightness = 100;
  static constexpr uint16_t kMinutesPerDay = 24 * 60;
  uint16_t nightStartMin = 23 * 60;  // modo noche: desde (hora local, minuto del día)
  uint16_t nightEndMin = 7 * 60;     // hasta (sin incluir); puede cruzar la medianoche
  uint8_t brightnessPct = 5;         // 0 = apagado, 100 = máximo
  bool nightOff = false;             // apagar el LED en la franja de noche (necesita hora)
};

struct Settings {
  static constexpr size_t kMaxHolidays = 40;
  static constexpr uint16_t kMinPulseLimitUs = 500;   // límites seguros de la
  static constexpr uint16_t kMaxPulseLimitUs = 2500;  // calibración avanzada

  // Tipo de servo: recorrido en grados (45, 90, 180 o 360) y sus pulsos.
  uint16_t servoRange = 360;
  uint16_t minPulseUs = 500;
  uint16_t maxPulseUs = 2500;

  uint16_t openAngle = 90;   // ángulo de "abierto"
  uint16_t closedAngle = 0;  // ángulo de "cerrado"

  bool scheduleEnabled = false;
  uint16_t openMinute = 8 * 60;    // minutos desde medianoche (hora local)
  uint16_t closeMinute = 20 * 60;
  // Días de la semana en que se abre y en que se cierra, cada uno por su lado
  // (bit 0 = domingo ... bit 6 = sábado; por defecto L-V). Así se puede, p. ej.,
  // intentar cerrar todos los días y abrir solo algunos.
  uint8_t openDays = 0b0111110;
  uint8_t closeDays = 0b0111110;

  int16_t tzOffsetMin = -180;  // zona horaria (min respecto a UTC); la ajusta el navegador

  // Fechas anuladas (sin apertura automática), como AAAAMMDD, ordenadas.
  uint8_t holidayCount = 0;
  uint32_t holidays[kMaxHolidays] = {};

  // Actuadores: servo y 2 relés (índice = ActuatorId).
  ActuatorSettings actuators[kActuatorCount] = {
      {"Servo", true, true, false},
      {"Relé 1", false, false, false},
      {"Relé 2", false, false, false},
  };

  // Entradas digitales. Por defecto la 1 es la "alarma": al activarse cierra el
  // servo y el par de relés; al desactivarse los abre (con vuelta).
  InputSettings inputs[kInputCount] = {
      {"Entrada 1", true,
       {{ActuatorCommand::Close, InputMode::WithReturn}, {ActuatorCommand::Close, InputMode::WithReturn}}},
      {"Entrada 2", true, {}},
      {"Entrada 3", true, {}},
  };

  // Sensor de cierre (GPIO5, activado = BAJO). Habilitado: el servo y el par de
  // relés solo cierran con el sensor activado; si no, el cierre queda pendiente.
  // Deshabilitado por defecto: sin el sensor cableado, nada se bloquea.
  bool closeSensorEnabled = false;

  // Par de salidas por pulsos (relé o PWM): tiempos y parámetros del PWM.
  PairOutputSettings pairOutput;

  // LED RGB de estado (v9): brillo y modo noche.
  LedSettings led;

  // Polaridad del sensor de cierre (v10). false (por defecto) = puerta CERRADA con
  // el pin en BAJO (contacto a GND); true = puerta ABIERTA con el pin en BAJO.
  bool closeSensorOpenLow = false;

  // Orden contraria durante un pulso del par (v11): ver ReverseMode.
  ReverseMode pairReverse = ReverseMode::Wait;

  bool isHoliday(uint32_t yyyymmdd) const;
  const ActuatorSettings &actuator(ActuatorId id) const { return actuators[static_cast<size_t>(id)]; }
};

bool isSupportedServoRange(uint16_t range);  // 45, 90, 180 o 360
const char *validateLed(const LedSettings &led);  // nullptr o mensaje de error
bool isValidDate(uint32_t yyyymmdd);         // AAAAMMDD que existe (2024-2099)
// Nombre de un actuador o entrada: 1-24 bytes (UTF-8), sin caracteres de control,
// terminado en '\0' dentro de `size`.
bool isValidIoName(const char *name, size_t size);

// Valida y normaliza (ordena y quita duplicados de las fechas). Si `todayYmd`
// no es 0, descarta las fechas ya pasadas. Devuelve nullptr o un mensaje de error.
const char *normalizeSettings(Settings &settings, uint32_t todayYmd);
