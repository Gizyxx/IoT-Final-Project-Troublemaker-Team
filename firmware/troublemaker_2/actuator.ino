int posCapit = SERVO_DEFAULT_DEG;
int posLengan = SERVO_DEFAULT_DEG;

void setupPinMotorAman() {
  pinMode(ENA_PIN, OUTPUT);
  pinMode(IN1_PIN, OUTPUT);
  pinMode(IN2_PIN, OUTPUT);
  pinMode(ENB_PIN, OUTPUT);
  pinMode(IN3_PIN, OUTPUT);
  pinMode(IN4_PIN, OUTPUT);

  digitalWrite(ENA_PIN, LOW);
  digitalWrite(ENB_PIN, LOW);
  digitalWrite(IN1_PIN, LOW);
  digitalWrite(IN2_PIN, LOW);
  digitalWrite(IN3_PIN, LOW);
  digitalWrite(IN4_PIN, LOW);
}

void setupPinAktuator() {
  setupPinMotorAman();

  // Alokasi Timer 0 & Timer 1 KHUSUS masing-masing servo MG996R (50 Hz murni, bebas bentrok motor)
  ESP32PWM::allocateTimer(SERVO_TIMER_CAPIT);
  ESP32PWM::allocateTimer(SERVO_TIMER_LENGAN);

  const int defaultUsLengan = map(SERVO_DEFAULT_DEG, 0, 180, SERVO_LENGAN_MIN_US, SERVO_LENGAN_MAX_US);
  const int defaultUsCapit  = map(SERVO_DEFAULT_DEG, 0, 180, SERVO_CAPIT_MIN_US, SERVO_CAPIT_MAX_US);

  // Pasang servo bertahap agar bebas hentakan arus awal
  servoCapit.setPeriodHertz(50);
#if SERVO_CAPIT_MODE_360
  int chCapit = servoCapit.attach(SERVO_CAPIT_PIN, SERVO_MIN_US, SERVO_MAX_US);
  servoCapit.writeMicroseconds(SERVO_CAPIT_STOP_US);
#else
  int chCapit = servoCapit.attach(SERVO_CAPIT_PIN, SERVO_CAPIT_MIN_US, SERVO_CAPIT_MAX_US);
  servoCapit.writeMicroseconds(defaultUsCapit);
#endif
  posCapit = SERVO_DEFAULT_DEG;
  delay(100);

  servoLengan.setPeriodHertz(50);
  int chLengan = servoLengan.attach(SERVO_LENGAN_PIN, SERVO_LENGAN_MIN_US, SERVO_LENGAN_MAX_US);
  servoLengan.writeMicroseconds(defaultUsLengan);
  posLengan = SERVO_DEFAULT_DEG;
  delay(80);
  Serial.printf("[ACTUATOR] Capit(GPIO %d) ret=%d | Lengan(GPIO %d) ret=%d\n",
                SERVO_CAPIT_PIN, chCapit, SERVO_LENGAN_PIN, chLengan);

  // Inisialisasi PWM Motor L298N (ENA & ENB) pada Timer 2 (Ch 4 & 5), bebas bentrok Servo & Buzzer
#if defined(ESP_ARDUINO_VERSION_MAJOR) && (ESP_ARDUINO_VERSION_MAJOR >= 3)
  ledcAttachChannel(ENA_PIN, MOTOR_PWM_FREQ, MOTOR_PWM_RES, MOTOR_CH_A);
  ledcAttachChannel(ENB_PIN, MOTOR_PWM_FREQ, MOTOR_PWM_RES, MOTOR_CH_B);
#else
  ledcSetup(MOTOR_CH_A, MOTOR_PWM_FREQ, MOTOR_PWM_RES);
  ledcAttachPin(ENA_PIN, MOTOR_CH_A);
  ledcSetup(MOTOR_CH_B, MOTOR_PWM_FREQ, MOTOR_PWM_RES);
  ledcAttachPin(ENB_PIN, MOTOR_CH_B);
#endif
  aturPWM(0);
}

void aturPWM(int pwm) {
  int val = constrain(pwm, 0, 255);
#if defined(ESP_ARDUINO_VERSION_MAJOR) && (ESP_ARDUINO_VERSION_MAJOR >= 3)
  ledcWrite(ENA_PIN, val);
  ledcWrite(ENB_PIN, val);
#else
  ledcWrite(MOTOR_CH_A, val);
  ledcWrite(MOTOR_CH_B, val);
#endif
}

