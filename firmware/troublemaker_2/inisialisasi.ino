bool sinkronkanWaktuNTP(unsigned long timeoutMs) {
  if (WiFi.status() != WL_CONNECTED) return false;

  static bool ntpConfigured = false;
  if (!ntpConfigured) {
    configTime(GMT_OFFSET, 0, NTP_SERVER, "time.nist.gov");
    ntpConfigured = true;
  }

  struct tm timeinfo;
  if (getLocalTime(&timeinfo, timeoutMs) && (timeinfo.tm_year + 1900 >= 2024)) {
    ntpSynced = true;
    snprintf(waktuRTC, sizeof(waktuRTC), "%04d/%02d/%02d %02d:%02d:%02d",
             timeinfo.tm_year + 1900, timeinfo.tm_mon + 1, timeinfo.tm_mday,
             timeinfo.tm_hour, timeinfo.tm_min, timeinfo.tm_sec);

    // Hanya koreksi RTC dari Wi-Fi NTP jika RTC terdeteksi dan waktunya kosong / melenceng > 10 detik
    if (rtcHardwareOk) {
      DateTime cur = rtc.now();
      DateTime netDt(timeinfo.tm_year + 1900, timeinfo.tm_mon + 1, timeinfo.tm_mday,
                     timeinfo.tm_hour, timeinfo.tm_min, timeinfo.tm_sec);
      bool rtcInvalid = rtc.lostPower() || cur.year() < 2024 || cur.year() > 2099;
      long diff = (long)netDt.unixtime() - (long)cur.unixtime();
      if (diff < 0) diff = -diff;

      if (rtcInvalid || diff > 10) {
        rtc.adjust(netDt);
        Serial.println("[RTC] Waktu RTC disinkronkan dari Wi-Fi (NTP).");
      }
    }
    stRTC = true;
    return true;
  }
  return false;
}

