#pragma once
#include <WiFi.h>
#include <esp_wifi.h>
#include <WiFiManager.h>
#include <Preferences.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <PubSubClient.h>
#include <Wire.h>
#include <SPI.h>
#include <SD.h>
#include <RTClib.h>
#include <Adafruit_MLX90614.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <ESP32Servo.h>
#include <time.h>

// KONFIGURASI WIFI, MQTT & FIREBASE (TEAM 18 - URUT MAIN 14)
const char* NTP_SERVER = "pool.ntp.org";
const long GMT_OFFSET = 7 * 3600;  // WIB (GMT+7)
const char* MQTT_BROKER = "r81bc6e3.ala.asia-southeast1.emqxsl.com";
const int MQTT_PORT = 8883;
const char* MQTT_USER = "YOUR_MQTT_USERNAME";
const char* MQTT_PASS = "YOUR_MQTT_PASSWORD";
const char* MQTT_CLIENTID = "ESP_Troublemaker_T14";

// Firebase Realtime Database (GARUDA Operation Mission Control Center)
const char* FIREBASE_BASE_URL =
  "https://garudaoperationiot-default-rtdb.asia-southeast1.firebasedatabase.app/missions/";
const char* DEFAULT_TEAM_ID = "team14";
const char* WIFI_AP_PORTAL_NAME = "Troublemaker_T14";

const float TEMP_DANGER_LIMIT = 50.0;
const unsigned long INTERVAL_FIREBASE_HOTSPOT_MS = 5000;

#define INTERVAL_DATA 1000
#define INTERVAL_OLED 1000
#define FAILSAFE_TIMEOUT_MS 1800
#define BOOT_BTN_PIN 0

// ALOKASI TIMER & CHANNEL LEDC (ANTI KONFLIK)
// Timer 0 -> Ch 0 & 1 : Servo Capit & Lengan (Dedicated 50 Hz)
// Timer 1 -> Ch 4 & 5 : Motor ENA & ENB (1500 Hz)
#define MOTOR_PWM_FREQ 1500
#define MOTOR_PWM_RES 8
#define MOTOR_CH_A 4
#define MOTOR_CH_B 5
#define SERVO_TIMER_CAPIT 0
#define SERVO_TIMER_LENGAN 1
#define SERVO_DEFAULT_DEG 0
#define SERVO_STEP_LENGAN_DEG 5
#define SERVO_STEP_CAPIT_DEG 5
#define SERVO_MIN_DEG 0
#define SERVO_MAX_DEG 180
#define SERVO_LENGAN_MIN_DEG 0
#define SERVO_LENGAN_MAX_DEG 180
#define SERVO_CAPIT_MIN_DEG 0
#define SERVO_CAPIT_MAX_DEG 180
#define SERVO_MIN_US 500
#define SERVO_MAX_US 2400
#define SERVO_LENGAN_MIN_US 580           // Batas bawah aman MG996R (cegah dengung/getar di 0 deg)
#define SERVO_LENGAN_MAX_US 2350          // Batas atas aman MG996R
#define SERVO_CAPIT_MIN_US 600            // Batas bawah aman Futaba S3010 (cegah mentok stopper nylon)
#define SERVO_CAPIT_MAX_US 2350           // Batas atas aman Futaba S3010 (cegah mentok stopper nylon)

// ==========================================
// KONFIGURASI MODE SERVO CAPIT (0 = POSISIONAL 180/FUTABA S3010, 1 = 360 CONTINUOUS)
// ==========================================
#define SERVO_CAPIT_MODE_360 0
#define SERVO_CAPIT_STOP_US 1500
#define SERVO_CAPIT_360_SPEED_OFFSET 130
#define SERVO_CAPIT_360_MS_PER_STEP 100
#define SERVO_CAPIT_REVERSE_360 0

// ==========================================
// DEFINISI PIN HARDWARE (ESP32 DEVKIT V1 30-PIN)
// ==========================================
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define SDA_PIN 21
#define SCL_PIN 22
#define SD_CS 5
#define SD_SCK 18
#define SD_MISO 19
#define SD_MOSI 23
#define ENA_PIN 14
#define IN1_PIN 27
#define IN2_PIN 26
#define IN3_PIN 25
#define IN4_PIN 33
#define ENB_PIN 32
#define SERVO_CAPIT_PIN 16
#define SERVO_LENGAN_PIN 4

// ==========================================
// VARIABEL GLOBAL & STATUS (THREAD-SAFE)
// ==========================================
extern portMUX_TYPE muxKontrol;
extern portMUX_TYPE muxData;

extern volatile byte perintahMotor;
extern volatile byte perintahServo;
extern volatile int targetPosCapit;
extern volatile int targetPosLengan;
extern volatile bool stopCapit360Flag;
extern volatile bool resetCapitCounterFlag;
extern volatile int kecepatanPWM;
extern volatile int statusJaringan;

extern float suhuObjek;
extern char namaFileLog[32];
extern char waktuRTC[25];

extern volatile bool stOLED, stRTC, stMLX, stSD;
extern bool rtcHardwareOk;
extern volatile bool ntpSynced;
extern volatile bool hotspotNotified;
extern volatile bool needFirebaseHotspot;
extern volatile bool firebaseSedangKirim;
extern volatile bool adaStatusFirebaseMQTT;
extern char fbStatusMsgSiap[96];
extern char teamIdAktif[20];
extern char firebaseUrl[140];
extern volatile float batasSuhuHotspot;
extern volatile float hotspotTriggerTemp;
extern char hotspotTriggerTime[25];
extern char namaError[24];
extern String savedWifiSsid;
extern String savedWifiPass;

extern volatile bool dataSiapKirimMQTT;
extern char payloadMQTTSiap[160];
extern volatile unsigned long lastPerintahMotorTime;
extern volatile unsigned long lastPerintahServoTime;

// ==========================================
// OBJEK PERANGKAT
// ==========================================
extern RTC_DS3231 rtc;
extern Adafruit_MLX90614 mlx;
extern Adafruit_SSD1306 oled;
extern WiFiClientSecure espClient;
extern PubSubClient mqtt;
extern Servo servoCapit;
extern Servo servoLengan;

// ==========================================
// PROTOTYPE FUNGSI
// ==========================================
void setupPinMotorAman();
void setupPinAktuator();
void inisialisasiSistemLengkap();
void sinkronisasiWaktuAwal();
bool sinkronkanWaktuNTP(unsigned long timeoutMs);
void picuPortalWiFi();
void cekTombolResetWiFi();
void kirimDataHotspot();
void loopKomunikasi(void* pvParameters);
void loopKontrol(void* pvParameters);
void loopTelemetry(void* pvParameters);
void tampilIntroVideo();
void tampilIntroKeren();
void tampilIntro();
void animasiLoading(const char* nama);
void tampilErrorPeringatan(const char* nama);
void tampilSistemRealtime();
void tampilErrorCepat();
void cekKomponenCepat();
void buatNamaFileBaru();
void ambilDataSensor();
void simpanDanKirimData();
void eksekusiMotor();
void eksekusiServo();
