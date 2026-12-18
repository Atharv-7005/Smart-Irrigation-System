/*
  SMART AGRICULTURE - ESP32 END-TO-END CONTROLLER SCAFFOLD
  Board: classic ESP32-WROOM-32 DevKit V1
  IDE: Arduino IDE 2.x
  Framework: Arduino-ESP32

  IMPORTANT:
  This is an integrated, safety-oriented controller foundation.
  It is NOT a validated fertigation recipe or hardware-ready product.
  NPK Modbus is deliberately disabled until the exact FST100-2006E
  communication/register map is confirmed. Nutrient dosing is locked
  out until fertilizer concentration, crop recipe, pump calibration,
  mixing and independent safety interlocks are supplied and tested.

  Never drive pumps/valves directly from ESP32 pins. Use rated drivers.
  Hardware E-stop must independently interrupt actuator power.
*/

#define ENABLE_BLYNK 0
#define ENABLE_NPK_MODBUS 0
#define ENABLE_NUTRIENT_DOSING 0

#define BLYNK_TEMPLATE_ID   "YOUR_TEMPLATE_ID"
#define BLYNK_TEMPLATE_NAME "Smart Agriculture"
#define BLYNK_AUTH_TOKEN    "YOUR_AUTH_TOKEN"

#include <Arduino.h>
#include <math.h>
#include <DHT.h>
#include <WiFi.h>
#if ENABLE_BLYNK
  #include <BlynkSimpleEsp32.h>
#endif

// ------------------- USER SETTINGS -------------------
const char WIFI_SSID[] = "YOUR_WIFI";
const char WIFI_PASSWORD[] = "YOUR_PASSWORD";

// Pin map is proposed for classic ESP32-WROOM-32 DevKit V1.
// Check the exact board and wiring before connecting actuators.
constexpr uint8_t PIN_SOIL       = 34; // ADC1 input
constexpr uint8_t PIN_DHT        = 4;
constexpr uint8_t PIN_RAIN       = 27;
constexpr uint8_t PIN_FLOW       = 18;
constexpr uint8_t PIN_WATER_LVL  = 32;
constexpr uint8_t PIN_MIX_LVL    = 33;
constexpr uint8_t PIN_ESTOP      = 13;
constexpr uint8_t PIN_MODE       = 14; // LOW=AUTO, HIGH=MANUAL

constexpr uint8_t PIN_WATER_PUMP = 19;
constexpr uint8_t PIN_PUMP_N     = 21;
constexpr uint8_t PIN_PUMP_P     = 22;
constexpr uint8_t PIN_PUMP_K     = 23;
constexpr uint8_t PIN_PUMP_MICRO = 25;
constexpr uint8_t PIN_VALVE      = 26;

// Adjust after checking the electrical module/switch datasheets.
constexpr uint8_t OUTPUT_ON = HIGH;
constexpr uint8_t OUTPUT_OFF = LOW;
constexpr uint8_t RAIN_ACTIVE = LOW;
constexpr uint8_t LEVEL_OK_ACTIVE = LOW;
constexpr uint8_t ESTOP_ACTIVE = LOW;

// Calibrate these values using the actual soil probe.
constexpr int SOIL_RAW_DRY = 3000;
constexpr int SOIL_RAW_WET = 1200;
constexpr float SOIL_START_PCT = 30.0f;
constexpr float SOIL_STOP_PCT  = 35.0f;

// These values MUST be calibrated for the installed flow sensor and crop.
constexpr float FLOW_PULSES_PER_LITRE = 450.0f;
constexpr float IRRIGATION_TARGET_LITRES = 0.0f; // 0 disables volume stop

constexpr uint32_t SENSOR_PERIOD_MS = 2000;
constexpr uint32_t TELEMETRY_PERIOD_MS = 5000;
constexpr uint32_t MAX_IRRIGATION_MS = 10UL * 60UL * 1000UL;
constexpr uint32_t TIMEOUT_LOCKOUT_MS = 30UL * 60UL * 1000UL;

// DHT22
DHT dht(PIN_DHT, DHT22);

// ------------------- DATA TYPES -------------------
enum Mode : uint8_t { AUTO_MODE, MANUAL_MODE };
enum Fault : uint8_t {
  NO_FAULT, ESTOP_FAULT, SOIL_FAULT, WATER_LOW_FAULT,
  DHT_FAULT, NPK_FAULT, MIX_TANK_LOW_FAULT, FLOW_FAULT
};

struct SensorData {
  float soilPct = NAN;
  float temperatureC = NAN;
  float humidityPct = NAN;
  float nitrogen = NAN;
  float phosphorus = NAN;
  float potassium = NAN;
  float flowLpm = 0.0f;
  float totalLitres = 0.0f;
  bool raining = false;
  bool waterLevelOK = false;
  bool mixLevelOK = false;
  bool npkValid = false;
};

