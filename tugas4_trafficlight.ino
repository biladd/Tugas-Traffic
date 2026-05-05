/*
 * ============================================================
 *  TUGAS 4 - IoT Traffic Light + OTA via MQTT HiveMQ Cloud
 *  Nama  : [Nama Kamu]
 *  Dosen : PT Floatway Systems
 * ============================================================
 *  Arsitektur:
 *    ESP32 (WiFi) --MQTT/TLS--> HiveMQ Cloud <--MQTT/WSS-- Dashboard Browser
 *
 *  Pin Mapping:
 *    Arah     | Merah | Kuning | Hijau
 *    Utara    |  25   |   26   |  27
 *    Selatan  |  14   |   12   |  13
 *    Timur    |  33   |   23   |  22
 *    Barat    |  18   |   19   |  21
 *
 *  Fase Lampu:
 *    Fase 1 (NS_GREEN)  : Utara-Selatan = Hijau,  Timur-Barat = Merah
 *    Fase 2 (NS_YELLOW) : Utara-Selatan = Kuning, Timur-Barat = Merah
 *    Fase 3 (EW_GREEN)  : Utara-Selatan = Merah,  Timur-Barat = Hijau
 *    Fase 4 (EW_YELLOW) : Utara-Selatan = Merah,  Timur-Barat = Kuning
 *
 *  Durasi Awal  : Merah=4s, Kuning=2s, Hijau=4s
 *  Update OTA   : Merah=1s, Kuning=1s, Hijau=1s
 *
 *  Library yang dibutuhkan:
 *    - WiFi.h (built-in)
 *    - WiFiClientSecure.h (built-in)
 *    - WebServer.h (built-in ESP32)
 *    - Update.h (built-in)
 *    - ESPmDNS.h (built-in)
 *    - PubSubClient (by Nick O'Leary) -- install via Library Manager
 *    - ArduinoJson (by Benoit Blanchon) -- install via Library Manager
 * ============================================================
 */

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <WebServer.h>
#include <Update.h>
#include <ESPmDNS.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>

// ============================================================
//  KONFIGURASI WiFi -- GANTI SESUAI JARINGAN KAMU
// ============================================================
const char* WIFI_SSID     = "JARNO MM";
const char* WIFI_PASSWORD = "Milo3838";

// ============================================================
//  KONFIGURASI HiveMQ Cloud -- GANTI SESUAI AKUN KAMU
//  Daftar gratis di: https://www.hivemq.com/mqtt-cloud-broker/
// ============================================================
const char* MQTT_HOST     = "3339a123dcef475bb9d8995630e82bc1.s1.eu.hivemq.cloud";
const int   MQTT_PORT     = 8883;          // TLS
const char* MQTT_USER     = "hilmibilad";
const char* MQTT_PASS     = "Muhammad2004.";  // 
const char* MQTT_CLIENT   = "TrafficLight_ESP32";

// ============================================================
//  MQTT TOPICS
// ============================================================
#define TOPIC_STATUS   "trafficlight/status"    // ESP32 → Dashboard
#define TOPIC_SETDUR   "trafficlight/setdur"    // Dashboard → ESP32
#define TOPIC_LOG      "trafficlight/log"        // ESP32 → Dashboard
#define TOPIC_CMD      "trafficlight/cmd"        // Dashboard → ESP32

// ============================================================
//  PIN MAPPING LED
// ============================================================
// Utara
#define PIN_N_RED    25
#define PIN_N_YEL    26
#define PIN_N_GRN    27
// Selatan
#define PIN_S_RED    14
#define PIN_S_YEL    12
#define PIN_S_GRN    13
// Timur
#define PIN_E_RED    33
#define PIN_E_YEL    23
#define PIN_E_GRN    22
// Barat
#define PIN_W_RED    18
#define PIN_W_YEL    19
#define PIN_W_GRN    21

// ============================================================
//  DURASI LAMPU (dalam milidetik) -- volatile agar bisa diubah
// ============================================================
volatile unsigned long DUR_RED = 4000;   // Tugas 4: awal 4 detik
volatile unsigned long DUR_YEL = 2000;   // Tugas 4: awal 2 detik
volatile unsigned long DUR_GRN = 4000;   // Tugas 4: awal 4 detik

