# Hardware Wiring & Pinout Guide — Troublemaker (Team 18)

## 1. Main Controller: ESP32 DevKit V1 (30-Pin)

### I2C Bus (`100 kHz` SMBus-compatible)
Shared by **OLED SSD1306 (`0x3C`)**, **MLX90614 (`0x5A`)**, and **RTC DS3231**:

| Signal | ESP32 GPIO |
| :--- | :--- |
| `SDA` | `GPIO 21` |
| `SCL` | `GPIO 22` |

### SPI Bus (MicroSD Card Module)

| Signal | ESP32 GPIO |
| :--- | :--- |
| `CS` | `GPIO 5` |
| `SCK` | `GPIO 18` |
| `MISO` | `GPIO 19` (`INPUT_PULLUP`) |
| `MOSI` | `GPIO 23` |

### Motor Driver (L298N)

| Pin | Function | ESP32 GPIO | LEDC Channel / Timer |
| :--- | :--- | :--- | :--- |
| `ENA` | Right/Side-A PWM (`1500 Hz`, 8-bit) | `GPIO 14` | Ch 4 / Timer 2 |
| `IN1` | Motor A Direction 1 | `GPIO 27` | Digital Output |
| `IN2` | Motor A Direction 2 | `GPIO 26` | Digital Output |
| `IN3` | Motor B Direction 1 | `GPIO 25` | Digital Output |
| `IN4` | Motor B Direction 2 | `GPIO 33` | Digital Output |
| `ENB` | Left/Side-B PWM (`1500 Hz`, 8-bit) | `GPIO 32` | Ch 5 / Timer 2 |

### Servos & Buzzer (Isolated LEDC Timers)

| Actuator | Model | ESP32 GPIO | LEDC Timer / Channel | Pulse Range |
| :--- | :--- | :--- | :--- | :--- |
| `servoCapit` (Gripper) | Futaba S3010 | `GPIO 16` | Timer 0 (`50 Hz`) | `600–2350 us` |
| `servoLengan` (Arm Lift) | MG996R | `GPIO 4` | Timer 1 (`50 Hz`) | `500–2400 us` |
| Buzzer | Active/Passive Buzzer | `GPIO 13` | Timer 3 / Ch 6 | Non-blocking |

> **Power Supply Note:** Power both servos from a dedicated **9A DC-DC step-down converter** set to **`5.0V–5.5V`** (up to 6.0V max for Futaba S3010) rather than the ESP32 `5V` pin. Connect all grounds (**Battery GND**, **Step-Down GND**, **L298N GND**, **ESP32 GND**, **Servo GND**) together as a single common ground.

---

## 2. Camera Module: ESP32-CAM (AI-Thinker)

| Signal | ESP32-CAM GPIO |
| :--- | :--- |
| `PWDN` | `32` |
| `RESET` | `-1` (NC) |
| `XCLK` | `0` |
| `SIOD (SDA)` | `26` |
| `SIOC (SCL)` | `27` |
| `D0..D7` | `5, 18, 19, 21, 36, 39, 34, 35` |
| `VSYNC` | `25` |
| `HREF` | `23` |
| `PCLK` | `22` |
| `LED_FLASH` | `4` |
| `STATUS_LED` | `33` (active LOW) |