SensorData s;
Mode modeNow = AUTO_MODE;
Fault faultNow = NO_FAULT;

volatile uint32_t flowPulseCount = 0;
portMUX_TYPE flowMux = portMUX_INITIALIZER_UNLOCKED;

bool irrigationOn = false;
bool timeoutLockout = false;
bool manualWaterPump = false;
bool manualValve = false;

// Blynk manual command states; nutrient commands remain disabled by compile flag.
bool manualN = false, manualP = false, manualK = false, manualMicro = false;

uint32_t irrigationStartMs = 0;
uint32_t lockoutUntilMs = 0;
uint32_t lastSensorMs = 0;
uint32_t lastTelemetryMs = 0;
uint32_t lastFlowCalcMs = 0;
uint32_t lastFlowPulses = 0;

// ------------------- FLOW ISR -------------------
void IRAM_ATTR flowISR() {
  portENTER_CRITICAL_ISR(&flowMux);
  ++flowPulseCount;
  portEXIT_CRITICAL_ISR(&flowMux);
}

uint32_t snapshotFlowPulses() {
  portENTER_CRITICAL(&flowMux);
  uint32_t n = flowPulseCount;
  portEXIT_CRITICAL(&flowMux);
  return n;
}

// ------------------- OUTPUT CONTROL -------------------
void setOut(uint8_t pin, bool on) {
  digitalWrite(pin, on ? OUTPUT_ON : OUTPUT_OFF);
}

void allOutputsOff() {
  setOut(PIN_WATER_PUMP, false);
  setOut(PIN_PUMP_N, false);
  setOut(PIN_PUMP_P, false);
  setOut(PIN_PUMP_K, false);
  setOut(PIN_PUMP_MICRO, false);
  setOut(PIN_VALVE, false);
  irrigationOn = false;
}

void stopWater() {
  setOut(PIN_WATER_PUMP, false);
  setOut(PIN_VALVE, false);
  irrigationOn = false;
  irrigationStartMs = 0;
}

bool estopPressed() {
  return digitalRead(PIN_ESTOP) == ESTOP_ACTIVE;
}

// ------------------- SENSOR ACQUISITION -------------------
bool readSoil(float &pct) {
  const int raw = analogRead(PIN_SOIL);
  if (raw < 20 || raw > 4075 || SOIL_RAW_DRY == SOIL_RAW_WET) return false;

  // Mapping assumes dry raw > wet raw; change if your probe behaves oppositely.
  float value = 100.0f * (float)(SOIL_RAW_DRY - raw) /
                (float)(SOIL_RAW_DRY - SOIL_RAW_WET);
  if (!isfinite(value)) return false;
  pct = constrain(value, 0.0f, 100.0f);
  return true;
}

void updateFlow() {
  const uint32_t now = millis();
  const uint32_t pulses = snapshotFlowPulses();
  const uint32_t delta = pulses - lastFlowPulses;
  const uint32_t dt = now - lastFlowCalcMs;

  if (dt > 0 && FLOW_PULSES_PER_LITRE > 0.0f) {
    const float litres = (float)delta / FLOW_PULSES_PER_LITRE;
    s.totalLitres += litres;
    s.flowLpm = litres * 60000.0f / (float)dt;
  }
  lastFlowPulses = pulses;
  lastFlowCalcMs = now;
}

void readSensors() {
  float soil;
  if (readSoil(soil)) s.soilPct = soil;
  else s.soilPct = NAN;

  s.temperatureC = dht.readTemperature();
  s.humidityPct = dht.readHumidity();

  s.raining = (digitalRead(PIN_RAIN) == RAIN_ACTIVE);
  s.waterLevelOK = (digitalRead(PIN_WATER_LVL) == LEVEL_OK_ACTIVE);
  s.mixLevelOK = (digitalRead(PIN_MIX_LVL) == LEVEL_OK_ACTIVE);

  updateFlow();

  // NPK values are only valid after implementing the verified sensor protocol.
  s.npkValid = readNPK(s.nitrogen, s.phosphorus, s.potassium);
}

// ------------------- NPK SENSOR -------------------
bool readNPK(float &n, float &p, float &k) {
#if ENABLE_NPK_MODBUS
  /*
    IMPLEMENT ONLY FROM THE FST100-2006E MANUFACTURER DOCUMENT:
      - UART baud rate
      - parity and stop bits
      - Modbus function code
      - N/P/K register addresses
      - register width, signedness, scaling and byte order
      - CRC and response timeout
    Do not guess these values. Use a tested Modbus RTU library or a
    verified implementation. Also verify RS485 transceiver logic levels.
  */
  (void)n; (void)p; (void)k;
  return false;
#else
  (void)n; (void)p; (void)k;
  return false;
#endif
}

