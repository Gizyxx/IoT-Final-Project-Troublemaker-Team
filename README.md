<div align="center">
  <img src="web-dashboard/logo.png" alt="Troublemaker Team 18 Emblem" width="115" />

  <h1>GARUDA Operation: IoT Rescue Bot — Troublemaker (Team 18)</h1>

  <p>
    <strong>Dual-Core FreeRTOS Rescue Robot, Low-Latency WebSocket Vision Node, and Real-Time MQTT Telemetry Dashboard</strong><br/>
    Final Project for <em>Internet of Things (EEL11139)</em> — Electrical Engineering, Universitas Maritim Raja Ali Haji (UMRAH)
  </p>

  <p>
    <img src="https://img.shields.io/badge/Course-EEL11139%20IoT-0ea5e9?style=for-the-badge" alt="Course EEL11139" />
    <img src="https://img.shields.io/badge/MCU-ESP32%20%2B%20ESP32--CAM-2563eb?style=for-the-badge&logo=espressif" alt="ESP32 + ESP32-CAM" />
    <img src="https://img.shields.io/badge/Protocol-MQTTS%20TLS%20%7C%20WS%20%7C%20HTTPS-10b981?style=for-the-badge" alt="Protocols" />
    <img src="https://img.shields.io/badge/Cloud-EMQX%20%2B%20Firebase%20RTDB-f59e0b?style=for-the-badge&logo=firebase" alt="Cloud Stack" />
    <img src="https://img.shields.io/badge/License-MIT-64748b?style=for-the-badge" alt="MIT License" />
  </p>

  <p>
    <a href="https://troublemaker-mqtt.vercel.app">Live Web Dashboard</a> •
    <a href="#system-architecture">Architecture</a> •
    <a href="#how-it-works">How It Works</a> •
    <a href="docs/WIRING_PINOUT.md">Wiring &amp; Pinout</a> •
    <a href="docs/ARCHITECTURE_AND_TESTING.md">Validation Guide</a>
  </p>
</div>

---

## Overview

**Troublemaker** is an end-to-end Internet of Things (IoT) Search-and-Rescue robot engineered for the **GARUDA Operation: IoT Rescue Bot Challenge**. Designed for remote navigation through disaster-simulation obstacles, the system integrates dual-core embedded control, non-contact thermal hotspot detection, local MicroSD telemetry logging, low-latency wireless vision, and real-time cloud mission reporting.

### Key Features

- **Deterministic Dual-Core Control (`troublemaker_2`):** Isolates network/TLS tasks on **Core 0** from `10 ms` real-time motor/servo control and `1000 ms` sensor/OLED/SD telemetry on **Core 1**.
- **Anti-Runaway Safety & Soft-Start:** `1800 ms` dead-man failsafe stop, `250 µs` H-bridge reversal dead-time, `35 PWM / 10 ms` motor soft-start, and `2° / 10 ms` servo ramping across isolated LEDC hardware timers.
- **Low-Latency ESP32-CAM Stream (`//revisi10`):** Unified Port 80 HTTP + binary WebSocket pipelined pull (`~24–28 FPS` at `QVGA 320×240` up to `30–35 m`), daylight-readable white UI, `90°` camera rotation, instant flip/mirror, Flash LED toggle, and `< 10 FPS` red latency alerts.
- **Resilient Timekeeping & Offline Logging:** Retains valid `DS3231` RTC timestamps across power cycles, auto-corrects drift > `10 s` via Wi-Fi NTP (`GMT+7`), creates incremental `/logN.csv` files on MicroSD, and auto-recovers detached SD/I²C modules every `5 s`.
- **Automated Firebase Hotspot Reporting:** Latches `2×` consecutive thermal readings `>= batasSuhuHotspot` (default `50.0°C`) and dispatches non-blocking `HTTPS PATCH {"hotspot":true}` to the GARUDA Mission Control Center with `5 s` retry and instant MQTT feedback to the dashboard.
- **Zero-Hardcode Wi-Fi Setup:** Uses `WiFiManager` portals (`Troublemaker_T14` and `Troublemaker_CAM`) so Wi-Fi credentials and competition `team_id` can be configured wirelessly in the field.

