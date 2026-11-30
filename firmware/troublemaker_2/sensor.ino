static byte errRTCCount = 0;
static byte errMLXCount = 0;
static byte errOLEDCount = 0;
static unsigned long lastI2CRecover = 0;

static bool isTahunValid(int tahun) {
  return (tahun >= 2024 && tahun <= 2099);
}

void ambilDataSensor() {
  bool waktuTerisi = false;

  // 1. Prioritaskan waktu yang sudah tersimpan di RTC (tanpa pernah reset ke waktu compile)
  if (rtcHardwareOk && !rtc.lostPower()) {
    DateTime now = rtc.now();
    if (isTahunValid(now.year())) {
      errRTCCount = 0;
      stRTC = true;
      snprintf(waktuRTC, sizeof(waktuRTC), "%04d/%02d/%02d %02d:%02d:%02d",
               now.year(), now.month(), now.day(), now.hour(), now.minute(), now.second());
      waktuTerisi = true;

      // Jika NTP Wi-Fi aktif dan jam RTC melenceng > 10 detik, koreksi pakai waktu Wi-Fi
      if (ntpSynced) {
        time_t netNow = time(nullptr);
        if (netNow >= 1704067200L) {
          struct tm tmInfo;
          localtime_r(&netNow, &tmInfo);
          DateTime netDt(tmInfo.tm_year + 1900, tmInfo.tm_mon + 1, tmInfo.tm_mday,
                         tmInfo.tm_hour, tmInfo.tm_min, tmInfo.tm_sec);
          long diff = (long)netDt.unixtime() - (long)now.unixtime();
          if (diff < 0) diff = -diff;
          if (diff > 10) {
            snprintf(waktuRTC, sizeof(waktuRTC), "%04d/%02d/%02d %02d:%02d:%02d",
                     tmInfo.tm_year + 1900, tmInfo.tm_mon + 1, tmInfo.tm_mday,
                     tmInfo.tm_hour, tmInfo.tm_min, tmInfo.tm_sec);
            rtc.adjust(netDt);
          }
        }
      }
    }
  }

  // 2. Jika RTC kosong / baterai habis / kurang tepat -> ambil langsung dari Wi-Fi NTP
  if (!waktuTerisi) {
    time_t netNow = time(nullptr);
    if (netNow >= 1704067200L) {
      struct tm tmInfo;
      localtime_r(&netNow, &tmInfo);
      ntpSynced = true;
      errRTCCount = 0;
      stRTC = true;
      snprintf(waktuRTC, sizeof(waktuRTC), "%04d/%02d/%02d %02d:%02d:%02d",
               tmInfo.tm_year + 1900, tmInfo.tm_mon + 1, tmInfo.tm_mday,
               tmInfo.tm_hour, tmInfo.tm_min, tmInfo.tm_sec);
      waktuTerisi = true;
    }
  }

  if (!waktuTerisi) {
    if (errRTCCount < 5) errRTCCount++;
    if (errRTCCount >= 3) stRTC = false;
  }

  // Hanya baca Suhu Objek dari MLX90614 (bagian ambient dihapus sesuai kebutuhan)
  float obj = mlx.readObjectTempC();

  if (!isnan(obj) && obj > -40.0 && obj < 380.0) {
    errMLXCount = 0;
    suhuObjek = obj;
    stMLX = true;
  } else {
    if (errMLXCount < 5) errMLXCount++;
    if (errMLXCount >= 3) stMLX = false;
  }
}

void cekKomponenCepat() {
  // Cek OLED I2C dengan toleransi 3x gagal agar glitch sesaat tidak memicu reset bus
  Wire.beginTransmission(0x3C);
  if (Wire.endTransmission() == 0) {
    errOLEDCount = 0;
    stOLED = true;
  } else {
    if (errOLEDCount < 5) errOLEDCount++;
    if (errOLEDCount >= 3) stOLED = false;
  }

  // Penentuan pesan error kritis I2C (MicroSD tidak memblokir OLED)
  portENTER_CRITICAL(&muxData);
  if (!stOLED) {
    snprintf(namaError, sizeof(namaError), "OLED I2C");
  } else if (!stMLX) {
    snprintf(namaError, sizeof(namaError), "MLX90614");
  } else if (!stRTC && !ntpSynced) {
    snprintf(namaError, sizeof(namaError), "RTC / WAKTU");
  } else {
    namaError[0] = '\0';
  }
  portEXIT_CRITICAL(&muxData);

  // Jika I2C error berkelanjutan, pulihkan bus maksimal tiap 5 detik
  if ((!stOLED || !stMLX || (rtcHardwareOk && !stRTC && !ntpSynced)) && (millis() - lastI2CRecover > 5000)) {
    lastI2CRecover = millis();
    Wire.begin(SDA_PIN, SCL_PIN);
    Wire.setClock(100000);
    if (!stMLX) {
      stMLX = mlx.begin();
    }
  }
}