// ------------------- FAULT MANAGEMENT -------------------
Fault evaluateFaults() {
  if (estopPressed()) return ESTOP_FAULT;
  if (!isfinite(s.soilPct)) return SOIL_FAULT;
  if (!s.waterLevelOK) return WATER_LOW_FAULT;
  // DHT is telemetry-only in this baseline; don't stop irrigation for DHT loss.
  // NPK is not required for water-only irrigation.
  return NO_FAULT;
}

bool basicWaterSafetyOK() {
  return !estopPressed() && isfinite(s.soilPct) && s.waterLevelOK && !s.raining;
}

// ------------------- IRRIGATION STATE MACHINE -------------------
void runAutoIrrigation() {
  if (!basicWaterSafetyOK() || faultNow != NO_FAULT) {
    stopWater();
    return;
  }

  const uint32_t now = millis();
  if (timeoutLockout && (int32_t)(now - lockoutUntilMs) < 0) {
    stopWater();
    return;
  }
  if (timeoutLockout) timeoutLockout = false;

  if (!irrigationOn && s.soilPct < SOIL_START_PCT) {
    irrigationOn = true;
    irrigationStartMs = now;
  }

  if (irrigationOn && s.soilPct >= SOIL_STOP_PCT) {
    stopWater();
    return;
  }

  if (irrigationOn && (now - irrigationStartMs >= MAX_IRRIGATION_MS)) {
    stopWater();
    timeoutLockout = true;
    lockoutUntilMs = now + TIMEOUT_LOCKOUT_MS;
    return;
  }

  if (irrigationOn && IRRIGATION_TARGET_LITRES > 0.0f &&
      s.totalLitres >= IRRIGATION_TARGET_LITRES) {
    stopWater();
    return;
  }

  setOut(PIN_WATER_PUMP, irrigationOn);
  setOut(PIN_VALVE, irrigationOn);
}

void runManualWater() {
  if (!basicWaterSafetyOK() || faultNow != NO_FAULT) {
    stopWater();
    return;
  }
  irrigationOn = manualWaterPump && manualValve;
  setOut(PIN_WATER_PUMP, irrigationOn);
  setOut(PIN_VALVE, irrigationOn);
}

// ------------------- FERTIGATION SEQUENCE -------------------
#if ENABLE_NUTRIENT_DOSING
/*
  DO NOT ENABLE until these are provided and verified:
  1. Crop, growth stage and approved nutrient recipe.
  2. Fertilizer product analysis and stock-solution concentration.
  3. Each pump's measured mL/min at operating head/voltage.
  4. Mixing tank working volume and level-switch behavior.
  5. Mixing duration and pH/EC acceptance limits.
  6. Independent low-level, dry-run and over-dose protection.

  The state machine below is intentionally not activated by default.
  Add a reviewed, calibrated dose sequence here. Never infer fertilizer
  quantity from soil NPK concentration alone.
*/
#endif

// ------------------- BLYNK -------------------
#if ENABLE_BLYNK
BLYNK_WRITE(V0) { // manual water pump request
  if (modeNow == MANUAL_MODE) manualWaterPump = param.asInt();
}
BLYNK_WRITE(V1) { // manual valve request
  if (modeNow == MANUAL_MODE) manualValve = param.asInt();
}
BLYNK_WRITE(V2) { // remote stop request; not a physical E-stop
  if (param.asInt()) {
    manualWaterPump = false;
    manualValve = false;
    manualN = manualP = manualK = manualMicro = false;
    allOutputsOff();
  }
}
BLYNK_WRITE(V3) { if (modeNow == MANUAL_MODE && ENABLE_NUTRIENT_DOSING) manualN = param.asInt(); }
BLYNK_WRITE(V4) { if (modeNow == MANUAL_MODE && ENABLE_NUTRIENT_DOSING) manualP = param.asInt(); }
BLYNK_WRITE(V5) { if (modeNow == MANUAL_MODE && ENABLE_NUTRIENT_DOSING) manualK = param.asInt(); }
BLYNK_WRITE(V6) { if (modeNow == MANUAL_MODE && ENABLE_NUTRIENT_DOSING) manualMicro = param.asInt(); }

void sendTelemetry() {
  if (!Blynk.connected()) return;
  if (isfinite(s.soilPct)) Blynk.virtualWrite(V10, s.soilPct);
  if (isfinite(s.temperatureC)) Blynk.virtualWrite(V11, s.temperatureC);
  if (isfinite(s.humidityPct)) Blynk.virtualWrite(V12, s.humidityPct);
  Blynk.virtualWrite(V13, s.raining);
  Blynk.virtualWrite(V14, s.waterLevelOK);
  Blynk.virtualWrite(V15, s.mixLevelOK);
  Blynk.virtualWrite(V16, s.flowLpm);
  Blynk.virtualWrite(V17, s.totalLitres);
  Blynk.virtualWrite(V18, (int)faultNow);
  Blynk.virtualWrite(V19, irrigationOn);
  Blynk.virtualWrite(V20, s.npkValid ? s.nitrogen : -1);
  Blynk.virtualWrite(V21, s.npkValid ? s.phosphorus : -1);
  Blynk.virtualWrite(V22, s.npkValid ? s.potassium : -1);
}
#endif

