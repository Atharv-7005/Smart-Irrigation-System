SMART AGRICULTURE - ESP32 ARDUINO IDE PACKAGE

Files:
- Smart_Agriculture_EndToEnd.ino : integrated controller foundation
- CONFIGURATION_CHECKLIST.txt : values that must be verified before hardware use

Arduino IDE setup:
1. Install Espressif ESP32 board support.
2. Select "ESP32 Dev Module" for a classic ESP32-WROOM-32.
3. Install "DHT sensor library by Adafruit".
4. Install "Adafruit Unified Sensor".
5. Open the .ino file and click Verify.
6. Do not connect actuators or upload to a live system until the electrical design,
   pin polarity, sensor calibration and physical E-stop have been checked.

IMPLEMENTED IN THIS RELEASE:
- Soil moisture ADC conversion with configurable dry/wet calibration.
- DHT22 temperature and humidity acquisition.
- Digital rain and tank-level inputs.
- Flow pulse accumulation, L/min estimate and total litres.
- AUTO/MANUAL water irrigation.
- 30/35 percent hysteresis.
- Maximum irrigation run-time and cooldown lockout.
- Fail-safe actuator OFF behavior on detected critical faults.
- Optional Blynk telemetry and manual water requests, disabled by default.

NOT YET IMPLEMENTED / INTENTIONALLY LOCKED:
- Actual FST100-2006E Modbus register polling.
- Crop-specific nutrient target database and validated fertilizer recipes.
- Calculated N/P/K/micronutrient dosing.
- Calibrated nutrient pump timing/volume control.
- Mixing validation using pH/EC and tank process measurements.
- Production-ready cloud command authentication/permissions.

This is not a fully validated end-to-end fertigation product. NPK and dosing are
explicitly not active. Do not enable those features by changing macros until the
manufacturer protocol, dosing chemistry, pump calibration and safety validation
are complete.

SAFETY:
- Never connect pumps/valve directly to ESP32 GPIO.
- Use correctly rated drivers, fuses, flyback protection and power supplies.
- A physical E-stop must interrupt actuator power independently of firmware.
- All ESP32 input signals must be 3.3V safe.
- A 5V MAX485 receiver output must not be connected directly to ESP32 RX.
- Verify active levels for rain, tank switches, E-stop and output drivers.
- GPIO4 and GPIO5 have boot/strapping considerations.
- The proposed pin map is not hardware-verified.
