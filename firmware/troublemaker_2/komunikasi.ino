void mqttCallback(char* topic, byte* payload, unsigned int length) {
  char pesan[64];
  unsigned int copyLen = (length < sizeof(pesan) - 1) ? length : (sizeof(pesan) - 1);
  memcpy(pesan, payload, copyLen);
  pesan[copyLen] = '\0';

  // Trim spasi di depan/belakang
  char* start = pesan;
  while (*start == ' ' || *start == '\r' || *start == '\n' || *start == '\t') start++;
  char* end = start + strlen(start);
  while (end > start && (end[-1] == ' ' || end[-1] == '\r' || end[-1] == '\n' || end[-1] == '\t')) {
    *--end = '\0';
  }

  // Ubah ke huruf besar
  for (char* p = start; *p; p++) {
    *p = toupper((unsigned char)*p);
  }

  if (strcmp(topic, "troublemaker/robot/kendali") == 0) {
    static char lastLoggedCmd[32] = "";
    bool logPerintah = (strcmp(start, lastLoggedCmd) != 0);
    if (logPerintah) {
      strncpy(lastLoggedCmd, start, sizeof(lastLoggedCmd) - 1);
      lastLoggedCmd[sizeof(lastLoggedCmd) - 1] = '\0';
      Serial.printf("[MQTT RX] Kendali: %s\n", start);
    }

    unsigned long nowMs = millis();

    if (strcmp(start, "STOP") == 0 || strcmp(start, "0") == 0) {
      portENTER_CRITICAL(&muxKontrol);
      perintahMotor = 0;
      portEXIT_CRITICAL(&muxKontrol);
    } else if (strcmp(start, "MAJU") == 0 || strcmp(start, "1") == 0) {
      portENTER_CRITICAL(&muxKontrol);
      perintahMotor = 1;
      lastPerintahMotorTime = nowMs;
      portEXIT_CRITICAL(&muxKontrol);
    } else if (strcmp(start, "MUNDUR") == 0 || strcmp(start, "2") == 0) {
      portENTER_CRITICAL(&muxKontrol);
      perintahMotor = 2;
      lastPerintahMotorTime = nowMs;
      portEXIT_CRITICAL(&muxKontrol);
    } else if (strcmp(start, "KIRI") == 0 || strcmp(start, "3") == 0) {
      portENTER_CRITICAL(&muxKontrol);
      perintahMotor = 3;
      lastPerintahMotorTime = nowMs;
      portEXIT_CRITICAL(&muxKontrol);
    } else if (strcmp(start, "KANAN") == 0 || strcmp(start, "4") == 0) {
      portENTER_CRITICAL(&muxKontrol);
      perintahMotor = 4;
      lastPerintahMotorTime = nowMs;
      portEXIT_CRITICAL(&muxKontrol);
    } else if (start[0] == 'L' && start[1] == ':') {
      int deg = constrain(atoi(start + 2), SERVO_LENGAN_MIN_DEG, SERVO_LENGAN_MAX_DEG);
      portENTER_CRITICAL(&muxKontrol);
      targetPosLengan = deg;
      lastPerintahServoTime = nowMs;
      portEXIT_CRITICAL(&muxKontrol);
    } else if (start[0] == 'C' && start[1] == ':') {
      int deg = constrain(atoi(start + 2), SERVO_CAPIT_MIN_DEG, SERVO_CAPIT_MAX_DEG);
      portENTER_CRITICAL(&muxKontrol);
      targetPosCapit = deg;
      lastPerintahServoTime = nowMs;
      portEXIT_CRITICAL(&muxKontrol);
    } else if (strcmp(start, "SERVO_RESET") == 0) {
      portENTER_CRITICAL(&muxKontrol);
      perintahServo = 0;
      targetPosLengan = SERVO_DEFAULT_DEG;
      targetPosCapit = SERVO_DEFAULT_DEG;
      lastPerintahServoTime = nowMs;
      portEXIT_CRITICAL(&muxKontrol);
    } else if (strcmp(start, "CAPIT_STOP") == 0) {
      portENTER_CRITICAL(&muxKontrol);
      perintahServo = 0;
      stopCapit360Flag = true;
      portEXIT_CRITICAL(&muxKontrol);
    } else if (strcmp(start, "CAPIT_NAIK") == 0) {
      portENTER_CRITICAL(&muxKontrol);
      perintahServo = 1;
      targetPosLengan = constrain(targetPosLengan + SERVO_STEP_LENGAN_DEG, SERVO_LENGAN_MIN_DEG, SERVO_LENGAN_MAX_DEG);
      lastPerintahServoTime = nowMs;
      portEXIT_CRITICAL(&muxKontrol);
    } else if (strcmp(start, "CAPIT_TURUN") == 0) {
      portENTER_CRITICAL(&muxKontrol);
      perintahServo = 2;
      targetPosLengan = constrain(targetPosLengan - SERVO_STEP_LENGAN_DEG, SERVO_LENGAN_MIN_DEG, SERVO_LENGAN_MAX_DEG);
      lastPerintahServoTime = nowMs;
      portEXIT_CRITICAL(&muxKontrol);
    } else if (strcmp(start, "CAPIT_BUKA") == 0) {
      portENTER_CRITICAL(&muxKontrol);
      perintahServo = 3;
      targetPosCapit = constrain(targetPosCapit - SERVO_STEP_CAPIT_DEG, SERVO_CAPIT_MIN_DEG, SERVO_CAPIT_MAX_DEG);
      lastPerintahServoTime = nowMs;
      portEXIT_CRITICAL(&muxKontrol);
    } else if (strcmp(start, "CAPIT_TUTUP") == 0) {
      portENTER_CRITICAL(&muxKontrol);
      perintahServo = 4;
      targetPosCapit = constrain(targetPosCapit + SERVO_STEP_CAPIT_DEG, SERVO_CAPIT_MIN_DEG, SERVO_CAPIT_MAX_DEG);
      lastPerintahServoTime = nowMs;
      portEXIT_CRITICAL(&muxKontrol);
    } else {
      Serial.printf("  -> [PERINGATAN] Perintah kendali tidak dikenal: %s\n", start);
    }
  } else if (strcmp(topic, "troublemaker/robot/speed") == 0) {
    int spd = constrain(atoi(start), 0, 255);
    portENTER_CRITICAL(&muxKontrol);
    kecepatanPWM = spd;
    portEXIT_CRITICAL(&muxKontrol);
    Serial.printf("  -> [KECEPATAN] PWM Diatur ke: %d / 255\n", spd);
  } else if (strcmp(topic, "troublemaker/robot/config") == 0) {
    float newLimit = atof(start);
    if (newLimit >= 25.0 && newLimit <= 200.0) {
      portENTER_CRITICAL(&muxData);
      batasSuhuHotspot = newLimit;
      hotspotNotified = false;
      needFirebaseHotspot = false;
      float curTemp = suhuObjek;
      portEXIT_CRITICAL(&muxData);
      Serial.printf("  -> [CONFIG] Batas Suhu Hotspot diubah ke: %.1f C (suhu saat ini: %.2f C)\n", newLimit, curTemp);
    } else {
      Serial.printf("  -> [CONFIG] Nilai batas suhu ditolak (harus 25.0-200.0 C): %s\n", start);
    }
  }
}