// ------------------- REPORTING -------------------
const char *faultText(Fault f) {
  switch (f) {
    case NO_FAULT: return "NONE";
    case ESTOP_FAULT: return "ESTOP";
    case SOIL_FAULT: return "SOIL_SENSOR";
    case WATER_LOW_FAULT: return "WATER_LOW";
    case DHT_FAULT: return "DHT";
    case NPK_FAULT: return "NPK";
    case MIX_TANK_LOW_FAULT: return "MIX_TANK_LOW";
    case FLOW_FAULT: return "FLOW";
    default: return "UNKNOWN";
  }
}

void printStatus() {
  Serial.printf(
    "MODE=%s SOIL=%.1f%% TEMP=%.1fC RH=%.1f%% RAIN=%d WATER_OK=%d MIX_OK=%d "
    "FLOW=%.3fL/min TOTAL=%.3fL NPK_VALID=%d N=%.1f P=%.1f K=%.1f "
    "IRRIGATION=%d FAULT=%s LOCKOUT=%d\n",
    modeNow == AUTO_MODE ? "AUTO" : "MANUAL",
    s.soilPct, s.temperatureC, s.humidityPct, s.raining,
    s.waterLevelOK, s.mixLevelOK, s.flowLpm, s.totalLitres,
    s.npkValid, s.nitrogen, s.phosphorus, s.potassium,
    irrigationOn, faultText(faultNow), timeoutLockout
  );
}

// ------------------- SETUP / LOOP -------------------
void setup() {
  Serial.begin(115200);
  delay(250);

  // Initialize outputs OFF immediately.
  const uint8_t outPins[] = {
    PIN_WATER_PUMP, PIN_PUMP_N, PIN_PUMP_P,
    PIN_PUMP_K, PIN_PUMP_MICRO, PIN_VALVE
  };
  for (uint8_t pin : outPins) {
    pinMode(pin, OUTPUT);
    digitalWrite(pin, OUTPUT_OFF);
  }

  pinMode(PIN_RAIN, INPUT_PULLUP);
  pinMode(PIN_WATER_LVL, INPUT_PULLUP);
  pinMode(PIN_MIX_LVL, INPUT_PULLUP);
  pinMode(PIN_ESTOP, INPUT_PULLUP);
  pinMode(PIN_MODE, INPUT_PULLUP);
  pinMode(PIN_FLOW, INPUT_PULLUP);

  analogReadResolution(12);
  analogSetPinAttenuation(PIN_SOIL, ADC_11db);
  attachInterrupt(digitalPinToInterrupt(PIN_FLOW), flowISR, RISING);
  dht.begin();

  lastFlowCalcMs = millis();
  Serial.println("\nSmart Agriculture controller booted. Outputs initialized OFF.");

#if ENABLE_BLYNK
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Blynk.config(BLYNK_AUTH_TOKEN);
#endif
}

void loop() {
#if ENABLE_BLYNK
  static uint32_t lastWiFiAttempt = 0;
  if (WiFi.status() != WL_CONNECTED && millis() - lastWiFiAttempt > 15000) {
    lastWiFiAttempt = millis();
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  }
  if (WiFi.status() == WL_CONNECTED) Blynk.run();
#endif

  const uint32_t now = millis();
  if (now - lastSensorMs >= SENSOR_PERIOD_MS) {
    lastSensorMs = now;
    readSensors();

    modeNow = (digitalRead(PIN_MODE) == LOW) ? AUTO_MODE : MANUAL_MODE;
    faultNow = evaluateFaults();

    if (faultNow != NO_FAULT) {
      allOutputsOff();
    } else if (modeNow == AUTO_MODE) {
      manualWaterPump = false;
      manualValve = false;
      runAutoIrrigation();
    } else {
      stopWater();
      runManualWater();
    }

    // Nutrient pumps remain OFF in this release.
    setOut(PIN_PUMP_N, false);
    setOut(PIN_PUMP_P, false);
    setOut(PIN_PUMP_K, false);
    setOut(PIN_PUMP_MICRO, false);

    printStatus();
  }

#if ENABLE_BLYNK
  if (now - lastTelemetryMs >= TELEMETRY_PERIOD_MS) {
    lastTelemetryMs = now;
    sendTelemetry();
  }
#endif
  delay(2);
}
