// ============================================
// Tugas 2 - Simulasi Traffic Light
// PT Floatway Systems
// Board  : ESP32 Dev Module
// ============================================

// Definisi pin LED
const int PIN_MERAH  = 25;
const int PIN_KUNING = 26;
const int PIN_HIJAU  = 27;

// Definisi durasi (milidetik)
const int DURASI_MERAH  = 2000;  // 2 detik
const int DURASI_KUNING = 1000;  // 1 detik
const int DURASI_HIJAU  = 2000;  // 2 detik

void setup() {
  Serial.begin(115200);

  // Set semua pin sebagai OUTPUT
  pinMode(PIN_MERAH,  OUTPUT);
  pinMode(PIN_KUNING, OUTPUT);
  pinMode(PIN_HIJAU,  OUTPUT);

  // Matikan semua LED saat pertama kali menyala
  digitalWrite(PIN_MERAH,  LOW);
  digitalWrite(PIN_KUNING, LOW);
  digitalWrite(PIN_HIJAU,  LOW);

  Serial.println("=== Traffic Light Started ===");
}

void loop() {

  // --- Lampu MERAH ---
  digitalWrite(PIN_MERAH,  HIGH);
  digitalWrite(PIN_KUNING, LOW);
  digitalWrite(PIN_HIJAU,  LOW);
  Serial.println("MERAH  ON  - 2 detik");
  delay(DURASI_MERAH);

  // --- Lampu KUNING ---
  digitalWrite(PIN_MERAH,  LOW);
  digitalWrite(PIN_KUNING, HIGH);
  digitalWrite(PIN_HIJAU,  LOW);
  Serial.println("KUNING ON  - 1 detik");
  delay(DURASI_KUNING);

  // --- Lampu HIJAU ---
  digitalWrite(PIN_MERAH,  LOW);
  digitalWrite(PIN_KUNING, LOW);
  digitalWrite(PIN_HIJAU,  HIGH);
  Serial.println("HIJAU  ON  - 2 detik");
  delay(DURASI_HIJAU);

}