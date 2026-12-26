#ifndef CONFIG_H
#define CONFIG_H

// ============================================================================
// ECO-LIGHT ESP32 CONFIG
// Tiga nilai yang WAJIB sama dengan sisi software:
//   1. ROOM_ID      -> sama persis dengan room_id di dashboard (contoh ROM-1a2b3c4d)
//   2. MQTT_BROKER  -> IPv4 laptop yang menjalankan Mosquitto (hasil `ipconfig`)
//   3. MQTT_USER/PASS -> sama dengan yang terdaftar di file passwd Mosquitto
// JANGAN commit file ini ke GitHub setelah SSID/password diisi.
// ============================================================================`

// --- WiFi Settings ---
#define WIFI_SSID "Sherina"
#define WIFI_PASS "16november2003"
#define WIFI_TIMEOUT_MS 15000

// --- MQTT Settings ---
#define MQTT_BROKER "192.168.1.11"   // GANTI tiap IP laptop berubah (ipconfig)
#define MQTT_PORT 1883
#define MQTT_USER ""                // kosongkan jika broker allow_anonymous true
#define MQTT_PASS ""

// --- Room (harus sama dengan room_id di database) ---
#define ROOM_ID "ROM-1464452b"

// --- MQTT Topics ---
#define TOPIC_SUBSCRIBE_LIGHT "devices/" ROOM_ID "/light/+"
#define TOPIC_SUBSCRIBE_AC "devices/" ROOM_ID "/ac"
#define TOPIC_SUBSCRIBE_STATUS "devices/" ROOM_ID "/status/request"
#define TOPIC_PUBLISH_ONLINE "devices/" ROOM_ID "/status/online"
#define TOPIC_PUBLISH_STATUS "devices/" ROOM_ID "/status/response"
#define TOPIC_PUBLISH_ENERGY "devices/" ROOM_ID "/energy"
#define TOPIC_PUBLISH_RELAY "devices/" ROOM_ID "/relay/status"

// --- Hardware Pins ---
// Relays (Active LOW)
#define RELAY_CH1_PIN 25 // Zone A
#define RELAY_CH2_PIN 26 // Zone B
#define RELAY_CH3_PIN 27 // Zone C
#define RELAY_CH4_PIN 33 // Zone D

// PZEM-004T (Modbus RTU)
#define PZEM_RX_PIN 16
#define PZEM_TX_PIN 17
#define PZEM_BAUD_RATE 9600

// LDR
#define LDR_PIN 34

// --- AC (Air Conditioner) ---
// Dua mode:
//   AC_MODE_RELAY : tahap uji. Relay (GPIO 32) menyalakan indikator (lampu/kipas/LED)
//                   yang MEWAKILI AC. Jangan hubungkan relay hobi langsung ke kompresor AC.
//   AC_MODE_IR    : AC split sungguhan, dikendalikan lewat IR LED (emulasi remote).
//                   Butuh library IRremoteESP8266 + IR LED di GPIO 14 (via transistor).
#define AC_MODE_RELAY 1
#define AC_MODE_IR 2
#define AC_MODE AC_MODE_IR          // ganti ke AC_MODE_IR setelah modul IR terpasang
#define AC_RELAY_PIN 32             // dipakai jika AC_MODE_RELAY (Active LOW)
#define AC_IR_LED_PIN 14            // dipakai jika AC_MODE_IR
#define AC_IR_PROTOCOL decode_type_t::GREE  // GANTI sesuai merek AC (GREE, PANASONIC_AC, LG, ...)
#define AC_IR_MODEL 1               // model varian protokol; mulai dari 1, ubah jika tidak merespons
#define AC_DEFAULT_TEMP 24
#define AC_MIN_TEMP 16
#define AC_MAX_TEMP 30

// --- Intervals ---
#define ENERGY_PUBLISH_INTERVAL_MS 5000
#define MQTT_RECONNECT_INTERVAL_MS 5000

#endif // CONFIG_H