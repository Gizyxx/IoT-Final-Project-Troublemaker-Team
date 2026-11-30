void tampilIntro() {
  oled.clearDisplay();
  oled.setTextSize(1);
  oled.setTextColor(SSD1306_WHITE);
  oled.setCursor(28, 0);
  oled.println("TROUBLEMAKER");
  oled.setCursor(16, 20);
  oled.println("GILANG PRATAMA E");
  oled.setCursor(7, 30);
  oled.println("ARDIANSYAH ARIFIN I");
  oled.setCursor(28, 40);
  oled.println("ABDUL RAHMAN");
  oled.display();
  delay(2500);
}

void animasiLoading(const char* nama) {
  if (!stOLED) return;
  oled.clearDisplay();
  oled.setTextSize(1);
  oled.setTextColor(SSD1306_WHITE);
  oled.setCursor(10, 10);
  oled.println("Init Komponen:");
  int len = strlen(nama);
  int xPos = (128 - (len * 6)) / 2;
  oled.setCursor(xPos > 0 ? xPos : 0, 28);
  oled.println(nama);
  oled.drawRect(20, 45, 88, 8, SSD1306_WHITE);
  oled.display();

  for (int i = 0; i <= 84; i += 12) {
    oled.fillRect(22, 47, i, 4, SSD1306_WHITE);
    oled.display();
    delay(35);
  }
}

void tampilErrorPeringatan(const char* nama) {
  snprintf(namaError, sizeof(namaError), "%s", nama);
  Serial.printf("[PERINGATAN] Komponen bermasalah: %s. Robot tetap melanjutkan boot.\n", nama);
  if (stOLED) {
    tampilErrorCepat();
  }
  bunyiError();
  delay(1000);
}

void tampilSistemRealtime() {
  oled.clearDisplay();
  oled.setTextSize(1);
  oled.setTextColor(SSD1306_WHITE);
  oled.setCursor(7, 0);
  oled.print(waktuRTC);
  oled.setCursor(0, 10);
  oled.print("---------------------");

  oled.setCursor(0, 22);
  oled.printf("OBJEK : %.1f C", suhuObjek);
  if (suhuObjek >= TEMP_DANGER_LIMIT) {
    oled.setCursor(86, 22);
    oled.print(hotspotNotified ? "FB:OK" : "PANAS!");
  }

  oled.setCursor(0, 34);
  if (stSD) {
    oled.printf("FILE  : %s", namaFileLog);
  } else {
    oled.print("FILE  : NO SD");
  }

  oled.setCursor(0, 44);
  oled.printf("TIM   : TEAM 18 %s", ntpSynced ? "NTP" : "RTC");

  oled.setCursor(0, 54);
  oled.print("NET   : ");
  if (statusJaringan == 0) oled.print("ONLINE");
  else if (statusJaringan == 2) oled.print("RECONNECT");
  else oled.print("OFFLINE");

  oled.display();
}

void tampilErrorCepat() {
  oled.clearDisplay();
  oled.setTextSize(1);
  oled.setTextColor(SSD1306_WHITE);
  oled.setCursor(19, 0);
  oled.print("!!   ERROR   !!");
  oled.setCursor(0, 10);
  oled.print("---------------------");
  int len = strlen(namaError);
  int xName = (128 - (len * 6)) / 2;
  oled.setCursor(xName > 0 ? xName : 0, 25);
  oled.print(namaError);
  oled.setCursor(1, 40);
  oled.print("SEGERA PERBAIKI & CEK");
  oled.setCursor(25, 50);
  oled.print("ALAT KOMPONEN");
  oled.display();
}

void loopTelemetry(void* pvParameters) {
  unsigned long timerTelemetry = 0;

  for (;;) {
    if (millis() - timerTelemetry >= INTERVAL_DATA) {
      timerTelemetry = millis();

      cekKomponenCepat();
      ambilDataSensor();
      simpanDanKirimData();

      if (stOLED) {
        if (namaError[0] != '\0') {
          tampilErrorCepat();
        } else {
          tampilSistemRealtime();
        }
      }

      if (namaError[0] == '\0') {
        if (stMLX && suhuObjek >= TEMP_DANGER_LIMIT) {
          bunyiNada(2200, 120);
        } else {
          bunyiSimpanData();
        }
      }
    }

    vTaskDelay(pdMS_TO_TICKS(50));
  }
}
