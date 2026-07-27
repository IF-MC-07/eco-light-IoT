# 🌱 Eco-Light & Space Optimizer

> AI-powered Smart Classroom Energy Management System using **ESP32**, **YOLOv8**, **MQTT**, and **PZEM-004T** for real-time lighting automation and energy monitoring.

![ESP32](https://img.shields.io/badge/ESP32-Embedded-blue)
![PlatformIO](https://img.shields.io/badge/PlatformIO-IoT-orange)
![MQTT](https://img.shields.io/badge/MQTT-Protocol-green)
![YOLOv8](https://img.shields.io/badge/YOLOv8-Computer%20Vision-red)
![License](https://img.shields.io/badge/License-MIT-success)

---

## 📖 Overview

Eco-Light & Space Optimizer is an AIoT-based smart classroom solution designed to reduce unnecessary electricity consumption by automatically controlling lighting and air conditioning according to real-time room occupancy.

The system combines Computer Vision, IoT devices, energy monitoring, and a web dashboard into one integrated platform.

### Main Technologies

- ESP32 DevKit V1
- YOLOv8
- MQTT (Mosquitto)
- PZEM-004T v3
- Node.js
- Python
- PostgreSQL / Supabase
- PlatformIO
- REST API

---

# 🖥 Dashboard

![Dashboard](docs/images/dashboard.png)

The dashboard provides:

- Real-time room occupancy
- Lighting status
- Energy consumption
- Energy-saving statistics
- Device monitoring
- Automation scheduling
- System health monitoring

---

# 🏗 System Architecture

![Architecture](docs/images/arsitektur-sistem.jpeg)

The system consists of three layers:

### Layer 1 — AI Perception

- Webcam
- YOLOv8 Detection
- Occupancy Counting

### Layer 2 — IoT Communication

- MQTT Broker
- ESP32
- Relay Controller
- PZEM Energy Meter

### Layer 3 — Monitoring

- Dashboard
- Database
- Analytics
- Automation

---

# ⚡ Hardware Wiring

![Hardware](docs/images/wiring-diagram.jpeg)

Main hardware:

| Device | Function |
|---------|----------|
| ESP32 DevKit | Main Controller |
| Relay 4 Channel | Lighting Control |
| PZEM-004T | Energy Monitoring |
| OpenCT | Current Measurement |
| LDR Sensor | Ambient Light Detection |
| Webcam | Occupancy Detection |

---

# ⚙ Features

✅ Automatic Lighting Control

✅ AI Occupancy Detection

✅ AC Automation

✅ MQTT Communication

✅ Real-time Energy Monitoring

✅ Zone-based Lighting

✅ Energy Saving Analytics

✅ Dashboard Monitoring

✅ Auto WiFi Reconnect

✅ Auto MQTT Reconnect

---

# 📡 MQTT Topics

| Topic | Direction | Description |
|---------|-----------|-------------|
| ecolight/zone/control | Server → ESP32 | Control relay |
| ecolight/energy/data | ESP32 → Server | Energy monitoring |
| ecolight/device/status | ESP32 → Dashboard | Device status |

### Example Payload

```json
{
  "zone":1,
  "state":true
}
```

---

# 📂 Project Structure

```
eco-light-IoT

include/
    config.h
    relay_control.h
    pzem_monitor.h

src/
    main.cpp

docs/
    images/
        dashboard.png
        arsitektur-sistem.jpeg
        wiring-diagram.jpeg

README.md
platformio.ini
LICENSE
```

---

# 🚀 Getting Started

## Requirements

- VSCode
- PlatformIO
- ESP32 DevKit
- Mosquitto MQTT
- PZEM-004T

## Installation

Clone repository

```bash
git clone https://github.com/IF-MC-07/eco-light-IoT.git
```

Open with PlatformIO

Edit

```
config.h
```

Configure

```
WIFI_SSID

WIFI_PASSWORD

MQTT_BROKER
```

Upload firmware

Open Serial Monitor

---

# 📊 System Workflow

```text
Camera
    │
YOLOv8 Detection
    │
Occupancy Data
    │
MQTT Broker
    │
ESP32
    │
Relay
    │
Lighting
```

Meanwhile,

```
ESP32

↓

PZEM

↓

MQTT

↓

Dashboard

↓

Database
```

---

# 📈 Results

Current implementation supports

- Multi-zone lighting control

- Real-time power monitoring

- Automatic occupancy-based control

- MQTT communication

- Energy consumption logging

- Web dashboard visualization

---

# 👩‍💻 My Contributions

![### Ruth Yohana Manurung](docs/images/fotodiri.png)

- ESP32 Firmware Development

- Relay Control Logic

- PZEM Integration

- MQTT Communication

- Hardware Integration

- Wiring Design

- Testing & Debugging

---

# 📚 Future Improvements

- OTA Firmware Update

- Secure MQTT (TLS)

- AI Energy Prediction

- Mobile Application

- Multi-building Support

- Cloud Deployment

---

# 📜 License

MIT License

---

# 👥 Team

**IoT & Hardware, Backend**

Ruth Yohana Manurung

**AI, Backend & Dashboard**

Ridho Putrawan