static volatile byte fbConsecutiveFail = 0;

static bool eksekusiPatchFirebase(float triggerTemp, float curLimit, const char* triggerTime, const char* targetUrl) {
  Serial.printf("[FIREBASE] Mengirim PATCH ke %s (Suhu=%.2f C >= %.1f C | FreeHeap=%u | MaxAlloc=%u)...\n",
                targetUrl, triggerTemp, curLimit, (unsigned int)ESP.getFreeHeap(), (unsigned int)ESP.getMaxAllocHeap());

  WiFiClientSecure fbClient;
  fbClient.setInsecure();
  fbClient.setHandshakeTimeout(8);

  HTTPClient http;
  http.setReuse(false);
  http.setTimeout(8000);
  if (!http.begin(fbClient, targetUrl)) {
    Serial.println("[FIREBASE] Gagal inisialisasi koneksi HTTPS.");
    fbClient.stop();
    if (fbConsecutiveFail < 200) fbConsecutiveFail++;
    portENTER_CRITICAL(&muxData);
    snprintf(fbStatusMsgSiap, sizeof(fbStatusMsgSiap), "ERR,-1,%.2f,%s", triggerTemp, triggerTime);
    adaStatusFirebaseMQTT = true;
    portEXIT_CRITICAL(&muxData);
    return false;
  }

  http.addHeader("Content-Type", "application/json");
  int httpResponseCode = http.PATCH("{\"hotspot\":true}");
  bool sukses = (httpResponseCode >= 200 && httpResponseCode < 300);

  if (sukses) {
    Serial.printf("[FIREBASE] HTTP Response: %d | Hotspot berhasil dikirim!\n", httpResponseCode);
    Serial.println(http.getString());
    fbConsecutiveFail = 0;
    portENTER_CRITICAL(&muxData);
    hotspotNotified = true;
    needFirebaseHotspot = false;
    snprintf(fbStatusMsgSiap, sizeof(fbStatusMsgSiap), "OK,%d,%.2f,%s", httpResponseCode, triggerTemp, triggerTime);
    adaStatusFirebaseMQTT = true;
    portEXIT_CRITICAL(&muxData);
  } else {
    Serial.printf("[FIREBASE] Gagal mengirim data: %d (%s)\n",
                  httpResponseCode, http.errorToString(httpResponseCode).c_str());
    if (fbConsecutiveFail < 200) fbConsecutiveFail++;
    portENTER_CRITICAL(&muxData);
    snprintf(fbStatusMsgSiap, sizeof(fbStatusMsgSiap), "ERR,%d,%.2f,%s", httpResponseCode, triggerTemp, triggerTime);
    adaStatusFirebaseMQTT = true;
    portEXIT_CRITICAL(&muxData);
  }

  http.end();
  fbClient.stop();
  return sukses;
}

