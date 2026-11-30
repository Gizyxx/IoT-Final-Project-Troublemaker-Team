# GARUDA Operation: IoT Rescue Bot — Troublemaker (Team 18)

An ESP32-based Search-and-Rescue IoT Robot system developed for the **Internet of Things (EEL11139)** final Project-Based Learning (PjBL) challenge at **Department of Electrical Engineering, Universitas Maritim Raja Ali Haji (UMRAH)**.

The robot performs remote navigation, object manipulation via a 2-DOF servo gripper arm, non-contact thermal hotspot scanning (`MLX90614`), local MicroSD CSV data logging with `DS3231` RTC + Wi-Fi NTP synchronization, real-time MQTT over TLS telemetry to a web control dashboard, live ESP32-CAM video streaming, and automated mission hotspot reporting to Firebase Realtime Database (`GARUDA Operation Mission Control`).

---

## Live Web Dashboard

- **Production Dashboard:** https://troublemaker-mqtt.vercel.app

---

## Team 18 — Troublemaker

| Member | Role / Institution |
| :--- | :--- |
| **Gilang Pratama E.** | Department of Electrical Engineering — UMRAH |
| **Adriansyah Arifin I.** | Department of Electrical Engineering — UMRAH |
| **Abdul Rahman** | Department of Electrical Engineering — UMRAH |

---

## System Architecture

```mermaid
flowchart LR
    WEB["Web Control Dashboard<br/>(HTML/JS + Chart.js + MQTT.js)"] <-->|"WSS TLS :8084<br/>EMQX Cloud"| MQTT["EMQX MQTT Broker"]
    MQTT <-->|"MQTTS TLS :8883"| ESP["ESP32 DevKit V1<br/>Dual-Core FreeRTOS"]
    ESP -->|"I2C 100kHz"| SENS["MLX90614 + DS3231 RTC + OLED SSD1306"]
    ESP -->|"SPI"| SD["MicroSD Card (/logN.csv)"]
    ESP -->|"PWM + LEDC"| ACT["L298N DC Motors + Lengan MG996R + Capit Futaba S3010 + Buzzer"]
    ESP -->|"HTTPS PATCH (>= 50°C)"| FB["Firebase RTDB<br/>(GARUDA Mission Control)"]
    CAM["ESP32-CAM AI-Thinker<br/>(matarobot.local)"] -->|"MJPEG HTTP Stream"| WEB_CAM["Operator Browser"]
```

### Dual-Core FreeRTOS Architecture (`troublemaker_2`)

- **Core 0 — `TaskJaringan` (`loopKomunikasi`, Priority 1):** Manages Wi-Fi reconnection, background NTP time sync, MQTT TLS (`8883`) pub/sub, and non-blocking Firebase HTTPS `PATCH` hotspot reporting.
- **Core 1 — `TaskKontrol` (`loopKontrol`, Priority 3, 10 ms tick):** Real-time L298N motor execution with `850 ms` dead-man failsafe & reversal dead-time, smooth `5°` step servo ramping (Timer 0 & Timer 1 isolated from motor PWM on Timer 2), and non-blocking buzzer tones (Timer 3).
- **Core 1 — `TaskTelemetry` (`loopTelemetry`, Priority 1):** Periodic MLX90614 object temperature acquisition, DS3231/NTP timestamping, MicroSD incremental CSV logging (`/log1.csv`, `/log2.csv`, ...), and OLED SSD1306 status rendering.

---

## Key Features

- **Real-Time Differential Drive Control:** L298N DC motor navigation (`MAJU`, `MUNDUR`, `KIRI`, `KANAN`, `STOP`) with adjustable PWM limiter (`0–255`), `150 ms` web pointer heartbeat, and automatic `850 ms` dead-man failsafe stop if connectivity drops.
- **2-DOF Servo Arm & Gripper Control:** Dedicated 50 Hz hardware LEDC timers (`Timer 0` for `servoCapit` Futaba S3010, `Timer 1` for `servoLengan` MG996R). Both servos initialize at `0°`, respond to deterministic `±5°` step commands (`L:<deg>`, `C:<deg>`), and support safe ramped `SERVO_RESET` to `0°`.
- **Object Temperature Monitoring (`MLX90614`):** Reads non-contact target object temperature (`°C`) over SMBus `100 kHz` I2C, plotted live on both the Control Console and Monitoring views.
- **Resilient Timekeeping (`DS3231` + Wi-Fi NTP):** Preserves valid stored RTC time across power cycles without compile-time reset, automatically synchronizing from `pool.ntp.org` (`GMT+7`) only if the RTC battery is depleted or clock drift exceeds `10 s`.
- **Hotspot Alert & Firebase Confirmation:** Automatically sends `PATCH {"hotspot":true}` to Firebase when object temperature reaches the configured threshold (default `50.0°C`, dynamically configurable from the web dashboard), publishing an immediate HTTP confirmation (`troublemaker/robot/firebase`) displayed via a pop-up toast notification, mini-terminal log, and the `ACTIVITY LOG` table + CSV export.
- **Offline Resilient Logging:** Non-blocking MicroSD initialization and automatic incremental log filenames (`/logN.csv`) so SD card issues never hang OLED or actuator tasks.
- **ESP32-CAM Live Video Stream:** Standalone `ESP32-CAM` AI-Thinker firmware serving live MJPEG video via `http://matarobot.local` / IP with flash LED control.

---

## Repository Structure

