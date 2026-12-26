#include <Arduino.h>
#include <IRremoteESP8266.h>
#include <IRrecv.h>
#include <IRac.h>
#include <IRutils.h>

// KY-022: VCC -> 3V3, GND -> GND, S (signal) -> GPIO 4
const uint16_t kRecvPin = 4;
const uint16_t kCaptureBufferSize = 1024;
const uint8_t  kTimeout = 50;
const uint16_t kMinUnknownSize = 12;

IRrecv irrecv(kRecvPin, kCaptureBufferSize, kTimeout, true);
decode_results results;

int lastLevel = HIGH;
unsigned long transisi = 0;       // perubahan level pada jendela 2 detik
unsigned long totalTransisi = 0;  // perubahan level sejak boot
unsigned long lastBeat = 0;

void setup() {
  // jaga relay lampu tetap MATI (modul relay active LOW)
  const int relayPins[] = {25, 26, 27, 33};
  for (int p : relayPins) { pinMode(p, OUTPUT); digitalWrite(p, HIGH); }

  Serial.begin(115200);
  delay(500);
  irrecv.setUnknownThreshold(kMinUnknownSize);
  irrecv.enableIRIn();
  lastLevel = digitalRead(kRecvPin);

  Serial.println();
  Serial.println("=== IR SCAN v2 | penerima KY-022 di GPIO 4 ===");
  Serial.println("Kalau baris ini terbaca, firmware v2 sudah terpasang.");
  Serial.println("Arahkan remote ke KY-022 (5-10 cm), tekan tombol, jeda 2 detik.");
}

void loop() {
  // 1) Diagnosis pin: hitung perubahan level (tanpa library)
  int lvl = digitalRead(kRecvPin);
  if (lvl != lastLevel) {
    transisi++;
    totalTransisi++;
    lastLevel = lvl;
  }

  // 2) Detak hidup tiap 2 detik, supaya terlihat firmware berjalan
  if (millis() - lastBeat >= 2000) {
    Serial.printf("[hidup] level GPIO %d = %d | perubahan 2 dtk = %lu | total = %lu\n",
                  kRecvPin, lvl, transisi, totalTransisi);
    transisi = 0;
    lastBeat = millis();
  }

  // 3) Decode
  if (irrecv.decode(&results)) {
    Serial.println("----------------------------");
    Serial.println(resultToHumanReadableBasic(&results));
    String desc = IRAcUtils::resultAcToString(&results);
    if (desc.length()) Serial.println("Isi pesan AC: " + desc);
    Serial.println(resultToSourceCode(&results));
    irrecv.resume();
  }
  yield();
}