---

## System Architecture

<p align="center">
  <img src="docs/system_architecture.png" alt="Troublemaker Team 18 — Multi-Layer IoT Rescue Robot System Architecture" width="100%" />
</p>

<details>
<summary>Interactive Mermaid Architecture View &amp; Layer Breakdown</summary>

- **Layer 01 — Operator & MCC Layer:** Vercel-hosted Web Control Dashboard (`120 ms` mobile gamepad heartbeat, 2-DOF servo sliders, Chart.js telemetry, CSV export), GARUDA Judge Console & Leaderboard, and ESP32-CAM daylight FPV client (`http://troublemaker.local`).
- **Layer 02 — Cloud & Network Transport:** EMQX Serverless TLS Broker (`MQTTS :8883` / `WSS :8084`), Firebase Realtime Database (`/missions/team14.json`), and low-interference `2.4 GHz HT20` Arena Wi-Fi + `pool.ntp.org` (`GMT+7`).
- **Layer 03 — Edge Compute (ESP32 Nodes):** Dual-core `troublemaker_2` controller (`Core 0` network/cloud, `Core 1` `10 ms` real-time control + `1 Hz` telemetry) paired with the dedicated `ESP32CAM //revisi10` vision node (`Port 80` unified HTTP + WS pull).
- **Layer 04 — Hardware & Power Layer:** `100 kHz` I²C sensor/display bus (`MLX90614`, `DS3231`, `SSD1306`), VSPI MicroSD logger (`/logN.csv`), hardware-isolated LEDC motor/servo timers (`T0`, `T1`, `T2`), and `9A` 5V buck converter + `470–1000 µF` ESP32-CAM bulk capacitor.

```mermaid
flowchart TB
    subgraph ROBOT ["Robot Hardware Platform"]
        direction LR
        subgraph MAIN ["ESP32 DevKit V1 — Dual-Core FreeRTOS (troublemaker_2)"]
            CORE1["Core 1: TaskKontrol (10 ms) &amp; TaskTelemetry (1000 ms)"]
            CORE0["Core 0: TaskJaringan &amp; TaskFB (Async HTTPS)"]
        end
        SENS["I2C 100kHz: MLX90614 (0x5A) + DS3231 (0x68) + OLED (0x3C)"]
        SD["SPI: MicroSD (/logN.csv)"]
        ACT["L298N Motors (Timer 2) + MG996R &amp; S3010 Servos (Timers 0 &amp; 1)"]
        CAM["ESP32-CAM AI-Thinker (//revisi10)<br/>Unified Port 80 (/ws Pull &amp; Async /video)"]
        CORE1 --- SENS
        CORE1 --- SD
        CORE1 --- ACT
    end

    subgraph CLOUD ["Cloud &amp; Mission Services"]
        EMQX["EMQX Serverless Broker<br/>MQTTS :8883 / WSS :8084"]
        FB["Firebase RTDB — GARUDA MCC<br/>PATCH /missions/teamXX.json"]
    end

    subgraph OPERATOR ["Operator Station (Mobile / Desktop)"]
        WEB["Troublemaker Web Dashboard<br/>(HTML/JS + MQTT.js + Chart.js)"]
        FPV["Troublemaker FPV Viewer<br/>(http://troublemaker.local or IP)"]
    end

    CORE0 <-->|"MQTTS TLS :8883"| EMQX
    CORE0 -->|"HTTPS PATCH (hotspot: true)"| FB
    EMQX <-->|"WSS TLS :8084"| WEB
    CAM <-->|"Local Wi-Fi Port 80"| FPV
```

</details>

---

## How It Works

### 1. Robot Control & Failsafe Pipeline
- The web dashboard sends `MAJU`, `MUNDUR`, `KIRI`, `KANAN`, or `STOP` over EMQX WebSockets (`:8084`), accompanied by a `120 ms` hold heartbeat while pressed.
- On the ESP32, **Core 0** (`TaskJaringan`) drains MQTT messages without blocking actuators and stores targets atomically via FreeRTOS critical sections (`muxKontrol`).
- **Core 1** (`TaskKontrol`) polls targets every `10 ms`, ramps PWM smoothly, enforces `1800 ms` dead-man stop if connection drops, and feeds back actual servo angles (`[9]PosLengan`, `[10]PosCapit`) in telemetry so browser refreshes never jump the arm.