static void taskKirimFirebase(void* pvParameters) {
  (void)pvParameters;

  float triggerTemp = 0.0f;
  float curLimit = TEMP_DANGER_LIMIT;
  bool perluKirim = false;
  char triggerTime[25];
  char targetUrl[140];

  portENTER_CRITICAL(&muxData);
  triggerTemp = (hotspotTriggerTemp > 0.0f) ? hotspotTriggerTemp : suhuObjek;
  curLimit = batasSuhuHotspot;
  perluKirim = (needFirebaseHotspot && !hotspotNotified);
  strncpy(triggerTime, hotspotTriggerTime, sizeof(triggerTime) - 1);
  triggerTime[sizeof(triggerTime) - 1] = '\0';
  strncpy(targetUrl, firebaseUrl, sizeof(targetUrl) - 1);
  targetUrl[sizeof(targetUrl) - 1] = '\0';
  portEXIT_CRITICAL(&muxData);

  if (perluKirim && WiFi.status() == WL_CONNECTED) {
    eksekusiPatchFirebase(triggerTemp, curLimit, triggerTime, targetUrl);
  }

  portENTER_CRITICAL(&muxData);
  firebaseSedangKirim = false;
  portEXIT_CRITICAL(&muxData);
  vTaskDelete(NULL);
}

