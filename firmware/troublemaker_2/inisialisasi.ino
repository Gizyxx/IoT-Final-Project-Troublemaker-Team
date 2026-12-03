static void bangunFirebaseUrl(const char* rawTeam) {
  char clean[18] = "";
  int j = 0;
  if (rawTeam != nullptr) {
    for (int i = 0; rawTeam[i] != '\0' && j < (int)sizeof(clean) - 1; i++) {
      char c = rawTeam[i];
      if (isalnum((unsigned char)c) || c == '_' || c == '-') {
        clean[j++] = (char)tolower((unsigned char)c);
      }
    }
  }
  clean[j] = '\0';

  if (clean[0] == '\0') {
    snprintf(teamIdAktif, sizeof(teamIdAktif), "%s", DEFAULT_TEAM_ID);
  } else {
    bool allDigits = true;
    for (int i = 0; clean[i] != '\0'; i++) {
      if (!isdigit((unsigned char)clean[i])) {
        allDigits = false;
        break;
      }
    }
    if (allDigits) {
      int num = atoi(clean);
      snprintf(teamIdAktif, sizeof(teamIdAktif), "team%02d", num);
    } else {
      snprintf(teamIdAktif, sizeof(teamIdAktif), "%s", clean);
    }
  }

  snprintf(firebaseUrl, sizeof(firebaseUrl), "%s%s.json", FIREBASE_BASE_URL, teamIdAktif);
}

static void muatKonfigurasiTeam(bool& forcePortalOut) {
  Preferences prefs;
  prefs.begin("garuda", true);
  String savedTeam = prefs.getString("team_id", DEFAULT_TEAM_ID);
  forcePortalOut = prefs.getBool("force_portal", false);
  prefs.end();

  bangunFirebaseUrl(savedTeam.c_str());

  if (forcePortalOut) {
    Preferences prefsW;
    prefsW.begin("garuda", false);
    prefsW.putBool("force_portal", false);
    prefsW.end();
  }
}

static void simpanKonfigurasiTeam(const char* rawTeam) {
  char prevTeam[20];
  snprintf(prevTeam, sizeof(prevTeam), "%s", teamIdAktif);
  bangunFirebaseUrl(rawTeam);

  if (strcmp(prevTeam, teamIdAktif) != 0) {
    Preferences prefs;
    prefs.begin("garuda", false);
    prefs.putString("team_id", teamIdAktif);
    prefs.end();
    Serial.printf("[CONFIG] Nomor urut main disimpan: %s\n", teamIdAktif);
  }
  Serial.printf("[FIREBASE] Target URL: %s\n", firebaseUrl);
}

void picuPortalWiFi() {
  portENTER_CRITICAL(&muxKontrol);
  perintahMotor = 0;
  portEXIT_CRITICAL(&muxKontrol);
  setupPinMotorAman();

  Preferences prefs;
  prefs.begin("garuda", false);
  prefs.putBool("force_portal", true);
  prefs.end();

  if (stOLED) {
    oled.clearDisplay();
    oled.setTextSize(1);
    oled.setTextColor(SSD1306_WHITE);
    oled.setCursor(10, 16);
    oled.println("BUKA WIFI MANAGER");
    oled.setCursor(10, 34);
    oled.println("Restart ke Portal...");
    oled.display();
  }
  delay(400);
  ESP.restart();
}

void cekTombolResetWiFi() {
  static unsigned long pressedSince = 0;
  if (digitalRead(BOOT_BTN_PIN) == LOW) {
    if (pressedSince == 0) {
      pressedSince = millis();
    } else if (millis() - pressedSince >= 2500) {
      Serial.println("[WIFI-MGR] Tombol BOOT ditahan >2.5s -> Membuka Portal WiFiManager...");
      picuPortalWiFi();
    }
  } else {
    pressedSince = 0;
  }
}

static void onWiFiPortalAP(WiFiManager* myWiFiManager) {
  Serial.printf("[WIFI-MGR] Portal Aktif! AP: %s | IP: %s\n",
                myWiFiManager->getConfigPortalSSID().c_str(),
                WiFi.softAPIP().toString().c_str());
  if (stOLED) {
    oled.clearDisplay();
    oled.setTextSize(1);
    oled.setTextColor(SSD1306_WHITE);
    oled.setCursor(0, 4);
    oled.println("WIFI SETUP PORTAL");
    oled.println("---------------------");
    oled.print("AP : ");
    oled.println(myWiFiManager->getConfigPortalSSID());
    oled.print("IP : ");
    oled.println(WiFi.softAPIP());
    oled.println("Set WiFi & Team No.");
    oled.display();
  }
}