### 2. Why ESP32-CAM Uses Pipelined Pull Instead of Raw Push
- Raw MJPEG or unpaced push streams can saturate LwIP TCP send buffers over Wi-Fi, causing multi-second frame queues and socket drops (`ENFILE`).
- Instead, `ESP32CAM.ino` runs **one HTTP/WebSocket server on Port 80** (`max_open_sockets = 5`, `TCP_NODELAY = 1`, `SO_SNDTIMEO = 4s`) using **browser-paced credit pull (`1x`, `2x`, `4x`)**. The browser decodes each JPEG via `createImageBitmap()` and immediately requests the next credit, capping queue delay while maintaining smooth `24–28 FPS` even at `30–35 m` range.

---

## Hardware Summary & Power Guidelines

| Node | Core Components | Key Guidelines |
| :--- | :--- | :--- |
| **Main Controller** | ESP32 DevKit V1, L298N + DC Motors, MG996R Arm (`GPIO 4`), Futaba S3010 Gripper (`GPIO 16`), MLX90614 (`0x5A`), DS3231 (`0x68`), OLED SSD1306 (`0x3C`), MicroSD (`CS 5`) | Power both servos from a dedicated **9A DC-DC Buck (`5.0V–5.5V`)**, never from ESP32 `5V`/`3.3V`. Tie all GNDs together as a common ground. |
| **Vision Node** | AI-Thinker ESP32-CAM (`OV2640` with PSRAM), Flash LED (`GPIO 4`) | Supply clean `5V` (`≥ 2A` capability) with a **`470 µF – 1000 µF` capacitor** across `5V`–`GND` near the board pins to absorb Wi-Fi TX peaks. |

Full pin tables and timer assignments are documented in [`docs/WIRING_PINOUT.md`](docs/WIRING_PINOUT.md).

---

## GARUDA Operation Subsystem Compliance

| Subsystem | Implementation | Source Files |
| :--- | :--- | :--- |
| **1. Monitoring** | `MLX90614` target temperature (`°C`) over `100 kHz` I²C SMBus with `5 s` bus recovery | [`sensor.ino`](firmware/troublemaker_2/sensor.ino), [`inisialisasi.ino`](firmware/troublemaker_2/inisialisasi.ino) |
| **2. Telemetry & Logger** | `DS3231` RTC + NTP drift sync, MicroSD `/logN.csv`, OLED readout, live `Chart.js` & CSV export | [`data.ino`](firmware/troublemaker_2/data.ino), [`tampilan.ino`](firmware/troublemaker_2/tampilan.ino), [`index.html`](web-dashboard/index.html) |
| **3. Remote Control** | L298N soft-start + `1800 ms` failsafe, `2°/10ms` servo ramp, `WiFiManager` portal | [`actuator.ino`](firmware/troublemaker_2/actuator.ino), [`komunikasi.ino`](firmware/troublemaker_2/komunikasi.ino) |
| **4. Video Streaming** | Single-port WebSocket pipelined pull (`2x`) + async MJPEG, `troublemaker.local` mDNS, `90°` UI rotation | [`ESP32CAM.ino`](firmware/ESP32CAM/ESP32CAM.ino) |
| **5. Mission Notification** | Instant valid hotspot latch (`>= 50.0°C`) → Heap-Safe `HTTPS PATCH {"hotspot":true}` (`8 s` timeout) + `5 s` retry + MQTT feedback | [`komunikasi.ino`](firmware/troublemaker_2/komunikasi.ino), [`data.ino`](firmware/troublemaker_2/data.ino) |
| **6. Power & Safety** | Isolated buck rail, bulk decoupling, H-bridge `250 µs` dead-time, separate LEDC timers | [`docs/WIRING_PINOUT.md`](docs/WIRING_PINOUT.md) |

---