void kirimDataHotspot() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("[FIREBASE] WiFi tidak terhubung!");
    return;
  }

  float triggerTemp = 0.0f;
  float curLimit = TEMP_DANGER_LIMIT;
  bool perluKirim = false;
  char triggerTime[25];
  char targetUrl[140];

  portENTER_CRITICAL(&muxData);
  if (firebaseSedangKirim) {
    portEXIT_CRITICAL(&muxData);
    return;
  }
  firebaseSedangKirim = true;
  triggerTemp = (hotspotTriggerTemp > 0.0f) ? hotspotTriggerTemp : suhuObjek;
  curLimit = batasSuhuHotspot;
  perluKirim = (needFirebaseHotspot && !hotspotNotified);
  strncpy(triggerTime, hotspotTriggerTime, sizeof(triggerTime) - 1);
  triggerTime[sizeof(triggerTime) - 1] = '\0';
  strncpy(targetUrl, firebaseUrl, sizeof(targetUrl) - 1);
  targetUrl[sizeof(targetUrl) - 1] = '\0';
  portEXIT_CRITICAL(&muxData);

  if (!perluKirim) {
    portENTER_CRITICAL(&muxData);
    firebaseSedangKirim = false;
    portEXIT_CRITICAL(&muxData);
    return;
  }

  // Jika contiguous DRAM tidak cukup untuk 2 TLS bersamaan ATAU percobaan sebelumnya gagal,
  // bebaskan sementara socket TLS MQTT agar Firebase PATCH mendapat 100% RAM TLS & pasti HTTP 200.
  uint32_t maxAlloc = ESP.getMaxAllocHeap();
  if (maxAlloc < 48000 || fbConsecutiveFail >= 1) {
    Serial.printf("[FIREBASE] Mode Heap-Safe Aktif (MaxAlloc=%u, Fail=%u): jeda MQTT sesaat...\n",
                  (unsigned int)maxAlloc, fbConsecutiveFail);
    if (mqtt.connected()) mqtt.disconnect();
    espClient.stop();
    statusJaringan = 2;
    vTaskDelay(pdMS_TO_TICKS(40));

    eksekusiPatchFirebase(triggerTemp, curLimit, triggerTime, targetUrl);

    portENTER_CRITICAL(&muxData);
    firebaseSedangKirim = false;
    portEXIT_CRITICAL(&muxData);
    return;
  }

  BaseType_t res = xTaskCreatePinnedToCore(taskKirimFirebase, "TaskFB", 12288, NULL, 2, NULL, 0);
  if (res != pdPASS) {
    Serial.println("[FIREBASE] Gagal membuat task async -> fallback kirim sinkron...");
    if (mqtt.connected()) mqtt.disconnect();
    espClient.stop();
    statusJaringan = 2;
    vTaskDelay(pdMS_TO_TICKS(40));
    eksekusiPatchFirebase(triggerTemp, curLimit, triggerTime, targetUrl);
    portENTER_CRITICAL(&muxData);
    firebaseSedangKirim = false;
    portEXIT_CRITICAL(&muxData);
  }
}