void inisialisasiSistemLengkap() {
  pinMode(SD_CS, OUTPUT);
  digitalWrite(SD_CS, HIGH);
  pinMode(SD_MISO, INPUT_PULLUP);

  Wire.begin(SDA_PIN, SCL_PIN);
  // MLX90614 adalah perangkat SMBus yang membutuhkan clock 100 kHz standar.
  Wire.setClock(100000);
  delay(80);

  Serial.println("[INIT] Inisialisasi Layar OLED (0x3C)...");
  if (!oled.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    stOLED = false;
    Serial.println("[ERROR] OLED tidak terdeteksi pada alamat 0x3C! Lanjut tanpa OLED.");
    bunyiError();
  } else {
    stOLED = true;
    Serial.println("[INIT] Layar OLED Berhasil!");
    tampilIntroVideo();
    tampilIntroKeren();
    tampilIntro();
  }

  Serial.println("[INIT] Inisialisasi RTC DS3231...");
  animasiLoading("RTC DS3231");
  if (!rtc.begin()) {
    rtcHardwareOk = false;
    stRTC = false;
    Serial.println("[RTC] DS3231 tidak terdeteksi. Akan menggunakan waktu dari Wi-Fi.");
  } else {
    rtcHardwareOk = true;
    DateTime now = rtc.now();
    if (!rtc.lostPower() && now.year() >= 2024 && now.year() <= 2099) {
      stRTC = true;
      snprintf(waktuRTC, sizeof(waktuRTC), "%04d/%02d/%02d %02d:%02d:%02d",
               now.year(), now.month(), now.day(), now.hour(), now.minute(), now.second());
      Serial.printf("[INIT] RTC DS3231 OK! Waktu tersimpan: %s\n", waktuRTC);
      bunyiInisialisasi();
    } else {
      // JANGAN pakai rtc.adjust(__DATE__, __TIME__) agar tidak kembali ke waktu compile default
      stRTC = false;
      Serial.println("[RTC] Baterai habis / waktu RTC belum valid -> akan ambil waktu dari Wi-Fi.");
    }
  }

  Serial.println("[INIT] Inisialisasi Sensor Suhu MLX90614...");
  animasiLoading("MLX90614");
  if (!mlx.begin()) {
    stMLX = false;
    tampilErrorPeringatan("MLX90614");
  } else {
    stMLX = true;
    Serial.println("[INIT] MLX90614 OK!");
    bunyiInisialisasi();
  }

  Serial.println("[INIT] Inisialisasi MicroSD...");
  if (stOLED) {
    oled.clearDisplay();
    oled.setTextSize(1);
    oled.setTextColor(SSD1306_WHITE);
    oled.setCursor(10, 12);
    oled.println("Init Komponen:");
    oled.setCursor(32, 28);
    oled.println("Micro SD");
    oled.setCursor(18, 46);
    oled.println("Memeriksa kartu...");
    oled.display();
  }

  delay(20);
  SPI.begin(SD_SCK, SD_MISO, SD_MOSI, SD_CS);
  delay(20);

  bool sdOk = SD.begin(SD_CS, SPI, 4000000);
  if (!sdOk) {
    Serial.println("[SD] Percobaan pertama gagal, mencoba 1MHz...");
    SD.end();
    delay(80);
    sdOk = SD.begin(SD_CS, SPI, 1000000);
  }

  if (!sdOk) {
    SD.end();
    stSD = false;
    snprintf(namaFileLog, sizeof(namaFileLog), "/none.csv");
    Serial.println("[SD] MicroSD tidak terdeteksi / dilewati agar boot tetap lancar.");
    if (stOLED) {
      oled.clearDisplay();
      oled.setTextSize(1);
      oled.setTextColor(SSD1306_WHITE);
      oled.setCursor(18, 22);
      oled.println("MicroSD: NO CARD");
      oled.setCursor(14, 38);
      oled.println("Lanjut tanpa SD...");
      oled.display();
      delay(450);
    }
    bunyiError();
  } else {
    stSD = true;
    Serial.println("[INIT] MicroSD Berhasil Dibaca!");
    bunyiInisialisasi();
    buatNamaFileBaru();

    if (stOLED) {
      oled.clearDisplay();
      oled.setTextSize(1);
      oled.setTextColor(SSD1306_WHITE);
      oled.setCursor(22, 20);
      oled.println("MicroSD OK!");
      oled.setCursor(10, 38);
      oled.printf("File: %s", namaFileLog);
      oled.display();
      delay(350);
    }
  }

  Serial.print("[WIFI-NTP] Menghubungkan ke WiFi: ");
  Serial.println(WIFI_SSID);
  if (stOLED) {
    oled.clearDisplay();
    oled.setCursor(0, 15);
    oled.println("Koneksi WiFi...");
    oled.setCursor(0, 30);
    oled.println(WIFI_SSID);
    oled.display();
  }

  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.begin(WIFI_SSID, WIFI_PASS);

  int percobaan = 0;
  while (WiFi.status() != WL_CONNECTED && percobaan < 8) {
    delay(450);
    Serial.print(".");
    percobaan++;
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("[WIFI-NTP] Terhubung! IP Address: ");
    Serial.println(WiFi.localIP());
    if (stOLED) {
      oled.clearDisplay();
      oled.setCursor(0, 18);
      oled.println("WiFi Terhubung!");
      oled.setCursor(0, 34);
      oled.println("Ambil waktu NTP...");
      oled.display();
    }

    if (sinkronkanWaktuNTP(2500)) {
      Serial.printf("[NTP] Waktu berhasil disinkronkan dari Wi-Fi: %s\n", waktuRTC);
      if (stOLED) {
        oled.setCursor(0, 50);
        oled.println("Waktu WiFi OK!");
        oled.display();
      }
      bunyiInisialisasi();
    } else {
      Serial.println("[NTP] Belum dapat respon NTP, dicoba lagi di background.");
    }
  } else {
    Serial.println("[WIFI-NTP] WiFi belum terhubung. TaskJaringan akan melanjutkan di background.");
    if (stOLED) {
      oled.clearDisplay();
      oled.setCursor(0, 20);
      oled.println("WiFi Background...");
      oled.display();
    }
  }
  delay(200);
}

void sinkronisasiWaktuAwal() {
  Serial.println("[WAKTU] Memeriksa kesiapan waktu...");
  if (!ntpSynced && rtcHardwareOk && !rtc.lostPower()) {
    DateTime now = rtc.now();
    if (now.year() >= 2024 && now.year() <= 2099) {
      stRTC = true;
      snprintf(waktuRTC, sizeof(waktuRTC), "%04d/%02d/%02d %02d:%02d:%02d",
               now.year(), now.month(), now.day(), now.hour(), now.minute(), now.second());
    }
  }
  Serial.printf("[WAKTU] Waktu Aktif: %s\n", waktuRTC);

  if (stOLED) {
    oled.clearDisplay();
    oled.setTextSize(1);
    oled.setTextColor(SSD1306_WHITE);
    oled.setCursor(10, 15);
    oled.println("Sistem Siap:");
    oled.setCursor(5, 35);
    oled.println(stRTC ? waktuRTC : "Menunggu Waktu WiFi");
    oled.display();
  }

  bunyiSistemReady();
  delay(350);
}