## Team 18 — Troublemaker

| Member | Role | Core Focus |
| :--- | :--- | :--- |
| **Gilang Pratama E.** | *Embedded Systems (ESP32) & Data QA* | Dual-core FreeRTOS firmware architecture, actuator/sensor validation, and data accuracy |
| **Adriansyah Arifin Ilham** | *IoT Dashboard & Vision Engineer* | MQTT WebSocket dashboard UI/UX, Vercel deployment, and `ESP32-CAM` wireless streaming |
| **Abdul Rahman** | *Hardware & Robotics Engineer* | Mechanical robot assembly, power distribution, motor driver & sensor module integration |

---

## Project Structure

> Arduino IDE requires each sketch folder name to match its main `.ino` filename (`troublemaker_2/troublemaker_2.ino` and `ESP32CAM/ESP32CAM.ino`).

```text
IoT-Final-Project-Troublemaker-Team/
├── README.md                              Main documentation (overview, setup & reference)
├── LICENSE                                MIT open-source license
├── .gitignore                             Build/OS/deployment ignore rules
├── docs/
│   ├── WIRING_PINOUT.md                   Pin mappings, LEDC timers & power wiring
│   └── ARCHITECTURE_AND_TESTING.md        FreeRTOS timing, safety FSM, camera presets & checklist
├── firmware/
│   ├── ESP32CAM/
│   │   └── ESP32CAM.ino                   AI-Thinker camera firmware (//revisi10, single Port 80)
│   └── troublemaker_2/
│       ├── troublemaker_2.ino             setup(), FreeRTOS dual-core task launch & mutex init
│       ├── konfigurasi.h                  Pins, timer channels, servo limits & MQTT/Firebase config
│       ├── inisialisasi.ino               OLED/RTC/MLX/SD boot init & WiFiManager portal
│       ├── sensor.ino                     MLX90614 reading, DS3231/NTP sync & I2C recovery
│       ├── actuator.ino                   L298N motor failsafe/soft-start & ramped 2-servo control
│       ├── komunikasi.ino                 Fast Wi-Fi reconnect, EMQX MQTTS pub/sub & Firebase PATCH
│       ├── data.ino                       MicroSD CSV logger, hotspot latch & 11-field telemetry
│       ├── tampilan.ino                   OLED SSD1306 live diagnostics & component error screen
│       ├── animasi.ino                    OLED boot animation sequence
│       └── animasi_logo.h                 PROGMEM splash bitmap frames
└── web-dashboard/
    ├── index.html                         Single-page MQTT WebSocket dashboard & analytics UI
    ├── logo.png                           Team 18 emblem
    ├── jaket-biru.jpeg                    Team showcase photo
    ├── jaket-hitam.jpeg                   Team showcase photo
    └── baju-putih.jpeg                    Team showcase photo
```

---

## Installation & Usage

### 1. Download Repository

**Option A — Git Clone:**
```bash
git clone https://github.com/Gizyxx/IoT-Final-Project-Troublemaker-Team.git
```

**Option B — Download ZIP:**
Click **Code → Download ZIP** on GitHub, then extract before opening the `.ino` files in Arduino IDE.

### 2. Install Board Package & Libraries