```text
.
├── docs/
│   └── WIRING_PINOUT.md          # Complete ESP32 & ESP32-CAM pinout, LEDC timers, and power guide
├── firmware/
│   ├── esp32_cam/
│   │   └── ESP32CAM.ino          # ESP32-CAM AI-Thinker MJPEG web server firmware
│   └── troublemaker_2/
│       ├── troublemaker_2.ino    # Main sketch, FreeRTOS setup, brownout guard
│       ├── konfigurasi.h         # Credentials, constants, LEDC timers, pin definitions
│       ├── actuator.ino          # L298N motor & 2-servo control tasks
│       ├── komunikasi.ino        # Wi-Fi, MQTT TLS callbacks, Firebase HTTPS PATCH
│       ├── sensor.ino            # MLX90614 & DS3231 + NTP time reading
│       ├── data.ino              # MicroSD CSV logging & hotspot trigger logic
│       ├── inisialisasi.ino      # Boot init for OLED, RTC, MLX90614, MicroSD, NTP
│       ├── tampilan.ino          # OLED SSD1306 runtime & error display
│       ├── buzzer.ino            # Non-blocking LEDC audio feedback
│       ├── animasi.ino           # OLED boot splash animations
│       └── animasi_logo.h        # Bitmap frames for OLED boot animation
├── web-dashboard/
│   ├── index.html                # Single-page MQTT WebSockets control & telemetry dashboard
│   ├── logo.png                  # Team 18 emblem
│   └── *.jpeg                    # Team member showcase photos
├── .gitignore
└── README.md
```

---

## Hardware & Libraries Required

### Hardware Components
- ESP32 DevKit V1 (30-pin)
- ESP32-CAM (AI-Thinker)
- L298N Dual H-Bridge Motor Driver + 4x/2x DC Geared Motors
- 1x MG996R Servo (Arm Lift) + 1x Futaba S3010 Servo (Gripper)
- MLX90614 Infrared Non-Contact Temperature Sensor
- DS3231 I2C Real-Time Clock Module
- OLED SSD1306 128x64 I2C (`0x3C`)
- MicroSD Card Module (SPI) + FAT32 MicroSD Card
- Active/Passive Buzzer
- 9A Step-Down DC-DC Buck Converter (5.0V–5.5V rail dedicated for Servos, common GND with ESP32 & L298N)

Full pin mapping and power wiring notes are available in [`docs/WIRING_PINOUT.md`](docs/WIRING_PINOUT.md).

### Arduino Libraries (`troublemaker_2`)
Install the following libraries via Arduino IDE Library Manager:
- `ESP32` Board Package (Espressif Systems)
- `PubSubClient`
- `RTClib` (Adafruit)
- `Adafruit MLX90614 Library`
- `Adafruit GFX Library` & `Adafruit SSD1306`
- `ESP32Servo`

---

## How to Run the System

### 1. Configure & Flash the Main Robot (`ESP32 DevKit V1`)
1. Open [`firmware/troublemaker_2/troublemaker_2.ino`](firmware/troublemaker_2/troublemaker_2.ino) in **Arduino IDE**.
2. Open the `konfigurasi.h` tab and fill in your credentials:
   ```cpp
   const char* WIFI_SSID = "YOUR_WIFI_SSID";
   const char* WIFI_PASS = "YOUR_WIFI_PASSWORD";
   const char* MQTT_USER = "YOUR_MQTT_USERNAME";
   const char* MQTT_PASS = "YOUR_MQTT_PASSWORD";
   ```
3. Select Board **ESP32 Dev Module** and upload to the main ESP32.
4. Open Serial Monitor at **`115200` baud** to verify Wi-Fi, MQTT TLS, I2C sensors, and FreeRTOS task startup.

### 2. Configure & Flash the Camera (`ESP32-CAM`)
1. Open [`firmware/esp32_cam/ESP32CAM.ino`](firmware/esp32_cam/ESP32CAM.ino) in **Arduino IDE**.
2. Update `WIFI_SSID` and `WIFI_PASS` to match your local hotspot/router.
3. Select Board **AI Thinker ESP32-CAM**, connect FTDI/USB-TTL (`GPIO 0` to `GND` during upload), flash, then remove the `GPIO 0` jumper and reset.
4. Access the camera stream at `http://matarobot.local` or the IP printed on Serial Monitor.

### 3. Open the Web Control Dashboard
- Open **https://troublemaker-mqtt.vercel.app** on a phone or laptop browser (or host [`web-dashboard/`](web-dashboard/) on Vercel / any static host).
- Wait until both **ESP32** and **EMQX** status indicators in the top-right header turn cyan (`online`), then drive the robot, adjust PWM speed, control arm/gripper servos in `5°` increments, monitor live object temperature, and export `ACTIVITY_LOG_*.csv`.

---

## MQTT Topics Reference

| Topic | Direction | Payload Format |
| :--- | :--- | :--- |
| `troublemaker/robot/kendali` | Web → ESP32 | `MAJU`, `MUNDUR`, `KIRI`, `KANAN`, `STOP`, `L:<0-180>`, `C:<0-180>`, `SERVO_RESET`, `CAPIT_STOP` |
| `troublemaker/robot/speed` | Web → ESP32 | Integer `0`–`255` (motor PWM duty cycle) |
| `troublemaker/robot/config` | Web → ESP32 | Float `20.0`–`200.0` (hotspot trigger threshold in `°C`) |
| `troublemaker/robot/suhu` | ESP32 → Web | `tempObj,rtcTime,logFile,netStatus,stMLX,stRTC,stSD,stOLED,hotspotSent` |
| `troublemaker/robot/firebase` | ESP32 → Web | `OK,<httpCode>,<temp>,<rtcTime>` or `ERR,<httpCode>,<temp>,<rtcTime>` |