void loopKomunikasi(void* pvParameters) {
  espClient.setInsecure();
  espClient.setHandshakeTimeout(4);
  mqtt.setServer(MQTT_BROKER, MQTT_PORT);
  mqtt.setCallback(mqttCallback);
  mqtt.setBufferSize(1024);
  mqtt.setKeepAlive(10);
  mqtt.setSocketTimeout(2);

  String dynamicClientId = String(MQTT_CLIENTID) + "_" + String((uint32_t)ESP.getEfuseMac(), HEX);
  unsigned long lastWifiCheck = 0;
  unsigned long lastMqttCheck = 0;
  unsigned long lastNtpCheck = 0;
  unsigned long lastFirebaseHotspotMs = 0;
  unsigned long wifiLostSinceMs = 0;
  bool wifiWasOnline = (WiFi.status() == WL_CONNECTED);

  for (;;) {
    // 1. Cek Koneksi WiFi (reconnect tunggal cepat 1s + periodik 3.5s tanpa tabrakan AutoReconnect)
    if (WiFi.status() != WL_CONNECTED) {
      statusJaringan = (statusJaringan == -1) ? -1 : 2;
      if (wifiWasOnline) {
        wifiWasOnline = false;
        wifiLostSinceMs = millis();
        lastWifiCheck = 0;
        Serial.println("[WIFI] Koneksi terputus! Memulai reconnect cepat...");
      }
      unsigned long nowMs = millis();
      if ((lastWifiCheck == 0 && (nowMs - wifiLostSinceMs >= 1000)) ||
          (lastWifiCheck != 0 && (nowMs - lastWifiCheck >= 3500))) {
        lastWifiCheck = nowMs;
        Serial.println("[WIFI] Reconnecting ke WiFi tersimpan...");
        if (savedWifiSsid.length() > 0) {
          WiFi.begin(savedWifiSsid.c_str(), savedWifiPass.c_str());
        } else {
          WiFi.begin();
        }
      }
    } else {
      if (!wifiWasOnline) {
        wifiWasOnline = true;
        if (savedWifiSsid.length() == 0 && WiFi.SSID().length() > 0) {
          savedWifiSsid = WiFi.SSID();
          savedWifiPass = WiFi.psk();
        }
        WiFi.setSleep(false);
        esp_wifi_set_ps(WIFI_PS_NONE);
        WiFi.setTxPower(WIFI_POWER_17dBm);
        lastMqttCheck = 0;
        Serial.printf("[WIFI] Tersambung! IP: %s | RSSI: %d dBm\n",
                      WiFi.localIP().toString().c_str(), WiFi.RSSI());
      }
      // Sinkronkan NTP Wi-Fi di background jika belum sinkron
      if (!ntpSynced && (millis() - lastNtpCheck > 8000)) {
        lastNtpCheck = millis();
        sinkronkanWaktuNTP(80);
      }

      // Kirim alert Firebase non-blocking HANYA jika needFirebaseHotspot aktif dan belum terkirim
      bool perluKirimFB = false;
      portENTER_CRITICAL(&muxData);
      perluKirimFB = (needFirebaseHotspot && !hotspotNotified && !firebaseSedangKirim);
      portEXIT_CRITICAL(&muxData);

      if (perluKirimFB && (lastFirebaseHotspotMs == 0 || (millis() - lastFirebaseHotspotMs >= INTERVAL_FIREBASE_HOTSPOT_MS))) {
        lastFirebaseHotspotMs = millis();
        kirimDataHotspot();
        if (!mqtt.connected()) {
          lastMqttCheck = 0;  // Reconnect MQTT langsung tanpa jeda 3s setelah Mode Heap-Safe Firebase
        }
      }

      // 2. Cek Koneksi MQTT
      if (!mqtt.connected()) {
        statusJaringan = 2;
        if (millis() - lastMqttCheck > 3000) {
          Serial.printf("[MQTT] Menghubungkan ke Broker %s:%d (%s)...\n",
                        MQTT_BROKER, MQTT_PORT, dynamicClientId.c_str());
          if (mqtt.connect(dynamicClientId.c_str(), MQTT_USER, MQTT_PASS)) {
            statusJaringan = 0;
            Serial.println("[MQTT] Berhasil Terhubung! (Status ONLINE)");
            mqtt.subscribe("troublemaker/robot/kendali");
            mqtt.subscribe("troublemaker/robot/speed");
            mqtt.subscribe("troublemaker/robot/config");
            Serial.println("[MQTT] Subscribed to topic kendali, speed & config.");
          } else {
            Serial.printf("[MQTT] Gagal terhubung, rc=%d.\n", mqtt.state());
          }
          lastMqttCheck = millis();
        }
      } else {
        statusJaringan = 0;
      }
    }

    // 3. Thread-Safe: Core 0 menguras antrian pesan masuk secepat mungkin agar servo & motor bebas lag
    if (mqtt.connected()) {
      for (int i = 0; i < 6; i++) {
        mqtt.loop();
      }

      char localPayload[160];
      bool perluKirim = false;
      char localFbStatus[96];
      bool perluKirimFbStatus = false;

      portENTER_CRITICAL(&muxData);
      if (dataSiapKirimMQTT) {
        strncpy(localPayload, payloadMQTTSiap, sizeof(localPayload) - 1);
        localPayload[sizeof(localPayload) - 1] = '\0';
        dataSiapKirimMQTT = false;
        perluKirim = true;
      }
      if (adaStatusFirebaseMQTT) {
        strncpy(localFbStatus, fbStatusMsgSiap, sizeof(localFbStatus) - 1);
        localFbStatus[sizeof(localFbStatus) - 1] = '\0';
        adaStatusFirebaseMQTT = false;
        perluKirimFbStatus = true;
      }
      portEXIT_CRITICAL(&muxData);

      if (perluKirim) {
        bool sukses = mqtt.publish("troublemaker/robot/suhu", localPayload);
        if (!sukses) {
          Serial.println("[MQTT TX] Gagal Mengirim Data ke Web!");
        }
        mqtt.loop();
      }
      if (perluKirimFbStatus) {
        mqtt.publish("troublemaker/robot/firebase", localFbStatus);
        mqtt.loop();
      }
      vTaskDelay(pdMS_TO_TICKS(1));
    } else {
      vTaskDelay(pdMS_TO_TICKS(2));
    }
  }
}
