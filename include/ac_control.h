#ifndef AC_CONTROL_H
#define AC_CONTROL_H

#include <Arduino.h>
#include "config.h"

#if AC_MODE == AC_MODE_IR
  #include <IRremoteESP8266.h>
  #include <IRac.h>
  static IRac irac(AC_IR_LED_PIN);
#endif

// State AC yang diketahui firmware (dilaporkan ke backend lewat status/response).
// "acTemp" adalah SET-POINT terakhir, bukan suhu ruangan terukur, karena backend
// menyimpannya ke kolom ac_controls.temperature_setting.
static bool  acPower = false;
static float acTemp  = AC_DEFAULT_TEMP;

inline void initAC() {
#if AC_MODE == AC_MODE_RELAY
    pinMode(AC_RELAY_PIN, OUTPUT);
    digitalWrite(AC_RELAY_PIN, HIGH);   // Active LOW -> HIGH = OFF
#endif
    acPower = false;
    acTemp = AC_DEFAULT_TEMP;
}

// Mengembalikan true jika perintah berhasil dieksekusi.
inline bool setAC(bool power, float temp) {
    if (temp < AC_MIN_TEMP || temp > AC_MAX_TEMP) {
        temp = AC_DEFAULT_TEMP;         // nilai di luar rentang aman -> pakai default
    }

#if AC_MODE == AC_MODE_RELAY
    digitalWrite(AC_RELAY_PIN, power ? LOW : HIGH);
#else
    irac.next.protocol = AC_IR_PROTOCOL;
    irac.next.model    = AC_IR_MODEL;
    irac.next.mode     = stdAc::opmode_t::kCool;
    irac.next.celsius  = true;
    irac.next.degrees  = temp;
    irac.next.fanspeed = stdAc::fanspeed_t::kAuto;
    irac.next.swingv   = stdAc::swingv_t::kOff;
    irac.next.swingh   = stdAc::swingh_t::kOff;
    irac.next.quiet    = false;
    irac.next.turbo    = false;
    irac.next.econo    = false;
    irac.next.light    = true;
    irac.next.filter   = false;
    irac.next.clean    = false;
    irac.next.beep     = false;
    irac.next.sleep    = -1;
    irac.next.clock    = -1;
    irac.next.power    = power;
    irac.sendAc();
#endif

    acPower = power;
    acTemp = temp;
    return true;
}

#endif // AC_CONTROL_H