bool sinkronkanWaktuNTP(unsigned long timeoutMs) {
  if (WiFi.status() != WL_CONNECTED) return false;

  static bool ntpConfigured = false;
  if (!ntpConfigured) {
    configTime(GMT_OFFSET, 0, NTP_SERVER, "time.nist.gov");
    ntpConfigured = true;
  }

  // Hanya baca waktu jaringan (SNTP). Penulisan ke hardware RTC dilakukan Core 1 agar I2C bebas bentrok.
  struct tm timeinfo;
  if (getLocalTime(&timeinfo, timeoutMs) && (timeinfo.tm_year + 1900 >= 2024)) {
    ntpSynced = true;
    if (!rtcHardwareOk || !stRTC) {
      portENTER_CRITICAL(&muxData);
      snprintf(waktuRTC, sizeof(waktuRTC), "%04d/%02d/%02d %02d:%02d:%02d",
               timeinfo.tm_year + 1900, timeinfo.tm_mon + 1, timeinfo.tm_mday,
               timeinfo.tm_hour, timeinfo.tm_min, timeinfo.tm_sec);
      portEXIT_CRITICAL(&muxData);
    }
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
  } else {
    stSD = true;
    Serial.println("[INIT] MicroSD Berhasil Dibaca!");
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

  Serial.println("[WIFI-MGR] Memulai WiFiManager (AutoConnect)...");
  pinMode(BOOT_BTN_PIN, INPUT_PULLUP);
  bool forcePortal = false;
  muatKonfigurasiTeam(forcePortal);

  if (!forcePortal && digitalRead(BOOT_BTN_PIN) == LOW) {
    delay(600);
    if (digitalRead(BOOT_BTN_PIN) == LOW) {
      forcePortal = true;
      Serial.println("[WIFI-MGR] Tombol BOOT ditekan saat startup -> Force Portal!");
    }
  }

  if (stOLED) {
    oled.clearDisplay();
    oled.setCursor(0, 12);
    oled.println(forcePortal ? "Membuka Portal..." : "Koneksi WiFi...");
    oled.setCursor(0, 28);
    oled.printf("Tim: %s", teamIdAktif);
    oled.setCursor(0, 44);
    oled.println("Tahan BOOT -> Portal");
    oled.display();
  }

  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.setAutoReconnect(false);

  {
    WiFiManager wm;
    wm.setDebugOutput(false);
    wm.setConnectTimeout(10);
    wm.setConfigPortalTimeout(120);
    wm.setAPCallback(onWiFiPortalAP);

    WiFiManagerParameter customTeamId("team_id", "Nomor Urut Main (cth: team14)", teamIdAktif, 16);
    wm.addParameter(&customTeamId);

    bool wifiOk = false;
    if (forcePortal) {
      wifiOk = wm.startConfigPortal(WIFI_AP_PORTAL_NAME);
    } else {
      wifiOk = wm.autoConnect(WIFI_AP_PORTAL_NAME);
    }

    simpanKonfigurasiTeam(customTeamId.getValue());

    if (!wifiOk && WiFi.status() != WL_CONNECTED) {
      WiFi.mode(WIFI_STA);
      WiFi.begin();
    }
  }

  WiFi.softAPdisconnect(true);
  WiFi.enableAP(false);
  WiFi.setAutoReconnect(false);
  WiFi.setSleep(false);
  esp_wifi_set_ps(WIFI_PS_NONE);
  WiFi.setTxPower(WIFI_POWER_17dBm);

  if (WiFi.status() == WL_CONNECTED) {
    savedWifiSsid = WiFi.SSID();
    savedWifiPass = WiFi.psk();
    Serial.printf("[WIFI-MGR] Terhubung ke '%s' | IP: %s\n",
                  WiFi.SSID().c_str(), WiFi.localIP().toString().c_str());
    if (stOLED) {
      oled.clearDisplay();
      oled.setCursor(0, 10);
      oled.println("WiFi Terhubung!");
      oled.setCursor(0, 24);
      oled.println(WiFi.SSID());
      oled.setCursor(0, 38);
      oled.println("Ambil waktu NTP...");
      oled.display();
    }

    if (sinkronkanWaktuNTP(2500)) {
      Serial.printf("[NTP] Waktu Wi-Fi OK: %s\n", waktuRTC);
      if (stOLED) {
        oled.setCursor(0, 52);
        oled.println("Waktu WiFi OK!");
        oled.display();
      }
    } else {
      Serial.println("[NTP] Belum dapat respon NTP, dicoba lagi di background.");
    }
  } else {
    Serial.println("[WIFI-MGR] WiFi belum terhubung. TaskJaringan akan melanjutkan di background.");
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

  delay(350);
}
