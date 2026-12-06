# System Architecture, Timing & Validation Guide

Technical engineering reference for the **Troublemaker Team 18** IoT Rescue Bot (`EEL11139` — *GARUDA Operation*).

---

## 1. Dual-Core FreeRTOS Task Partitioning (`troublemaker_2`)

| FreeRTOS Task | Core | Priority | Stack | Period / Trigger | Responsibilities |
| :--- | :--- | :--- | :--- | :--- | :--- |
| `TaskJaringan` (`loopKomunikasi`) | Core `0` | `2` | `16384 B` | Continuous (`1–2 ms` yield) | Wi-Fi fast reconnect (`1s` + `3.5s`), background NTP sync, EMQX MQTTS (`8883`) pub/sub, spawns `TaskFB` |
| `TaskFB` (`taskKirimFirebase`) | Core `0` | `2` | `12288 B` | Event-triggered (`>= 50.0°C`) | HTTPS `PATCH {"hotspot":true}` to Firebase RTDB (`8s` timeout, `5s` retry latch, auto Heap-Safe exclusive TLS slot if `MaxAlloc < 48 KB` or retry) |
| `TaskKontrol` (`loopKontrol`) | Core `1` | `3` | `4096 B` | Deterministic `10 ms` (`vTaskDelayUntil`) | L298N direction + soft-start PWM + `1800 ms` dead-man failsafe + `2°/10ms` servo ramp |
| `TaskTelemetry` (`loopTelemetry`) | Core `1` | `1` | `8192 B` | `1000 ms` telemetry loop | I²C fault check (`0x3C`, `0x5A`), DS3231/NTP timestamp, MLX90614 read, MicroSD log, OLED refresh, BOOT reset button |

Thread safety between Core 0 and Core 1 is enforced via FreeRTOS critical sections (`portMUX_TYPE muxKontrol` for motor/servo state and `portMUX_TYPE muxData` for sensor/Firebase state).

---

## 2. Safety & Reliability Mechanisms

### Motor & Servo Safety
- **Boot Safe State:** `setupPinMotorAman()` forces `ENA`, `ENB`, and `IN1..IN4` to `LOW` before actuator/OLED initialization.
- **Dead-Man Failsafe (`1800 ms`):** Web dashboard transmits a `120 ms` hold heartbeat while driving; if network drops or the browser loses focus (`blur`/`visibilitychange`), `eksekusiMotor()` halts both motors automatically after `1800 ms`.
- **H-Bridge Reversal Dead-Time (`250 µs`):** PWM drops to `0` for `250 µs` before reversing `IN1..IN4` polarity.
- **Servo Position Desync Protection:** Telemetry payload (`troublemaker/robot/suhu`) carries fields `[9]PosLengan` and `[10]PosCapit`, keeping any reconnecting or refreshed browser synced with physical servo angles.

### Timekeeping & Data Logger Integrity
- **Non-Volatile RTC Priority:** On boot, `DS3231` time is kept if `!rtc.lostPower()` and year is in `2024..2099` (never overwritten by `__DATE__`/`__TIME__`).
- **NTP Drift Correction:** When Wi-Fi NTP (`pool.ntp.org`, `GMT+7`) succeeds, `sensor.ino` corrects `DS3231` only if drift exceeds `10 seconds`.
- **Resilient MicroSD Logging:** Sensor errors record `ERR` in `/logN.csv` instead of stale temperatures; card removal/re-insertion recovers every `5 seconds`.