void eksekusiMotor() {
  byte cmdMotor;
  int pwmVal;
  unsigned long lastMotorMs;

  portENTER_CRITICAL(&muxKontrol);
  cmdMotor = perintahMotor;
  pwmVal = constrain(kecepatanPWM, 0, 255);
  lastMotorMs = lastPerintahMotorTime;
  portEXIT_CRITICAL(&muxKontrol);

  // Dead-Man Switch Failsafe: Aktif SELALU (baik online maupun offline).
  // Jika tidak ada perintah/heartbeat baru melebihi FAILSAFE_TIMEOUT_MS saat bergerak, hentikan motor otomatis.
  unsigned long nowMs = millis();
  if (cmdMotor != 0 && (long)(nowMs - lastMotorMs) > FAILSAFE_TIMEOUT_MS) {
    portENTER_CRITICAL(&muxKontrol);
    if (perintahMotor != 0 && (long)(millis() - lastPerintahMotorTime) > FAILSAFE_TIMEOUT_MS) {
      perintahMotor = 0;
      cmdMotor = 0;
    } else {
      cmdMotor = perintahMotor;
    }
    portEXIT_CRITICAL(&muxKontrol);

    if (cmdMotor == 0) {
      Serial.printf("[SAFETY] Dead-man timeout (>%dms). Motor otomatis STOP.\n", FAILSAFE_TIMEOUT_MS);
    }
  }

  static byte lastCmd = 255;
  static int currentPwmOut = 0;

  if (cmdMotor == lastCmd && (cmdMotor == 0 || currentPwmOut == pwmVal)) {
    return;
  }

  if (cmdMotor != lastCmd) {
    switch (cmdMotor) {
      case 1: Serial.printf("[MOTOR RUN] MAJU | PWM: %d\n", pwmVal); break;
      case 2: Serial.printf("[MOTOR RUN] MUNDUR | PWM: %d\n", pwmVal); break;
      case 3: Serial.printf("[MOTOR RUN] BELOK KIRI | PWM: %d\n", pwmVal); break;
      case 4: Serial.printf("[MOTOR RUN] BELOK KANAN | PWM: %d\n", pwmVal); break;
      default: Serial.println("[MOTOR RUN] STOP (Berhenti)"); break;
    }
  }

  // Dead-time singkat 250 us saat pindah arah langsung agar H-bridge L298N aman dari lonjakan arus
  if (cmdMotor != lastCmd && lastCmd != 0 && lastCmd != 255 && cmdMotor != 0) {
    aturPWM(0);
    currentPwmOut = 0;
    delayMicroseconds(250);
  }

  // Tabel logika arah H-Bridge L298N: [cmd] -> {IN1, IN2, IN3, IN4}
  static const uint8_t DIR_TABLE[5][4] = {
    {LOW,  LOW,  LOW,  LOW},   // 0: STOP
    {HIGH, LOW,  HIGH, LOW},   // 1: MAJU
    {LOW,  HIGH, LOW,  HIGH},  // 2: MUNDUR
    {HIGH, LOW,  LOW,  HIGH},  // 3: BELOK KIRI
    {LOW,  HIGH, HIGH, LOW}    // 4: BELOK KANAN
  };

  byte idx = (cmdMotor <= 4) ? cmdMotor : 0;
  if (idx == 0) {
    aturPWM(0);
    digitalWrite(IN1_PIN, LOW);
    digitalWrite(IN2_PIN, LOW);
    digitalWrite(IN3_PIN, LOW);
    digitalWrite(IN4_PIN, LOW);
    currentPwmOut = 0;
  } else {
    if (cmdMotor != lastCmd) {
      digitalWrite(IN1_PIN, DIR_TABLE[idx][0]);
      digitalWrite(IN2_PIN, DIR_TABLE[idx][1]);
      digitalWrite(IN3_PIN, DIR_TABLE[idx][2]);
      digitalWrite(IN4_PIN, DIR_TABLE[idx][3]);
    }
    // Soft-start halus 35 PWM / 10ms (~60ms ke 220) untuk cegah hentakan arus mendadak ke servo
    int diffPwm = pwmVal - currentPwmOut;
    if (abs(diffPwm) <= 35) {
      currentPwmOut = pwmVal;
    } else if (diffPwm > 0) {
      currentPwmOut += 35;
    } else {
      currentPwmOut -= 35;
    }
    aturPWM(currentPwmOut);
  }
  lastCmd = cmdMotor;
}

