#include "konfigurasi.h"
#include "soc/soc.h"
#include "soc/rtc_cntl_reg.h"


// Objek Perangkat
RTC_DS3231 rtc;
Adafruit_MLX90614 mlx = Adafruit_MLX90614();
Adafruit_SSD1306 oled(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);
WiFiClientSecure espClient;
PubSubClient mqtt(espClient);
Servo servoCapit;
Servo servoLengan;


// Sinkronisasi Antar-Core (Thread-Safe FreeRTOS)
portMUX_TYPE muxKontrol = portMUX_INITIALIZER_UNLOCKED;
portMUX_TYPE muxData = portMUX_INITIALIZER_UNLOCKED;

// Variabel Kontrol & Status
volatile byte perintahMotor = 0;
volatile byte perintahServo = 0;
volatile int targetPosCapit = SERVO_DEFAULT_DEG;
volatile int targetPosLengan = SERVO_DEFAULT_DEG;
volatile bool stopCapit360Flag = false;
volatile bool resetCapitCounterFlag = false;
volatile int kecepatanPWM = 220;
volatile int statusJaringan = -1;

float suhuObjek = 0.0;
char namaFileLog[32] = "/none.csv";
char waktuRTC[25] = "0000/00/00 00:00:00";

volatile bool stOLED = true, stRTC = true, stMLX = true, stSD = true;
bool rtcHardwareOk = false;
volatile bool ntpSynced = false;
volatile bool hotspotNotified = false;
volatile bool needFirebaseHotspot = false;
volatile bool firebaseSedangKirim = false;
volatile bool adaStatusFirebaseMQTT = false;
char fbStatusMsgSiap[96] = "";
char teamIdAktif[20] = "team14";
char firebaseUrl[140] = "https://garudaoperationiot-default-rtdb.asia-southeast1.firebasedatabase.app/missions/team14.json";
volatile float batasSuhuHotspot = TEMP_DANGER_LIMIT;
volatile float hotspotTriggerTemp = 0.0f;
char hotspotTriggerTime[25] = "0000/00/00 00:00:00";
char namaError[24] = "";
String savedWifiSsid = "";
String savedWifiPass = "";

// Variabel Sinkronisasi Telemetry MQTT
volatile bool dataSiapKirimMQTT = false;
char payloadMQTTSiap[160] = "";
volatile unsigned long lastPerintahMotorTime = 0;
volatile unsigned long lastPerintahServoTime = 0;

TaskHandle_t TaskJaringan;
TaskHandle_t TaskKontrol;
TaskHandle_t TaskTelemetry;

void setup() {
  // Cegah brownout reset sesaat saat dua servo mulai menarik arus awal
#ifdef RTC_CNTL_BROWN_OUT_REG
  WRITE_PERI_REG(RTC_CNTL_BROWN_OUT_REG, 0);
#endif
  Serial.begin(115200);
  delay(200);

  Serial.println();
  Serial.println("=================================================");
  Serial.println("           TROUBLEMAKER ROBOT IoT SYSTEM         ");
  Serial.println("    Teknik Elektro - Univ. Maritim Raja Ali Haji ");
  Serial.println("=================================================");
  Serial.printf("[BOOT] Reset Reason: %d\n", (int)esp_reset_reason());

  // Pastikan motor mati total selama proses booting & intro
  setupPinMotorAman();
  Serial.println("[SETUP] Mengaktifkan PWM Motor & Servo (Timer Terisolasi)...");
  setupPinAktuator();

  Serial.println("[SETUP] Memulai Inisialisasi Seluruh Sistem...");
  inisialisasiSistemLengkap();

  Serial.println("[SETUP] Memulai Sinkronisasi Waktu Awal...");
  sinkronisasiWaktuAwal();

  Serial.println("[SETUP] Menjalankan Multi-Threading Dual-Core FreeRTOS:");
  Serial.println("  -> TaskJaringan  dipasangkan ke Core 0 (Prioritas 2 - Network/MQTT)");
  Serial.println("  -> TaskKontrol   dipasangkan ke Core 1 (Prioritas 3 - Real-Time)");
  Serial.println("  -> TaskTelemetry dipasangkan ke Core 1 (Prioritas 1 - Sensor/OLED/SD)");

  xTaskCreatePinnedToCore(loopKomunikasi, "TaskJaringan", 16384, NULL, 2, &TaskJaringan, 0);
  xTaskCreatePinnedToCore(loopKontrol,    "TaskKontrol",   4096, NULL, 3, &TaskKontrol,  1);
  xTaskCreatePinnedToCore(loopTelemetry,  "TaskTelemetry", 8192, NULL, 1, &TaskTelemetry, 1);

  Serial.println("=================================================");
  Serial.println("[SETUP] Sistem Siap dan Beroperasi Penuh!");
  Serial.println("=================================================\n");
}

void loop() {
  vTaskDelete(NULL);
}
