# Hardware Wiring & Pinout Reference — Troublemaker (Team 18)

Complete electrical interface, hardware timer isolation, and power distribution guide for the **GARUDA Operation Rescue Bot** (`troublemaker_2` main controller + `ESP32-CAM` vision node).

---

## 1. Main Robot Controller — `ESP32 DevKit V1` (30-Pin)

### 1.1 I²C Bus (`100 kHz` SMBus-Compatible)

Shared by **OLED SSD1306 (`0x3C`)**, **MLX90614 (`0x5A`)**, and **DS3231 RTC (`0x68`)**:

| Signal | ESP32 GPIO | Connected Modules | Notes |
| :--- | :--- | :--- | :--- |
| `SDA` | `GPIO 21` | OLED, MLX90614, DS3231 | `Wire.setClock(100000)` required by MLX90614 SMBus |
| `SCL` | `GPIO 22` | OLED, MLX90614, DS3231 | Auto-recovery bus re-init every `5 s` on fault |

### 1.2 SPI Bus (MicroSD Card Module)

| Signal | ESP32 GPIO | Notes |
| :--- | :--- | :--- |
| `CS` | `GPIO 5` | Output high during I²C/OLED boot |
| `SCK` | `GPIO 18` | Hardware VSPI |
| `MISO` | `GPIO 19` | `INPUT_PULLUP` enabled before init |
| `MOSI` | `GPIO 23` | Hardware VSPI |

- Initializes at `4 MHz` with automatic fallback to `1 MHz`.
- Auto-recovers every `5 s` if the card is disconnected at runtime.
- Generates incremental CSV files (`/log1.csv`, `/log2.csv`, ...) with format `Waktu,Suhu Objek,Status`.

### 1.3 Motor Driver (`L298N` Dual H-Bridge)

| Pin | Function | ESP32 GPIO | LEDC Config |
| :--- | :--- | :--- | :--- |
| `ENA` | Left/Channel-A PWM | `GPIO 14` | Channel `4`, `1500 Hz`, 8-bit (`0–255`) |
| `IN1` | Motor A Direction 1 | `GPIO 27` | Digital Output |
| `IN2` | Motor A Direction 2 | `GPIO 26` | Digital Output |
| `IN3` | Motor B Direction 1 | `GPIO 25` | Digital Output |
| `IN4` | Motor B Direction 2 | `GPIO 33` | Digital Output |
| `ENB` | Right/Channel-B PWM | `GPIO 32` | Channel `5`, `1500 Hz`, 8-bit (`0–255`) |

- Software protection includes `250 µs` H-bridge reversal dead-time, `35 PWM / 10 ms` soft-start ramp, and `1800 ms` dead-man failsafe stop.

### 1.4 2-DOF Robotic Arm & Gripper Servos (`50 Hz` Isolated Timers)

| Actuator | Servo Model | ESP32 GPIO | LEDC Timer | Angle Limits | Pulse Limits | Step |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| `servoCapit` (Gripper) | Futaba S3010 | `GPIO 16` | Timer `0` | `0°–180°` | `600–2350 µs` | `±5°` |
| `servoLengan` (Arm Lift) | MG996R | `GPIO 4` | Timer `1` | `0°–180°` | `580–2350 µs` | `±5°` |

- Both servos initialize smoothly to `0°` (`SERVO_DEFAULT_DEG`) and ramp at `≤ 2° / 10 ms` (`~200°/s`) to eliminate high-inrush current spikes when moving alongside DC motors.

### 1.5 Configuration Portal Button (`WiFiManager`)

| Signal | ESP32 GPIO | Trigger |
| :--- | :--- | :--- |
| `BOOT_BTN_PIN` | `GPIO 0` | Hold at startup or hold `> 2.5 s` during operation to launch `Troublemaker_T14` AP portal |

---

## 2. Vision Node — `ESP32-CAM` (`AI-Thinker` OV2640)

| Signal | ESP32-CAM GPIO | Function |
| :--- | :--- | :--- |
| `PWDN` | `GPIO 32` | Camera power down control |
| `RESET` | `-1` (NC) | Software reset |
| `XCLK` | `GPIO 0` | `20 MHz` camera master clock (`LEDC_TIMER_0` / `LEDC_CHANNEL_0`) |
| `SIOD (SDA)` | `GPIO 26` | SCCB camera I²C data |
| `SIOC (SCL)` | `GPIO 27` | SCCB camera I²C clock |
| `D0`..`D7` | `5, 18, 19, 21, 36, 39, 34, 35` | Parallel 8-bit pixel bus |
| `VSYNC` | `GPIO 25` | Vertical sync |
| `HREF` | `GPIO 23` | Horizontal reference |
| `PCLK` | `GPIO 22` | Pixel clock |
| `LED_FLASH` | `GPIO 4` | High-brightness white LED (`4×` connect indicator + manual web toggle) |
| `STATUS_LED` | `GPIO 33` | Rear red indicator LED (Active `LOW`) |

> **Hardware Note on `GPIO 0` (`IO0`):** On AI-Thinker ESP32-CAM, `GPIO 0` drives the `20 MHz` camera `XCLK`. Never pull `IO0` to `GND` while streaming; only ground `IO0` during UART firmware flashing.

---

## 3. Power Distribution & Signal Integrity Guidelines

1. **Isolated High-Current Servo Rail:** Power `MG996R` and `Futaba S3010` from a dedicated **9A DC-DC Buck Converter (`5.0V–5.5V`)** — never from the ESP32 `5V` or `3.3V` onboard regulator pin.
2. **ESP32-CAM Bulk Decoupling:** Solder a **low-ESR electrolytic capacitor (`470 µF – 1000 µF`)** directly across `5V` and `GND` near the ESP32-CAM pins to absorb Wi-Fi TX (`19.5 dBm`) and Flash LED current peaks.
3. **Star / Common Ground:** Tie **Battery GND**, **Buck Converter GND**, **L298N GND**, **ESP32 DevKit GND**, **Servo GND**, and **ESP32-CAM GND** together cleanly to prevent ground bounce on I²C/SPI lines.