static void gerakkanServoLangkah(Servo& srv, int& posSaatIni, int target, int minUs, int maxUs, const char* nama) {
  if (target == posSaatIni) return;

  int diff = target - posSaatIni;
  // Ramp halus max 2 deg/10ms (~200 deg/s) agar lonjakan arus servo minimal & bebas getar saat motor jalan
  if (diff > 2) {
    posSaatIni += 2;
  } else if (diff < -2) {
    posSaatIni -= 2;
  } else {
    posSaatIni = target;
  }

  int us = map(posSaatIni, 0, 180, minUs, maxUs);
  srv.writeMicroseconds(us);
  if (posSaatIni == target) {
    Serial.printf("[SERVO] %s -> %d deg (%d us)\n", nama, posSaatIni, us);
  }
}

#if SERVO_CAPIT_MODE_360
static void gerakkanServoCapit360(int target, bool forceStop) {
  static unsigned long pulseEndMs = 0;
  static int activeDir = 0;

  if (forceStop) {
    pulseEndMs = 0;
    activeDir = 0;
    servoCapit.writeMicroseconds(SERVO_CAPIT_STOP_US);
    posCapit = target;
    Serial.printf("[SERVO 360] Capit FORCE STOP (%d us)\n", SERVO_CAPIT_STOP_US);
    return;
  }

  int diff = target - posCapit;
  if (diff != 0) {
    int newDir = (diff > 0) ? 1 : -1;
    if (SERVO_CAPIT_REVERSE_360) newDir = -newDir;

    unsigned long durMs = ((unsigned long)abs(diff) * SERVO_CAPIT_360_MS_PER_STEP) / SERVO_STEP_CAPIT_DEG;
    if (durMs < 40) durMs = 40;
    if (durMs > 1200) durMs = 1200;

    unsigned long nowMs = millis();
    if (activeDir == newDir && (long)(pulseEndMs - nowMs) > 0) {
      pulseEndMs += durMs;
    } else {
      pulseEndMs = nowMs + durMs;
    }

    activeDir = newDir;
    int pulseUs = constrain(SERVO_CAPIT_STOP_US + (newDir * SERVO_CAPIT_360_SPEED_OFFSET), SERVO_MIN_US, SERVO_MAX_US);
    posCapit = target;
    servoCapit.writeMicroseconds(pulseUs);
    Serial.printf("[SERVO 360] Capit %s (%d us, %lu ms) -> counter %d deg\n",
                  (diff > 0 ? "TUTUP" : "BUKA"), pulseUs, durMs, posCapit);
  }

  if (activeDir != 0 && (long)(millis() - pulseEndMs) >= 0) {
    activeDir = 0;
    servoCapit.writeMicroseconds(SERVO_CAPIT_STOP_US);
    Serial.printf("[SERVO 360] Capit STOP (%d us) | counter %d deg\n", SERVO_CAPIT_STOP_US, posCapit);
  }
}
#endif

void eksekusiServo() {
  int targetL;
  int targetC;
  bool forceStop360;

  portENTER_CRITICAL(&muxKontrol);
  targetL = targetPosLengan;
  targetC = targetPosCapit;
  forceStop360 = stopCapit360Flag;
  stopCapit360Flag = false;
  resetCapitCounterFlag = false;
  portEXIT_CRITICAL(&muxKontrol);

  targetL = constrain(targetL, SERVO_LENGAN_MIN_DEG, SERVO_LENGAN_MAX_DEG);
  targetC = constrain(targetC, SERVO_CAPIT_MIN_DEG, SERVO_CAPIT_MAX_DEG);

  gerakkanServoLangkah(servoLengan, posLengan, targetL, SERVO_LENGAN_MIN_US, SERVO_LENGAN_MAX_US, "Lengan");
#if SERVO_CAPIT_MODE_360
  gerakkanServoCapit360(targetC, forceStop360);
#else
  (void)forceStop360;
  gerakkanServoLangkah(servoCapit, posCapit, targetC, SERVO_CAPIT_MIN_US, SERVO_CAPIT_MAX_US, "Capit");
#endif
}

void loopKontrol(void* pvParameters) {
  TickType_t xLastWakeTime = xTaskGetTickCount();
  const TickType_t xFrequency = pdMS_TO_TICKS(10);

  for (;;) {
    eksekusiMotor();
    eksekusiServo();
    vTaskDelayUntil(&xLastWakeTime, xFrequency);
  }
}