1. Install **Arduino IDE** and add **esp32** by *Espressif Systems* via **Boards Manager**.
2. Install the following libraries via **Library Manager**:
   - `WiFiManager` (tzapu)
   - `PubSubClient` (Nick O'Leary)
   - `ESP32Servo`
   - `Adafruit MLX90614 Library`
   - `RTClib`
   - `Adafruit GFX Library` & `Adafruit SSD1306`

### 3. Configure Credentials (Public Repo Safety)

For public repository safety, `MQTT_USER` and `MQTT_PASS` inside [`firmware/troublemaker_2/konfigurasi.h`](firmware/troublemaker_2/konfigurasi.h) and [`web-dashboard/index.html`](web-dashboard/index.html) use `YOUR_MQTT_USERNAME` / `YOUR_MQTT_PASSWORD`. Fill in your EMQX broker credentials before compiling or hosting. Wi-Fi SSID/password and `team_id` (`team14`) are entered dynamically through the **WiFiManager** portal.

### 4. Arduino IDE Board Settings & Flashing

| Sketch | Board Selection | Critical Settings |
| :--- | :--- | :--- |
| `firmware/troublemaker_2/troublemaker_2.ino` | **ESP32 Dev Module** | **Partition Scheme:** `Huge APP (3MB No OTA/1MB SPIFFS)` *(recommended; default 1.25 MB partition sits at ~99% usage due to OLED splash frames)* |
| `firmware/ESP32CAM/ESP32CAM.ino` | **AI Thinker ESP32-CAM** | **PSRAM:** `Enabled` \| Ground `GPIO 0` (`IO0`) to `GND` during upload, then remove jumper and press `RST` |

### 5. Field Operation

1. Power on the robot. Connect your phone to Wi-Fi portal **`Troublemaker_T14`** (`192.168.4.1`) if prompted, enter the arena Wi-Fi credentials and competition `team_id` *(hold `BOOT / GPIO 0` for `> 2.5 s` anytime to reopen)*.
2. Connect to **`Troublemaker_CAM`** (`192.168.4.1`) and enter the same Wi-Fi credentials. When connected, the Flash LED blinks `4×` and Serial Monitor (`115200` baud) prints `http://troublemaker.local` and the assigned IP.
3. Open **https://troublemaker-mqtt.vercel.app** (or your hosted [`web-dashboard/index.html`](web-dashboard/index.html)) for robot control & telemetry, and open `http://troublemaker.local` in a mobile browser for live FPV video.

---

## MQTT Topics & Payload Reference

| Topic | Direction | Payload Format | Purpose |
| :--- | :--- | :--- | :--- |
| `troublemaker/robot/kendali` | Web → ESP32 | `MAJU`, `MUNDUR`, `KIRI`, `KANAN`, `STOP`, `L:<0-180>`, `C:<0-180>`, `SERVO_RESET`, `CAPIT_STOP` | Motor drive & 2-DOF servo actuation |
| `troublemaker/robot/speed` | Web → ESP32 | `0`–`255` | Motor PWM speed limit |
| `troublemaker/robot/config` | Web → ESP32 | `25.0`–`200.0` | Dynamic Firebase hotspot threshold (`°C`) |
| `troublemaker/robot/suhu` | ESP32 → Web | `tempObj,rtcTime,logFile,netStatus,stMLX,stRTC,stSD,stOLED,hotspotSent,posL,posC` | `1 Hz` sensor telemetry, subsystem health & servo sync |
| `troublemaker/robot/firebase` | ESP32 → Web | `OK,<httpCode>,<temp>,<rtcTime>` or `ERR,<httpCode>,<temp>,<rtcTime>` | Real-time Firebase RTDB checkpoint confirmation |

---

## Troubleshooting Quick Reference

| Symptom | Likely Cause | Resolution |
| :--- | :--- | :--- |
| Arduino IDE fails `Sketch too big` on `troublemaker_2` | Default 1.25 MB partition selected | Set **Tools → Partition Scheme → `Huge APP (3MB No OTA/1MB SPIFFS)`** |
| ESP32-CAM fails upload (`The chip stopped responding`) | `GPIO 0` not grounded or unstable USB-TTL 5V | Bridge `GPIO 0` ↔ `GND`, press `RST` before upload, use short USB cable / external 5V |
| `OLED` shows `NO PSRAM!` on ESP32-CAM web header | PSRAM disabled in Arduino IDE | Enable **Tools → PSRAM → `Enabled`** and re-upload |
| Timestamp stays `0000/00/00` offline | `DS3231` coin battery depleted | Replace CR2032 battery or connect once to Wi-Fi so NTP auto-writes the RTC |
| Firebase logs `ERR,401` or `ERR,403` | Arena RTDB write access still locked by judge | Wait for judge to set mission phase active; ESP32 auto-retries every `5 s` |

---

<div align="center">
  <sub>Licensed under the <a href="LICENSE">MIT License</a> • <strong>Troublemaker Team 18</strong> — Electrical Engineering UMRAH</sub>
</div>
