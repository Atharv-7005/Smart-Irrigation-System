# 🌱 Smart Agriculture and Automated Irrigation System

An ESP32-based Smart Agriculture and Automated Irrigation & Fertigation System designed to improve water management, monitor soil and environmental conditions, and support intelligent crop nutrient management through IoT.

<p align="center">
  <strong>IoT | Embedded Systems | ESP32 | Automation | Smart Farming</strong>
</p>

---

## 📌 1. Project Overview

The Smart Agriculture System aims to develop an automated solution for agricultural irrigation and nutrient management using embedded systems and IoT technologies.

The system uses an ESP32 microcontroller to collect real-time data from agricultural sensors, monitor soil and environmental conditions, and control irrigation operations automatically.

The proposed system also incorporates an RS485 Modbus-based NPK sensor for monitoring soil nutrient levels and a fertigation architecture for controlled fertilizer application.

The long-term objective is to reduce unnecessary water consumption, minimize manual intervention, and support data-driven agricultural practices.

## 🎯 2. Problem Statement

Traditional irrigation practices often depend on manual observation and fixed watering schedules. These methods can result in:

- Excessive or insufficient water usage.
- Lack of continuous soil moisture monitoring.
- Limited awareness of environmental conditions.
- Manual fertilizer application and nutrient management.
- Inefficient use of agricultural resources.

This project aims to address these challenges through sensor-based monitoring, automated irrigation, and a planned IoT-enabled fertigation system.

## 🎯 3. Project Objectives

- Develop an ESP32-based agricultural monitoring system.
- Monitor soil moisture and environmental parameters.
- Automate irrigation based on soil moisture conditions.
- Detect rainfall and monitor water availability.
- Integrate soil NPK monitoring using RS485 Modbus RTU.
- Develop a crop-specific nutrient management approach.
- Implement remote monitoring through the Blynk IoT platform.
- Improve water and fertilizer utilization through automation.

## ⚙️ 4. Key Features

### Implemented in the current firmware

- Soil moisture monitoring using an analog sensor.
- Temperature and humidity monitoring using DHT22.
- Rain detection.
- Water tank and mixing tank level inputs.
- Flow-rate and cumulative water-volume measurement.
- Automatic irrigation with configurable moisture thresholds.
- Hysteresis-based irrigation control.
- Maximum irrigation runtime and cooldown protection.
- Optional Blynk monitoring and control integration.

### Planned features

- NPK sensor integration through RS485 Modbus RTU.
- Crop and growth-stage-based nutrient management.
- Automated NPK and micronutrient dosing.
- Fertilizer mixing and verification.
- Advanced fertigation automation.

## 🔩 5. Hardware Components

| Component | Purpose |
|---|---|
| ESP32 DevKit V1 | Main controller |
| Soil Moisture Sensor | Soil moisture monitoring |
| DHT22 | Temperature and humidity |
| Rain Sensor | Rain detection |
| FST100-2006E NPK Sensor | Soil nutrient monitoring |
| RS485-to-UART Interface | Modbus communication |
| Water Flow Sensor | Water flow measurement |
| Water Level Sensors | Tank level monitoring |
| DC Water Pump | Irrigation |
| Fertilizer Dosing Pumps | Nutrient application |
| Solenoid Valve | Irrigation flow control |
| Power Supply and Driver Circuits | Actuator power and control |

*The complete hardware integration and electrical validation are pending.*

## 💻 6. Software and Technologies

- **Programming:** Arduino C++
- **IDE:** Arduino IDE 2.x
- **Microcontroller:** ESP32
- **Communication:** UART, RS485, Modbus RTU
- **IoT Platform:** Blynk
- **Development:** Embedded C/C++ concepts and sensor interfacing
- **Version Control:** Git and GitHub

## 🏗️ 7. System Architecture

The proposed system follows this general architecture:

