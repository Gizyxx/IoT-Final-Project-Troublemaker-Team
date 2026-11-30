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
      int deg = constrain(atoi(start + 2), SERVO_MIN_DEG, SERVO_MAX_DEG);
      portENTER_CRITICAL(&muxKontrol);
      targetPosLengan = deg;
      lastPerintahServoTime = nowMs;
      portEXIT_CRITICAL(&muxKontrol);
    } else if (start[0] == 'C' && start[1] == ':') {
      int deg = constrain(atoi(start + 2), SERVO_MIN_DEG, SERVO_MAX_DEG);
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
      targetPosLengan = constrain(targetPosLengan + SERVO_STEP_LENGAN_DEG, SERVO_MIN_DEG, SERVO_MAX_DEG);
      lastPerintahServoTime = nowMs;
      portEXIT_CRITICAL(&muxKontrol);
    } else if (strcmp(start, "CAPIT_TURUN") == 0) {
      portENTER_CRITICAL(&muxKontrol);
      perintahServo = 2;
      targetPosLengan = constrain(targetPosLengan - SERVO_STEP_LENGAN_DEG, SERVO_MIN_DEG, SERVO_MAX_DEG);
      lastPerintahServoTime = nowMs;
      portEXIT_CRITICAL(&muxKontrol);
    } else if (strcmp(start, "CAPIT_BUKA") == 0) {
      portENTER_CRITICAL(&muxKontrol);
      perintahServo = 3;
      targetPosCapit = constrain(targetPosCapit - SERVO_STEP_CAPIT_DEG, SERVO_MIN_DEG, SERVO_MAX_DEG);
      lastPerintahServoTime = nowMs;
      portEXIT_CRITICAL(&muxKontrol);
    } else if (strcmp(start, "CAPIT_TUTUP") == 0) {
      portENTER_CRITICAL(&muxKontrol);
      perintahServo = 4;
      targetPosCapit = constrain(targetPosCapit + SERVO_STEP_CAPIT_DEG, SERVO_MIN_DEG, SERVO_MAX_DEG);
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
    if (newLimit >= 20.0 && newLimit <= 200.0) {
      batasSuhuHotspot = newLimit;
      hotspotNotified = false;
      needFirebaseHotspot = false;
      Serial.printf("  -> [CONFIG] Batas Suhu Hotspot diubah ke: %.1f C\n", newLimit);
    }
  }
}

void kirimDataHotspot() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("[FIREBASE] WiFi tidak terhubung!");
    return;
  }

  float triggerTemp = suhuObjek;
  char triggerTime[25];
  strncpy(triggerTime, waktuRTC, sizeof(triggerTime) - 1);
  triggerTime[sizeof(triggerTime) - 1] = '\0';

  WiFiClientSecure fbClient;
  fbClient.setInsecure();

  HTTPClient http;
  http.setTimeout(2500);
  if (!http.begin(fbClient, FIREBASE_URL)) {
    Serial.println("[FIREBASE] Gagal inisialisasi koneksi HTTPS.");
    return;
  }

  http.addHeader("Content-Type", "application/json");
  int httpResponseCode = http.PATCH("{\"hotspot\":true}");

  char fbStatusMsg[96];
  if (httpResponseCode >= 200 && httpResponseCode < 300) {
    hotspotNotified = true;
    needFirebaseHotspot = false;
    Serial.printf("[FIREBASE] HTTP Response: %d | Hotspot berhasil dikirim!\n", httpResponseCode);
    Serial.println(http.getString());
    snprintf(fbStatusMsg, sizeof(fbStatusMsg), "OK,%d,%.2f,%s", httpResponseCode, triggerTemp, triggerTime);
  } else {
    Serial.printf("[FIREBASE] Gagal mengirim data: %d\n", httpResponseCode);
    snprintf(fbStatusMsg, sizeof(fbStatusMsg), "ERR,%d,%.2f,%s", httpResponseCode, triggerTemp, triggerTime);
  }

  http.end();

  if (mqtt.connected()) {
    mqtt.publish("troublemaker/robot/firebase", fbStatusMsg);
    mqtt.loop();
  }
}

void loopKomunikasi(void* pvParameters) {
  espClient.setInsecure();
  mqtt.setServer(MQTT_BROKER, MQTT_PORT);
  mqtt.setCallback(mqttCallback);
  mqtt.setBufferSize(1024);
  mqtt.setKeepAlive(20);
  mqtt.setSocketTimeout(5);

  String dynamicClientId = String(MQTT_CLIENTID) + "_" + String((uint32_t)ESP.getEfuseMac(), HEX);
  unsigned long lastWifiCheck = 0;
  unsigned long lastMqttCheck = 0;
  unsigned long lastNtpCheck = 0;
  unsigned long lastFirebaseHotspotMs = 0;

  for (;;) {
    // 1. Cek Koneksi WiFi
    if (WiFi.status() != WL_CONNECTED) {
      statusJaringan = (statusJaringan == -1) ? -1 : 2;
      if (millis() - lastWifiCheck > 12000) {
        Serial.printf("[WIFI] Reconnecting ke WiFi '%s'...\n", WIFI_SSID);
        WiFi.reconnect();
        lastWifiCheck = millis();
      }
    } else {
      // Sinkronkan NTP Wi-Fi di background jika RTC kosong / belum sinkron
      if (!ntpSynced && (millis() - lastNtpCheck > 8000)) {
        lastNtpCheck = millis();
        sinkronkanWaktuNTP(80);
      }

      // Kirim alert Firebase Team 18 jika suhu objek >= 50.0 C
      if (needFirebaseHotspot && !hotspotNotified && (millis() - lastFirebaseHotspotMs >= INTERVAL_FIREBASE_HOTSPOT_MS)) {
        lastFirebaseHotspotMs = millis();
        kirimDataHotspot();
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

    // 3. Thread-Safe: Core 0 memproses pesan masuk sesering mungkin (tiap 2ms) agar servo & motor responsif
    if (mqtt.connected()) {
      mqtt.loop();

      char localPayload[160];
      bool perluKirim = false;

      portENTER_CRITICAL(&muxData);
      if (dataSiapKirimMQTT) {
        strncpy(localPayload, payloadMQTTSiap, sizeof(localPayload) - 1);
        localPayload[sizeof(localPayload) - 1] = '\0';
        dataSiapKirimMQTT = false;
        perluKirim = true;
      }
      portEXIT_CRITICAL(&muxData);

      if (perluKirim) {
        bool sukses = mqtt.publish("troublemaker/robot/suhu", localPayload);
        if (!sukses) {
          Serial.println("[MQTT TX] Gagal Mengirim Data ke Web!");
        }
        mqtt.loop();
      }
    }

    vTaskDelay(pdMS_TO_TICKS(2));
  }
}