### Firebase Hotspot Checkpoint State Machine
1. Valid `MLX90614` readings (`suhuObjek >= batasSuhuHotspot`, default `50.0°C`, configurable `25.0–200.0°C`) trigger `needFirebaseHotspot = true` immediately when `< 250.0°C` (or after `2` consecutive readings if `>= 250.0°C` for spike rejection), latching `hotspotTriggerTemp` & `hotspotTriggerTime`.
2. `kirimDataHotspot()` checks contiguous free DRAM (`ESP.getMaxAllocHeap()`): when `>= 48 KB` on initial attempt, `TaskFB` (`12288 B` stack, Priority `2`, `8s` timeout) runs concurrently; if contiguous heap is tight or a previous attempt failed (`fbConsecutiveFail >= 1`), **Heap-Safe Mode** pauses MQTT briefly (`mqtt.disconnect(); espClient.stop();`) so Firebase `HTTP PATCH {"hotspot":true}` gets 100% TLS heap and immediately forces `lastMqttCheck = 0` to reconnect MQTT in `< 1s`.
3. Result (`OK,<code>,<temp>,<time>` or `ERR,<code>,<temp>,<time>`) is published on `troublemaker/robot/firebase` and shown via lightweight dashboard toast (`<= 2s`), terminal log, and `ACTIVITY LOG` table.
4. On failure, retries every `5000 ms` until accepted; after `OK`, `5.0°C` hysteresis resets the trigger when cooled below `batasBahaya - 5.0°C`.

---

## 3. ESP32-CAM Low-Latency Architecture (`//revisi10`)

- **Unified Single-Server Port 80 (`httpServer`):** Eliminates the LwIP socket exhaustion (`errno 23 / ENFILE`) caused by dual-server configurations. Reserves `max_open_sockets = 5` with `lru_purge_enable = true`, `TCP_NODELAY = 1`, and `SO_SNDTIMEO = 4s`.
- **Browser-Paced Pipelined Pull (`wsHandler`):** Browser issues frame credits (`1x`, `2x`, or `4x`) over `/ws`, preventing ESP32 TCP send-buffer bloat (`~24–28 FPS` with `< 40 ms` latency at `QVGA 320x240` up to `30–35 m` line-of-sight). Missed camera grabs return `{"miss":1,...}` so credits never deadlock.
- **Async MJPEG Fallback (`/video`):** Offloads multipart chunk streaming to a dedicated `mjpeg_tx` task via `httpd_req_async_handler_begin()` so HTTP control requests remain responsive.
- **Daylight Operator UI:** High-contrast light theme (`#ffffff`), non-overlapping 2-row telemetry header (`FPS` turns red below `10 FPS` and solid red below `5 FPS`), lightweight `90°/180°/270°` CSS rotation, instant `Flip`/`Mirror`, and WebSocket in-band control (`Cflash=...`, `Cres=...`, `Cqual=...`).

### Recommended Contest Camera Profiles

| Contest Scenario | Mode | Resolution | JPEG Quality | Purpose |
| :--- | :--- | :--- | :--- | :--- |
| **Primary Race / Search** | `Smooth Pipeline (2x)` | `QVGA 320x240` | `Seimbang (12)` | High FPS (`24–28 FPS`) + crisp obstacle & victim visibility |
| **Tight Turns / Precision Grip** | `Direct 1x Low-Latency` | `QVGA 320x240` | `Lancar (15)` | Minimum frame queue delay for rapid steering & claw alignment |
| **Congested 2.4 GHz / Far Range** | `Direct 1x Low-Latency` | `QVGA 320x240` | `Ringan (18)` | Smallest frame KB when FPS drops into red (`< 10 FPS`) |

---

## 4. Technical Inspection & Validation Checklist

- [ ] **5-Minute Continuous Stress Test:** Drive motors + articulate arm/gripper + stream ESP32-CAM simultaneously for ≥5 minutes with zero brownout resets or MQTT disconnects.
- [ ] **Subsystem Full Array Check:** Verify `MLX90614`, `DS3231` timestamp, `MicroSD` `/logN.csv` output, `OLED` readout, `EMQX` online badge, and `ESP32-CAM` live feed.
- [ ] **Team ID Verification:** Confirm `WiFiManager` parameter `team_id` (`team14` or assigned competition slot) matches the Judge Console before mission start.
- [ ] **Firebase End-to-End Check:** Heat `MLX90614 >= 50.0°C` and verify `FB:OK` on OLED + brief green toast notification (`HTTP 200`, `<= 2s`) on dashboard.
