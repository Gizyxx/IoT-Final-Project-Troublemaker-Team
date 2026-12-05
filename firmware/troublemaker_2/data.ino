void buatNamaFileBaru() {
  Serial.println("[SD] Mencari nomor berkas log berikutnya...");
  bool ditemukan = false;

  for (int idx = 1; idx <= 9999; idx++) {
    snprintf(namaFileLog, sizeof(namaFileLog), "/log%d.csv", idx);
    if (!SD.exists(namaFileLog)) {
      ditemukan = true;
      break;
    }
  }

  if (!ditemukan) {
    snprintf(namaFileLog, sizeof(namaFileLog), "/log_extra.csv");
  }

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
  static unsigned long lastSdRetryMs = 0;
  static byte confirmHotspotCount = 0;

  char curWaktu[25];
  float curTemp = 0.0f;
  bool curMlxOk = false;
  float batasBahaya = TEMP_DANGER_LIMIT;

  portENTER_CRITICAL(&muxData);
  strncpy(curWaktu, waktuRTC, sizeof(curWaktu) - 1);
  curWaktu[sizeof(curWaktu) - 1] = '\0';
  curTemp = suhuObjek;
  curMlxOk = stMLX;
  batasBahaya = batasSuhuHotspot;
  portEXIT_CRITICAL(&muxData);

  // 1. Auto-recovery MicroSD jika sempat terlepas / gagal saat boot (coba tiap 5 detik)
  if (!stSD && (millis() - lastSdRetryMs >= 5000)) {
    lastSdRetryMs = millis();
    SD.end();
    if (SD.begin(SD_CS, SPI, 4000000)) {
      buatNamaFileBaru();
    }
  }

  // 2. Simpan Data ke MicroSD (Lokal) hanya jika kartu terinisialisasi
  if (stSD && SD.cardType() != CARD_NONE) {
    File f = SD.open(namaFileLog, FILE_APPEND);
    if (f) {
      if (curMlxOk) {
        f.printf("%s,%.2f,%d\n", curWaktu, curTemp, statusJaringan);
      } else {
        f.printf("%s,ERR,%d\n", curWaktu, statusJaringan);
      }
      f.close();
      stSD = true;
    } else {
      Serial.println("[SD LOG ERROR] Gagal menulis ke MicroSD!");
      stSD = false;
    }
  } else {
    stSD = false;
  }

  // 3. Deteksi Hotspot >= batasSuhuHotspot (picu instan pada bacaan valid <250 C; konfirmasi 2x jika >=250 C)
  bool curHotspotSent = false;
  portENTER_CRITICAL(&muxData);
  if (curMlxOk && curTemp >= batasBahaya) {
    if (confirmHotspotCount < 10) confirmHotspotCount++;
    bool validInstant = (curTemp < 250.0f) || (confirmHotspotCount >= 2);
    if (validInstant && !hotspotNotified) {
      if (!needFirebaseHotspot) {
        hotspotTriggerTemp = curTemp;
        strncpy(hotspotTriggerTime, curWaktu, sizeof(hotspotTriggerTime) - 1);
        hotspotTriggerTime[sizeof(hotspotTriggerTime) - 1] = '\0';
      }
      needFirebaseHotspot = true;
    }
  } else {
    confirmHotspotCount = 0;
    if (curMlxOk && hotspotNotified && curTemp <= (batasBahaya - 5.0)) {
      // Histeresis 5 C: jika suhu sudah turun aman, siap kirim ulang bila naik panas lagi saat testing
      hotspotNotified = false;
      needFirebaseHotspot = false;
    }
  }
  curHotspotSent = hotspotNotified;
  portEXIT_CRITICAL(&muxData);

  if (curMlxOk && curTemp >= batasBahaya) {
    Serial.printf("[ALERT] SUHU BAHAYA >= %.1f C (%.2f C | konfirmasi=%u)\n",
                  batasBahaya, curTemp, confirmHotspotCount);
  }

  // 4. Siapkan Payload MQTT (termasuk posisi servo aktual L & C) secara thread-safe
  // Urutan: [0]SuhuObjek,[1]Waktu,[2]FileLog,[3]Jaringan,[4]MLX,[5]RTC,[6]SD,[7]OLED,[8]HotspotSent,[9]PosLengan,[10]PosCapit
  int curTargetL = 0;
  int curTargetC = 0;
  portENTER_CRITICAL(&muxKontrol);
  curTargetL = targetPosLengan;
  curTargetC = targetPosCapit;
  portEXIT_CRITICAL(&muxKontrol);

  if (statusJaringan == 0) {
    portENTER_CRITICAL(&muxData);
    snprintf(payloadMQTTSiap, sizeof(payloadMQTTSiap), "%.2f,%s,%s,%d,%d,%d,%d,%d,%d,%d,%d",
             curTemp, curWaktu, namaFileLog,
             statusJaringan,
             curMlxOk ? 1 : 0,
             stRTC ? 1 : 0,
             stSD ? 1 : 0,
             stOLED ? 1 : 0,
             curHotspotSent ? 1 : 0,
             curTargetL,
             curTargetC);
    dataSiapKirimMQTT = true;
    portEXIT_CRITICAL(&muxData);
  }
}