// ============================================================
//  VARIABEL FASE
// ============================================================
enum Phase { NS_GREEN = 0, NS_YELLOW, EW_GREEN, EW_YELLOW };
const char* PHASE_NAME[] = { "NS_GREEN", "NS_YELLOW", "EW_GREEN", "EW_YELLOW" };

volatile Phase  currentPhase    = NS_GREEN;
volatile unsigned long phaseStart    = 0;
volatile unsigned long phaseDuration = 0;

// ============================================================
//  OTA / WEB SERVER
// ============================================================
WebServer server(80);

// HTML untuk OTA Web Updater (embedded firmware)
const char* OTA_PAGE = R"rawliteral(
<!DOCTYPE html><html><head><meta charset='UTF-8'>
<title>Traffic Light OTA</title>
<style>
  body{font-family:Arial,sans-serif;background:#111;color:#eee;display:flex;
       justify-content:center;align-items:center;min-height:100vh;margin:0;}
  .box{background:#1e1e1e;border:1px solid #333;border-radius:12px;padding:30px;
       max-width:400px;width:100%;text-align:center;}
  h2{color:#00e5ff;margin-bottom:20px;}
  input[type=file]{color:#eee;margin:10px 0;width:100%;}
  button{background:#00e5ff;color:#000;border:none;padding:10px 24px;
         border-radius:6px;cursor:pointer;font-weight:bold;margin-top:10px;}
  #prg{margin-top:15px;color:#4caf50;font-weight:bold;}
  a{color:#00e5ff;}
</style></head><body>
<div class='box'>
  <h2>🚦 Traffic Light OTA</h2>
  <p>Upload file <b>.bin</b> firmware baru:</p>
  <input type='file' id='fw' accept='.bin'>
  <button onclick='doUpload()'>⬆ Flash Firmware</button>
  <div id='prg'>Pilih file .bin lalu klik Flash</div>
  <p><a href='/'>← Kembali</a></p>
</div>
<script>
function doUpload(){
  var f=document.getElementById('fw').files[0];
  if(!f){alert('Pilih file .bin dulu!');return;}
  var fd=new FormData();
  fd.append('update',f);
  var xhr=new XMLHttpRequest();
  xhr.open('POST','/update',true);
  xhr.upload.onprogress=function(e){
    if(e.lengthComputable){
      document.getElementById('prg').innerText='Progress: '+Math.round(e.loaded/e.total*100)+'%';
    }
  };
  xhr.onload=function(){
    document.getElementById('prg').innerText=
      xhr.status==200?'✅ Upload sukses! ESP32 restart...':'❌ Gagal upload';
  };
  xhr.send(fd);
}
</script></body></html>
)rawliteral";

// ============================================================
//  MQTT CLIENT
// ============================================================
WiFiClientSecure wifiSecure;
PubSubClient     mqtt(wifiSecure);

unsigned long lastMqttPublish  = 0;
unsigned long lastMqttReconnect = 0;

// ============================================================
//  HELPER: Nyalakan semua LED padam
// ============================================================
void allOff() {
  // Utara
  digitalWrite(PIN_N_RED, LOW); digitalWrite(PIN_N_YEL, LOW); digitalWrite(PIN_N_GRN, LOW);
  // Selatan
  digitalWrite(PIN_S_RED, LOW); digitalWrite(PIN_S_YEL, LOW); digitalWrite(PIN_S_GRN, LOW);
  // Timur
  digitalWrite(PIN_E_RED, LOW); digitalWrite(PIN_E_YEL, LOW); digitalWrite(PIN_E_GRN, LOW);
  // Barat
  digitalWrite(PIN_W_RED, LOW); digitalWrite(PIN_W_YEL, LOW); digitalWrite(PIN_W_GRN, LOW);
}

// ============================================================
//  HELPER: Set fase lampu
// ============================================================
void setPhase(Phase p) {
  allOff();
  switch(p) {
    case NS_GREEN:
      // Utara & Selatan = HIJAU
      digitalWrite(PIN_N_GRN, HIGH); digitalWrite(PIN_S_GRN, HIGH);
      // Timur & Barat   = MERAH
      digitalWrite(PIN_E_RED, HIGH); digitalWrite(PIN_W_RED, HIGH);
      phaseDuration = DUR_GRN;
      break;
    case NS_YELLOW:
      // Utara & Selatan = KUNING
      digitalWrite(PIN_N_YEL, HIGH); digitalWrite(PIN_S_YEL, HIGH);
      // Timur & Barat   = MERAH
      digitalWrite(PIN_E_RED, HIGH); digitalWrite(PIN_W_RED, HIGH);
      phaseDuration = DUR_YEL;
      break;
    case EW_GREEN:
      // Utara & Selatan = MERAH
      digitalWrite(PIN_N_RED, HIGH); digitalWrite(PIN_S_RED, HIGH);
      // Timur & Barat   = HIJAU
      digitalWrite(PIN_E_GRN, HIGH); digitalWrite(PIN_W_GRN, HIGH);
      phaseDuration = DUR_GRN;
      break;
    case EW_YELLOW:
      // Utara & Selatan = MERAH
      digitalWrite(PIN_N_RED, HIGH); digitalWrite(PIN_S_RED, HIGH);
      // Timur & Barat   = KUNING
      digitalWrite(PIN_E_YEL, HIGH); digitalWrite(PIN_W_YEL, HIGH);
      phaseDuration = DUR_YEL;
      break;
  }
  currentPhase = p;
  phaseStart   = millis();
  Serial.printf("[FASE] %s | durasi=%lums\n", PHASE_NAME[p], phaseDuration);
}

// ============================================================
//  MQTT: Publish status ke HiveMQ
// ============================================================
void publishStatus() {
  if (!mqtt.connected()) return;
  StaticJsonDocument<256> doc;
  doc["phase"]    = PHASE_NAME[currentPhase];
  doc["elapsed"]  = (millis() - phaseStart) / 1000.0;
  doc["dur_red"]  = DUR_RED / 1000.0;
  doc["dur_yel"]  = DUR_YEL / 1000.0;
  doc["dur_grn"]  = DUR_GRN / 1000.0;
  doc["ip"]       = WiFi.localIP().toString();
  doc["rssi"]     = WiFi.RSSI();
  char buf[256];
  serializeJson(doc, buf);
  mqtt.publish(TOPIC_STATUS, buf, true);  // retained
}

// ============================================================
//  MQTT: Publish log
// ============================================================
void publishLog(const char* msg) {
  if (!mqtt.connected()) return;
  StaticJsonDocument<128> doc;
  doc["log"] = msg;
  char buf[128];
  serializeJson(doc, buf);
  mqtt.publish(TOPIC_LOG, buf);
  Serial.printf("[LOG] %s\n", msg);
}

// ============================================================
//  MQTT: Callback saat terima pesan dari broker
// ============================================================
void mqttCallback(char* topic, byte* payload, unsigned int length) {
  String msg;
  for (unsigned int i = 0; i < length; i++) msg += (char)payload[i];
  Serial.printf("[MQTT] Topic: %s | Msg: %s\n", topic, msg.c_str());

  // --- Ubah durasi lampu ---
  if (String(topic) == TOPIC_SETDUR) {
    StaticJsonDocument<128> doc;
    DeserializationError err = deserializeJson(doc, msg);
    if (!err) {
      if (doc.containsKey("red")) DUR_RED = (unsigned long)(doc["red"].as<float>() * 1000);
      if (doc.containsKey("yel")) DUR_YEL = (unsigned long)(doc["yel"].as<float>() * 1000);
      if (doc.containsKey("grn")) DUR_GRN = (unsigned long)(doc["grn"].as<float>() * 1000);
      Serial.printf("[DUR] red=%lus yel=%lus grn=%lus\n",
                    DUR_RED/1000, DUR_YEL/1000, DUR_GRN/1000);
      publishLog("Durasi diperbarui via MQTT");
      publishStatus();
    }
  }

  // --- Perintah khusus ---
  if (String(topic) == TOPIC_CMD) {
    if (msg == "status") publishStatus();
  }
}

// ============================================================
//  MQTT: Koneksi / Reconnect
// ============================================================
void mqttConnect() {
  if (mqtt.connected()) return;
  unsigned long now = millis();
  if (now - lastMqttReconnect < 5000) return;
  lastMqttReconnect = now;
  Serial.print("[MQTT] Menghubungkan ke HiveMQ...");
  if (mqtt.connect(MQTT_CLIENT, MQTT_USER, MQTT_PASS)) {
    Serial.println(" OK!");
    mqtt.subscribe(TOPIC_SETDUR);
    mqtt.subscribe(TOPIC_CMD);
    publishLog("ESP32 terhubung ke broker MQTT");
    publishStatus();
  } else {
    Serial.printf(" Gagal, rc=%d\n", mqtt.state());
  }
}

// ============================================================
//  WEB SERVER: Setup route
// ============================================================
void setupWebServer() {
  // Halaman OTA upload
  server.on("/", HTTP_GET, []() {
    server.sendHeader("Connection", "close");
    server.send(200, "text/html", OTA_PAGE);
  });

  // Handler upload firmware .bin
  server.on("/update", HTTP_POST,
    []() {
      server.sendHeader("Connection", "close");
      server.send(Update.hasError() ? 400 : 200,
                  "text/plain",
                  Update.hasError() ? "GAGAL!" : "OK! Restart...");
      delay(500);
      ESP.restart();
    },
    []() {
      HTTPUpload& upload = server.upload();
      if (upload.status == UPLOAD_FILE_START) {
        Serial.printf("[OTA] Mulai update: %s\n", upload.filename.c_str());
        publishLog("OTA firmware update dimulai");
        if (!Update.begin(UPDATE_SIZE_UNKNOWN)) Update.printError(Serial);
      } else if (upload.status == UPLOAD_FILE_WRITE) {
        if (Update.write(upload.buf, upload.currentSize) != upload.currentSize)
          Update.printError(Serial);
      } else if (upload.status == UPLOAD_FILE_END) {
        if (Update.end(true)) {
          Serial.printf("[OTA] Update sukses: %u bytes\n", upload.totalSize);
          publishLog("OTA firmware update selesai. Restart...");
        } else {
          Update.printError(Serial);
        }
      }
    }
  );

  server.begin();
  Serial.println("[WEB] Server OTA aktif di port 80");
}

// ============================================================
//  SETUP
// ============================================================
void setup() {
  Serial.begin(115200);
  Serial.println("\n========== Traffic Light Tugas 4 ==========");

  // --- Init pin OUTPUT ---
  int pins[] = {
    PIN_N_RED, PIN_N_YEL, PIN_N_GRN,
    PIN_S_RED, PIN_S_YEL, PIN_S_GRN,
    PIN_E_RED, PIN_E_YEL, PIN_E_GRN,
    PIN_W_RED, PIN_W_YEL, PIN_W_GRN
  };
  for (int p : pins) { pinMode(p, OUTPUT); digitalWrite(p, LOW); }

  // --- Koneksi WiFi ---
  Serial.printf("[WiFi] Connecting ke %s", WIFI_SSID);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500); Serial.print(".");
  }
  Serial.printf("\n[WiFi] Connected! IP: %s\n", WiFi.localIP().toString().c_str());

  // --- mDNS ---
  if (MDNS.begin("trafficlight")) {
    Serial.println("[mDNS] Akses di http://trafficlight.local");
  }

  // --- MQTT Setup ---
  wifiSecure.setInsecure();               // tanpa verifikasi sertifikat (cukup untuk tugas)
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setCallback(mqttCallback);
  mqtt.setKeepAlive(60);
  mqtt.setBufferSize(512);
  mqttConnect();

  // --- Web Server OTA ---
  setupWebServer();

  // --- Mulai fase pertama ---
  setPhase(NS_GREEN);

  Serial.println("[INFO] Sistem siap!");
}

// ============================================================
//  LOOP
// ============================================================
void loop() {
  // --- Handle MQTT ---
  if (!mqtt.connected()) mqttConnect();
  mqtt.loop();

  // --- Handle Web Server (OTA) ---
  server.handleClient();

  // --- Logika Fase Traffic Light (non-blocking) ---
  unsigned long now = millis();
  if (now - phaseStart >= phaseDuration) {
    // Pindah ke fase berikutnya
    Phase next = (Phase)((currentPhase + 1) % 4);
    setPhase(next);
  }

  // --- Publish status MQTT setiap 2 detik ---
  if (now - lastMqttPublish >= 2000) {
    lastMqttPublish = now;
    publishStatus();
  }
}
