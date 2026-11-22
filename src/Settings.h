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
// Cambiar Settings exige subirla (ver SettingsMigration.h; un static_assert lo vigila).
constexpr uint16_t kSettingsFormatVersion = 5;

constexpr size_t kActuatorCount = 3;     // salidas con nombre: servo, relé 1, relé 2
constexpr size_t kCommandableCount = 2;  // reciben órdenes: servo y el par de relés
constexpr size_t kInputCount = 3;        // entradas digitales configurables
constexpr size_t kIoNameSize = 25;       // nombre de hasta 24 bytes + '\0'

// Actuadores (salidas). El valor es el índice en Settings::actuators.
// Servo y Relay1 reciben órdenes (índice < kCommandableCount). Relay1 representa
// el PAR de relés: el relé 2 hace siempre lo contrario del 1 y no tiene órdenes,
// horario ni "habilitado" propios (solo nombre y nivel activo).
enum class ActuatorId : uint8_t { Servo = 0, Relay1 = 1, Relay2 = 2 };

// Orden para un actuador. Servo: ángulo de abierto/cerrado. Par de relés:
// abrir = relé 1 activado + relé 2 suelto; cerrar = relé 1 suelto + relé 2 activado.
enum class ActuatorCommand : uint8_t { None = 0, Open = 1, Close = 2 };

// Qué hace una entrada al volver a BAJO.
enum class InputMode : uint8_t {
  WithReturn = 0,  // ALTO hace la acción; BAJO, la contraria
  HighOnly = 1,    // solo actúa al pasar a ALTO
};

struct ActuatorSettings {
  char name[kIoNameSize];
  bool enabled;    // deshabilitado: ignora todas las órdenes (relés: los dos sueltos)
  bool scheduled;  // lo controla el horario automático
  bool activeLow;  // solo relés: el módulo se activa con nivel BAJO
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

  // Entradas digitales. Por defecto la 1 es la antigua "alarma": ALTO cierra
  // el servo, BAJO lo abre, solo en fechas anuladas.
  InputSettings inputs[kInputCount] = {
      {"Entrada 1", true, {{ActuatorCommand::Close, InputMode::WithReturn}, {}}},
      {"Entrada 2", true, {}},
      {"Entrada 3", true, {}},
  };

  // Sensor de cierre (GPIO5, activado = BAJO). Habilitado: el servo y el par de
  // relés solo cierran con el sensor activado; si no, el cierre queda pendiente.
  // Deshabilitado por defecto: sin el sensor cableado, nada se bloquea.
  bool closeSensorEnabled = false;

  bool isHoliday(uint32_t yyyymmdd) const;
  const ActuatorSettings &actuator(ActuatorId id) const { return actuators[static_cast<size_t>(id)]; }
};

bool isSupportedServoRange(uint16_t range);  // 45, 90, 180 o 360
bool isValidDate(uint32_t yyyymmdd);         // AAAAMMDD que existe (2024-2099)
// Nombre de un actuador o entrada: 1-24 bytes (UTF-8), sin caracteres de control,
// terminado en '\0' dentro de `size`.
bool isValidIoName(const char *name, size_t size);

// Valida y normaliza (ordena y quita duplicados de las fechas). Si `todayYmd`
// no es 0, descarta las fechas ya pasadas. Devuelve nullptr o un mensaje de error.
const char *normalizeSettings(Settings &settings, uint32_t todayYmd);
