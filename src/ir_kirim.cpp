#include <Arduino.h>
#include <IRremoteESP8266.h>
#include <IRsend.h>
#include <IRac.h>

const uint16_t kIrLed = 19;
IRsend irsend(kIrLed);
IRac ac(kIrLed);

// ===== RAW dari hasil scan kamu (ON 19°C) =====
uint16_t rawOn19[] = {
  9002, 4504,  656, 1650,  634, 572,  656, 548,  658, 1648,  664, 548,  628, 576,  626, 578,
  628, 574,  632, 1674,  658, 1648,  658, 554,  650, 550,  634, 574,  656, 548,  632, 572,
  632, 572,  634, 578,  652, 548,  656, 550,  634, 574,  628, 576,  632, 1676,  628, 1676,
  658, 548,  654, 550,  634, 576,  628, 596,  632, 552,  632, 1672,  662, 548,  628, 1676,
  656, 550,  632, 578,  626, 1680,  630, 572,  658, 19980,  656, 550,  652, 554,  636, 570,
  660, 544,  660, 546,  634, 572,  632, 576,  650, 554,  628, 1678,  654, 548,  656, 550,
  634, 568,  656, 550,  632, 1674,  654, 554,  630, 574,  632, 572,  632, 576,  628, 574,
  634, 572,  656, 554,  654, 572,  606, 576,  654, 550,  656, 548,  656, 554,  630, 578,
  650, 556,  650, 552,  632, 578,  650, 550,  660, 1648,  632
};
// =============================================

int suhu = 19;

void kirimRaw() {
  irsend.sendRaw(rawOn19, sizeof(rawOn19)/sizeof(rawOn19[0]), 38);
  Serial.println("[RAW] kirim frame ON 19°C hasil scan");
}

void kirimLibrary(bool nyala, int temp) {
  if (temp >= 16 && temp <= 30) suhu = temp;

  ac.next.protocol = decode_type_t::GREE;
  ac.next.model    = 1;               // YAW1F
  ac.next.power    = nyala;
  ac.next.mode     = stdAc::opmode_t::kCool;
  ac.next.celsius  = true;
  ac.next.degrees  = suhu;
  ac.next.fanspeed = stdAc::fanspeed_t::kAuto;
  ac.next.swingv   = stdAc::swingv_t::kOff;
  ac.next.swingh   = stdAc::swingh_t::kOff;
  ac.next.light    = true;
  ac.next.quiet    = false;
  ac.next.turbo    = false;
  ac.next.econo    = false;
  ac.next.filter   = false;
  ac.next.clean    = false;
  ac.next.beep     = false;
  ac.next.sleep    = -1;
  ac.next.clock    = -1;

  bool ok = ac.sendAc();
  Serial.printf("[LIB] %s | %d°C | %s\n", nyala ? "ON " : "OFF", suhu, ok ? "terkirim" : "GAGAL");
}

void setup() {
  const int relayPins[] = {25, 26, 27, 33};
  for (int p : relayPins) {
    pinMode(p, OUTPUT);
    digitalWrite(p, HIGH);
  }

  Serial.begin(115200);
  delay(400);
  irsend.begin();

  Serial.println();
  Serial.println("=== IR KIRIM v3 | GPIO 19 | GREE YAW1F + RAW ===");
  Serial.println("  r  = kirim RAW hasil scan (ON 19C)   <-- coba ini dulu");
  Serial.println("  1  = ON lewat library");
  Serial.println("  0  = OFF lewat library");
  Serial.println("  +  = suhu naik (library)");
  Serial.println("  -  = suhu turun (library)");
  Serial.println();
}

void loop() {
  if (Serial.available()) {
    char c = Serial.read();
    if (c == 'r' || c == 'R') {
      kirimRaw();
    } else if (c == '1') {
      kirimLibrary(true, suhu);
    } else if (c == '0') {
      kirimLibrary(false, suhu);
    } else if (c == '+') {
      suhu = min(suhu + 1, 30);
      Serial.printf("Suhu: %d°C\n", suhu);
      kirimLibrary(true, suhu);
    } else if (c == '-') {
      suhu = max(suhu - 1, 16);
      Serial.printf("Suhu: %d°C\n", suhu);
      kirimLibrary(true, suhu);
    }
  }
}