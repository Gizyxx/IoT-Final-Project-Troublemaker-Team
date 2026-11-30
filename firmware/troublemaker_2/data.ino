void buatNamaFileBaru() {
  Serial.println("[SD] Memindai berkas log di direktori root...");
  int maxNomor = 0;

  File root = SD.open("/");
  if (root) {
    int scanGuard = 0;
    File file = root.openNextFile();
    while (file && scanGuard < 500) {
      scanGuard++;
      String fn = file.name();
      file.close();
      int idx = fn.indexOf("log");
      if (idx < 0) idx = fn.indexOf("LOG");
      if (idx >= 0) {
        int dot = fn.lastIndexOf('.');
        if (dot > idx + 3) {
          int n = fn.substring(idx + 3, dot).toInt();
          if (n > maxNomor) maxNomor = n;
        }
      }
      file = root.openNextFile();
    }
    root.close();
  }

  snprintf(namaFileLog, sizeof(namaFileLog), "/log%d.csv", maxNomor + 1);
  File f = SD.open(namaFileLog, FILE_WRITE);
  if (f) {
    f.println("Waktu,Suhu Objek,Status");
    f.close();
    stSD = true;
    Serial.printf("[SD] File log baru berhasil dibuat: %s\n", namaFileLog);
  } else {
    stSD = false;
    snprintf(namaFileLog, sizeof(namaFileLog), "/none.csv");
    Serial.printf("[SD ERROR] Gagal membuat header file log: %s\n", namaFileLog);
  }
}

void simpanDanKirimData() {
  // 1. Simpan Data ke MicroSD (Lokal) hanya jika kartu terinisialisasi
  if (stSD && SD.cardType() != CARD_NONE) {
    File f = SD.open(namaFileLog, FILE_APPEND);
    if (f) {
      f.printf("%s,%.2f,%d\n", waktuRTC, suhuObjek, statusJaringan);
      f.close();
      stSD = true;
    } else {
      Serial.println("[SD LOG ERROR] Gagal menulis ke MicroSD!");
      stSD = false;
    }
  } else {
    stSD = false;
  }

  // 2. Deteksi Hotspot >= batasSuhuHotspot (default 50.0 C, sinkron dengan menu Konfigurasi Web)
  float batasBahaya = batasSuhuHotspot;
  if (stMLX && suhuObjek >= batasBahaya) {
    Serial.printf("[ALERT] SUHU BAHAYA >= %.1f C (%.2f C)!\n", batasBahaya, suhuObjek);
    if (!hotspotNotified) {
      needFirebaseHotspot = true;
    }
  } else if (stMLX && hotspotNotified && suhuObjek <= (batasBahaya - 5.0)) {
    // Histeresis 5 C: jika suhu sudah turun aman, siap kirim ulang bila naik panas lagi saat testing
    hotspotNotified = false;
  }

  // 3. Siapkan Payload MQTT (tanpa suhuRuang) secara thread-safe
  // Urutan: [0]SuhuObjek,[1]Waktu,[2]FileLog,[3]Jaringan,[4]MLX,[5]RTC,[6]SD,[7]OLED,[8]HotspotSent
  if (statusJaringan == 0) {
    portENTER_CRITICAL(&muxData);
    snprintf(payloadMQTTSiap, sizeof(payloadMQTTSiap), "%.2f,%s,%s,%d,%d,%d,%d,%d,%d",
             suhuObjek, waktuRTC, namaFileLog,
             statusJaringan,
             stMLX ? 1 : 0,
             stRTC ? 1 : 0,
             stSD ? 1 : 0,
             stOLED ? 1 : 0,
             hotspotNotified ? 1 : 0);
    dataSiapKirimMQTT = true;
    portEXIT_CRITICAL(&muxData);
  }
}
