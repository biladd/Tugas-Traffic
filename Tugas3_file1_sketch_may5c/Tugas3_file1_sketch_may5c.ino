// ============================================
// Tugas 3 - Traffic Light + Basic OTA
// FIRMWARE AWAL (upload pertama via USB)
// Durasi: Merah 2s | Kuning 1s | Hijau 2s
// PT Floatway Systems
// ============================================

#include <WiFi.h>
#include <ESPmDNS.h>
#include <WiFiUdp.h>
#include <ArduinoOTA.h>

// === Ganti dengan SSID dan Password WiFi kamu ===
const char* ssid     = "hilmibilad";
const char* password = "271220044";

// Definisi pin LED
const int PIN_MERAH  = 25;
const int PIN_KUNING = 26;
const int PIN_HIJAU  = 27;

// Durasi AWAL
const int DURASI_MERAH  = 2000;  // 2 detik
const int DURASI_KUNING = 1000;  // 1 detik
const int DURASI_HIJAU  = 2000;  // 2 detik

void setup() {
  Serial.begin(115200);

  pinMode(PIN_MERAH,  OUTPUT);
  pinMode(PIN_KUNING, OUTPUT);
  pinMode(PIN_HIJAU,  OUTPUT);

  digitalWrite(PIN_MERAH,  LOW);
  digitalWrite(PIN_KUNING, LOW);
  digitalWrite(PIN_HIJAU,  LOW);

  // Koneksi WiFi
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  while (WiFi.waitForConnectResult() != WL_CONNECTED) {
    Serial.println("Connection Failed! Rebooting...");
    delay(5000);
    ESP.restart();
  }
  Serial.println();
  Serial.print("Connected! IP address: ");
  Serial.println(WiFi.localIP());

  // Setup OTA
  ArduinoOTA.setHostname("esp32-trafficlight");
  ArduinoOTA.setPassword("admin123");  // password OTA

  ArduinoOTA.onStart([]() {
    String type = (ArduinoOTA.getCommand() == U_FLASH) ? "sketch" : "filesystem";
    Serial.println("OTA Start updating: " + type);
    // Matikan semua LED saat OTA berlangsung
    digitalWrite(PIN_MERAH,  LOW);
    digitalWrite(PIN_KUNING, LOW);
    digitalWrite(PIN_HIJAU,  LOW);
  });

  ArduinoOTA.onEnd([]() {
    Serial.println("\nOTA Done! Rebooting...");
  });

  ArduinoOTA.onProgress([](unsigned int progress, unsigned int total) {
    Serial.printf("OTA Progress: %u%%\r", (progress / (total / 100)));
  });

  ArduinoOTA.onError([](ota_error_t error) {
    Serial.printf("OTA Error[%u]: ", error);
    if      (error == OTA_AUTH_ERROR)    Serial.println("Auth Failed");
    else if (error == OTA_BEGIN_ERROR)   Serial.println("Begin Failed");
    else if (error == OTA_CONNECT_ERROR) Serial.println("Connect Failed");
    else if (error == OTA_RECEIVE_ERROR) Serial.println("Receive Failed");
    else if (error == OTA_END_ERROR)     Serial.println("End Failed");
  });

  ArduinoOTA.begin();
  Serial.println("=== Traffic Light v1.0 STARTED ===");
  Serial.println("Durasi: Merah 2s | Kuning 1s | Hijau 2s");
}

void loop() {
  ArduinoOTA.handle();  // WAJIB ada di loop!

  // --- Lampu MERAH ---
  digitalWrite(PIN_MERAH,  HIGH);
  digitalWrite(PIN_KUNING, LOW);
  digitalWrite(PIN_HIJAU,  LOW);
  Serial.println("MERAH  ON - 2 detik");
  otaDelay(DURASI_MERAH);

  // --- Lampu KUNING ---
  digitalWrite(PIN_MERAH,  LOW);
  digitalWrite(PIN_KUNING, HIGH);
  digitalWrite(PIN_HIJAU,  LOW);
  Serial.println("KUNING ON - 1 detik");
  otaDelay(DURASI_KUNING);

  // --- Lampu HIJAU ---
  digitalWrite(PIN_MERAH,  LOW);
  digitalWrite(PIN_KUNING, LOW);
  digitalWrite(PIN_HIJAU,  HIGH);
  Serial.println("HIJAU  ON - 2 detik");
  otaDelay(DURASI_HIJAU);
}

// Fungsi delay yang tetap menjalankan ArduinoOTA.handle()
// agar OTA bisa diterima kapan saja
void otaDelay(int ms) {
  unsigned long start = millis();
  while (millis() - start < ms) {
    ArduinoOTA.handle();
    delay(10);
  }
}