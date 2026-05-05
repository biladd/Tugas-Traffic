// ============================================
// Tugas 3 - Traffic Light + Basic OTA
// FIRMWARE UPDATE (upload via OTA)
// Durasi: Merah 4s | Kuning 2s | Hijau 4s
// PT Floatway Systems
// ============================================

#include <WiFi.h>
#include <ESPmDNS.h>
#include <WiFiUdp.h>
#include <ArduinoOTA.h>

const char* ssid     = "hilmibilad";
const char* password = "271220044";

const int PIN_MERAH  = 25;
const int PIN_KUNING = 26;
const int PIN_HIJAU  = 27;

// Durasi SETELAH UPDATE OTA
const int DURASI_MERAH  = 4000;  // 4 detik
const int DURASI_KUNING = 2000;  // 2 detik
const int DURASI_HIJAU  = 4000;  // 4 detik

void setup() {
  Serial.begin(115200);

  pinMode(PIN_MERAH,  OUTPUT);
  pinMode(PIN_KUNING, OUTPUT);
  pinMode(PIN_HIJAU,  OUTPUT);

  digitalWrite(PIN_MERAH,  LOW);
  digitalWrite(PIN_KUNING, LOW);
  digitalWrite(PIN_HIJAU,  LOW);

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

  ArduinoOTA.setHostname("esp32-trafficlight");
  ArduinoOTA.setPassword("admin123");

  ArduinoOTA.onStart([]() {
    Serial.println("OTA Start...");
    digitalWrite(PIN_MERAH,  LOW);
    digitalWrite(PIN_KUNING, LOW);
    digitalWrite(PIN_HIJAU,  LOW);
  });
  ArduinoOTA.onEnd([]()   { Serial.println("\nOTA Done!"); });
  ArduinoOTA.onProgress([](unsigned int progress, unsigned int total) {
    Serial.printf("Progress: %u%%\r", (progress / (total / 100)));
  });
  ArduinoOTA.onError([](ota_error_t error) {
    Serial.printf("Error[%u]\n", error);
  });

  ArduinoOTA.begin();
  Serial.println("=== Traffic Light v2.0 STARTED (OTA Updated!) ===");
  Serial.println("Durasi: Merah 4s | Kuning 2s | Hijau 4s");
}

void loop() {
  ArduinoOTA.handle();

  digitalWrite(PIN_MERAH,  HIGH);
  digitalWrite(PIN_KUNING, LOW);
  digitalWrite(PIN_HIJAU,  LOW);
  Serial.println("MERAH  ON - 4 detik");
  otaDelay(DURASI_MERAH);

  digitalWrite(PIN_MERAH,  LOW);
  digitalWrite(PIN_KUNING, HIGH);
  digitalWrite(PIN_HIJAU,  LOW);
  Serial.println("KUNING ON - 2 detik");
  otaDelay(DURASI_KUNING);

  digitalWrite(PIN_MERAH,  LOW);
  digitalWrite(PIN_KUNING, LOW);
  digitalWrite(PIN_HIJAU,  HIGH);
  Serial.println("HIJAU  ON - 4 detik");
  otaDelay(DURASI_HIJAU);
}

void otaDelay(int ms) {
  unsigned long start = millis();
  while (millis() - start < ms) {
    ArduinoOTA.handle();
    delay(10);
  }
}