static volatile bool buzzerAktif = false;
static unsigned long buzzerStopTime = 0;

void setupBuzzer() {
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

#if defined(ESP_ARDUINO_VERSION_MAJOR) && (ESP_ARDUINO_VERSION_MAJOR >= 3)
  ledcAttachChannel(BUZZER_PIN, 2000, 8, BUZZER_CH);
  ledcWriteTone(BUZZER_PIN, 0);
#else
  ledcSetup(BUZZER_CH, 2000, 8);
  ledcAttachPin(BUZZER_PIN, BUZZER_CH);
  ledcWriteTone(BUZZER_CH, 0);
#endif
}

void bunyiNada(int freq, unsigned long durasiMs) {
#if defined(ESP_ARDUINO_VERSION_MAJOR) && (ESP_ARDUINO_VERSION_MAJOR >= 3)
  ledcWriteTone(BUZZER_PIN, freq);
#else
  ledcWriteTone(BUZZER_CH, freq);
#endif
  if (durasiMs > 0) {
    buzzerStopTime = millis() + durasiMs;
    buzzerAktif = true;
  } else {
    buzzerAktif = false;
  }
}

void bunyiMati() {
#if defined(ESP_ARDUINO_VERSION_MAJOR) && (ESP_ARDUINO_VERSION_MAJOR >= 3)
  ledcWriteTone(BUZZER_PIN, 0);
#else
  ledcWriteTone(BUZZER_CH, 0);
#endif
  buzzerAktif = false;
}

void updateBuzzerNonBlocking() {
  if (buzzerAktif && (long)(millis() - buzzerStopTime) >= 0) {
    bunyiMati();
  }
}

void bunyiInisialisasi() {
  bunyiNada(2000, 0);
  delay(80);
  bunyiMati();
}

void bunyiError() {
  bunyiNada(1500, 0);
  delay(80);
  bunyiMati();
  delay(60);
  bunyiNada(1500, 0);
  delay(80);
  bunyiMati();
}

void bunyiSistemReady() {
  bunyiNada(1000, 0);
  delay(90);
  bunyiNada(1500, 0);
  delay(220);
  bunyiMati();
}

void bunyiBeep() {
  bunyiNada(1500, 30);
}

void bunyiSimpanData() {
  bunyiNada(1200, 35);
}