```text
       AGRICULTURAL FIELD
               |
       +-------+--------+
       |                |
 Soil Moisture      Environmental
    Sensor             Sensors
       |                |
       +-------+--------+
               |
          ESP32 MCU
               |
       +-------+--------+
       |                |
  Irrigation        IoT Monitoring
   Control             Blynk
       |
  Water Pump &
 Solenoid Valve

       NPK SENSOR
            |
      RS485 Modbus
            |
          ESP32
            |
   Planned Nutrient
   Management System
            |
   Fertilizer Dosing
   and Mixing Control
```

## 🔄 8. Working Methodology

### A. Sensor Monitoring

The ESP32 collects data from soil moisture, temperature, humidity, rainfall, water-level, and flow sensors.

### B. Automatic Irrigation

The controller evaluates soil moisture against configurable thresholds.

- If soil moisture falls below the starting threshold, irrigation can begin when safety conditions are satisfied.
- If soil moisture reaches the stopping threshold, irrigation is stopped.
- Rain detection, low water level, runtime limits, and emergency conditions are considered in the irrigation safety logic.

### C. NPK Monitoring

The proposed NPK sensor communicates with the ESP32 through an RS485 interface using Modbus RTU.

The sensor will provide soil nitrogen, phosphorus, and potassium measurements for future nutrient-management functionality.

### D. Fertigation Management

The planned fertigation module will use soil nutrient information, crop requirements, fertilizer concentrations, and calibrated pump flow rates to determine controlled nutrient application.

This module is not yet implemented in the current firmware.

### E. IoT Monitoring

The Blynk integration is intended to provide remote monitoring and control of supported system parameters.

## 🛡️ 9. Safety and Reliability

The system design considers:

- Safe actuator initialization.
- Irrigation runtime limits.
- Moisture threshold hysteresis.
- Water availability checks.
- Rain-based irrigation restrictions.
- Emergency-stop handling.
- Fail-safe actuator shutdown on detected critical faults.

**Important:** A physical emergency-stop circuit must independently interrupt actuator power. Firmware-based protection alone is not sufficient.

## 📊 10. Current Development Status

| Module | Status |
|---|---|
| ESP32 firmware foundation | Implemented |
| Soil moisture monitoring | Implemented |
| DHT22 monitoring | Implemented |
| Rain detection | Implemented |
| Water-level inputs | Implemented |
| Flow measurement | Implemented |
| Automatic irrigation logic | Implemented |
| Blynk integration | Optional / Configuration pending |
| NPK Modbus communication | Pending |
| Crop-specific nutrient algorithm | Planned |
| Fertilizer dosing automation | Planned |
| Complete hardware validation | Pending |

The firmware has been compiled in Arduino IDE. Physical hardware integration and testing have not yet been completed.

## 🚀 11. Future Scope

- Complete sensor and actuator integration.
- Implement and validate NPK Modbus communication.
- Introduce crop-specific nutrient recommendations.
- Develop automated fertilizer dosing and mixing.
- Integrate pH and EC monitoring.
- Improve irrigation using weather and environmental data.
- Develop advanced IoT dashboards and historical data analysis.
- Perform field testing and system calibration.

## 📁 12. Repository Structure

```text
Smart-Irrigation-System/
│
├── README.md
├── .gitignore
│
├── Smart_Agriculture_EndToEnd.ino
│
├── documentation/
│   └── CONFIGURATION_CHECKLIST.txt
│
└── future_modules/
    ├── NPK_Modbus.md
    └── Fertigation_Algorithm.md
```

## 👨‍💻 13. Development

This project is currently under active development.

The repository contains the ESP32 firmware foundation and supporting project documentation. Hardware integration, sensor calibration, and advanced fertigation features are planned for subsequent development stages.

---

**Project:** Smart Agriculture and Automated Irrigation & Fertigation System  
**Controller:** ESP32 DevKit V1  
**Framework:** Arduino  
**IoT Platform:** Blynk  
**Development Status:** Prototype – Hardware Integration Pending
