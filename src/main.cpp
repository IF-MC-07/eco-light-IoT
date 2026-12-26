#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include "config.h"
#include "relay_control.h"
#include "pzem_monitor.h"
#include "ac_control.h"

WiFiClient espClient;
PubSubClient mqttClient(espClient);

unsigned long lastWiFiRetry = 0;
unsigned long lastMQTTRetry = 0;
unsigned long lastEnergyPublish = 0;

// true setelah ESP32 menerima minimal satu perintah AC sejak boot.
// Sebelum itu, status AC dilaporkan sebagai null supaya TIDAK menimpa data di database
// (IR bersifat satu arah: ESP32 tidak bisa membaca kondisi AC yang sebenarnya).
bool acKnown = false;

String getISO8601Time() {
    time_t now;
    time(&now);
    struct tm timeinfo;
    if (!getLocalTime(&timeinfo)) {
        return "1970-01-01T00:00:00Z";
    }
    char buf[64];
    strftime(buf, sizeof(buf), "%Y-%m-%dT%H:%M:%SZ", &timeinfo);
    return String(buf);
}

const char* describeMqttState(int rc) {
    switch (rc) {
        case -4: return "timeout (broker tidak merespons)";
        case -3: return "koneksi terputus";
        case -2: return "gagal konek (IP broker salah / firewall / beda jaringan)";
        case -1: return "terputus";
        case 1:  return "versi protokol ditolak";
        case 2:  return "client ID ditolak";
        case 3:  return "broker tidak tersedia";
        case 4:  return "username/password salah";
        case 5:  return "tidak diizinkan (broker butuh username/password)";
        default: return "tidak diketahui";
    }
}

void connectWiFi() {
    if (WiFi.status() == WL_CONNECTED) return;

    Serial.print("[WiFi] Menghubungkan ke SSID: ");
    Serial.println(WIFI_SSID);
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASS);

    unsigned long startAttemptTime = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - startAttemptTime < WIFI_TIMEOUT_MS) {
        delay(500);
        Serial.print(".");
    }
    Serial.println();

    if (WiFi.status() == WL_CONNECTED) {
        Serial.print("[WiFi] Terhubung! IP ESP32: ");
        Serial.println(WiFi.localIP());
        configTime(0, 0, "pool.ntp.org", "time.nist.gov");
    } else {
        Serial.println("[WiFi] Gagal terhubung (Timeout). Lanjut eksekusi...");
    }
}

int getRelayPin(int channel) {
    switch (channel) {
        case 1: return RELAY_CH1_PIN;
        case 2: return RELAY_CH2_PIN;
        case 3: return RELAY_CH3_PIN;
        case 4: return RELAY_CH4_PIN;
        default: return -1;
    }
}

void publishRelayStatus(int channel, bool state) {
    if (!mqttClient.connected()) return;

    StaticJsonDocument<128> doc;
    doc["room_id"] = ROOM_ID;
    doc["channel"] = channel;
    doc["status"] = state ? "on" : "off";
    doc["timestamp"] = getISO8601Time();

    String payload;
    serializeJson(doc, payload);
    mqttClient.publish(TOPIC_PUBLISH_RELAY, payload.c_str());

    Serial.print("[MQTT] Relay Status Published -> ");
    Serial.println(payload);
}

// Status lengkap (lampu + AC). Backend memakai pesan ini untuk sync light_controls & ac_controls.
String buildFullStatusPayload() {
    StaticJsonDocument<512> doc;
    doc["room_id"] = ROOM_ID;

    JsonArray lights = doc.createNestedArray("lights");
    for (int i = 1; i <= 4; i++) {
        JsonObject light = lights.createNestedObject();
        light["relay_channel"] = i;
        light["status"] = getRelayStatus(i) ? "on" : "off";
    }

    if (acKnown) {
        doc["ac_status"] = acPower ? "on" : "off";
        doc["temperature"] = acTemp;  // set-point, bukan suhu ruangan
    } else {
        doc["ac_status"] = (char*)NULL;
        doc["temperature"] = (char*)NULL;
    }

    String payload;
    serializeJson(doc, payload);
    return payload;
}

void publishStatusResponse() {
    if (!mqttClient.connected()) return;
    String statusPayload = buildFullStatusPayload();
    mqttClient.publish(TOPIC_PUBLISH_STATUS, statusPayload.c_str());
    Serial.print("[MQTT] status/response -> ");
    Serial.println(statusPayload);
}

void on_message(char* topic, byte* payload, unsigned int length) {
    String topicStr = String(topic);
    String payloadStr = "";
    for (unsigned int i = 0; i < length; i++) {
        payloadStr += (char)payload[i];
    }

    Serial.print("[MQTT] Pesan masuk | topic=");
    Serial.print(topicStr);
    Serial.print(" | payload=");
    Serial.println(payloadStr);

    if (topicStr.startsWith("devices/" ROOM_ID "/light/")) {
        int lastSlash = topicStr.lastIndexOf('/');
        if (lastSlash != -1) {
            String chStr = topicStr.substring(lastSlash + 1);
            int channel = chStr.toInt();

            StaticJsonDocument<384> doc;
            DeserializationError error = deserializeJson(doc, payloadStr);
            if (!error) {
                const char* command = doc["command"];
                if (command && channel >= 1 && channel <= 4) {
                    String cmdStr = String(command);
                    cmdStr.toLowerCase();
                    bool stateToSet = (cmdStr == "on");
                    setRelay(channel, stateToSet);
                    publishRelayStatus(channel, stateToSet);
                    int pin = getRelayPin(channel);

                    Serial.print("[RELAY] Channel ");
                    Serial.print(channel);
                    Serial.print(" -> ");
                    Serial.print(stateToSet ? "ON" : "OFF");
                    Serial.print(" (GPIO");
                    Serial.print(pin);
                    Serial.println(")");

                    publishStatusResponse();
                }
            } else {
                Serial.print("[RELAY] JSON tidak valid: ");
                Serial.println(error.c_str());
            }
        }
    } else if (topicStr == TOPIC_SUBSCRIBE_AC) {
        StaticJsonDocument<384> doc;
        DeserializationError error = deserializeJson(doc, payloadStr);
        if (!error) {
            bool power = false;
            bool hasPower = false;

            // Format lama: {"command":"on"|"off","temperature":22}
            if (doc["command"].is<const char*>()) {
                String cmdStr = String(doc["command"].as<const char*>());
                cmdStr.toLowerCase();
                power = (cmdStr == "on");
                hasPower = true;
            }
            // Format backend sekarang: {"power":true,"temp":22}
            else if (doc.containsKey("power")) {
                power = doc["power"].as<bool>();
                hasPower = true;
            }

            if (hasPower) {
                float requestedTemp = AC_DEFAULT_TEMP;
                if (!doc["temperature"].isNull()) {
                    requestedTemp = doc["temperature"].as<float>();
                } else if (!doc["temp"].isNull()) {
                    requestedTemp = doc["temp"].as<float>();
                }

                // Saat OFF, pertahankan set-point terakhir
                float tempToUse = power ? requestedTemp : acTemp;

                setAC(power, tempToUse);
                acKnown = true;

                Serial.print("[AC] ");
                Serial.print(power ? "ON" : "OFF");
                Serial.print(" | set-point ");
                Serial.print(acTemp, 0);
                Serial.print(" C | mode=");
                Serial.println(AC_MODE == AC_MODE_IR ? "IR" : "RELAY");

                publishStatusResponse();
            } else {
                Serial.println("[AC] Payload tanpa command/power — diabaikan");
            }
        } else {
            Serial.print("[AC] JSON tidak valid: ");
            Serial.println(error.c_str());
        }
    } else if (topicStr == TOPIC_SUBSCRIBE_STATUS) {
        publishStatusResponse();
    }
}

void connectMQTT() {
    if (mqttClient.connected()) return;

    Serial.print("[MQTT] Menghubungkan ke broker ");
    Serial.print(MQTT_BROKER);
    Serial.print(":");
    Serial.println(MQTT_PORT);
    String clientId = "ESP32Client-" + String(ROOM_ID);

    bool connected;
    if (strlen(MQTT_USER) > 0) {
        connected = mqttClient.connect(clientId.c_str(), MQTT_USER, MQTT_PASS);
    } else {
        connected = mqttClient.connect(clientId.c_str());
    }

    if (connected) {
        Serial.println("[MQTT] Terhubung!");

        // Subscribe DULU, baru umumkan online
        mqttClient.subscribe(TOPIC_SUBSCRIBE_LIGHT);
        mqttClient.subscribe(TOPIC_SUBSCRIBE_AC);
        mqttClient.subscribe(TOPIC_SUBSCRIBE_STATUS);
        Serial.print("[MQTT] Subscribe: ");
        Serial.println(TOPIC_SUBSCRIBE_LIGHT);
        Serial.print("[MQTT] Subscribe: ");
        Serial.println(TOPIC_SUBSCRIBE_AC);
        Serial.print("[MQTT] Subscribe: ");
        Serial.println(TOPIC_SUBSCRIBE_STATUS);

        StaticJsonDocument<256> doc;
        doc["room_id"] = ROOM_ID;
        doc["status"] = "online";
        doc["timestamp"] = getISO8601Time();

        String onlinePayload;
        serializeJson(doc, onlinePayload);
        mqttClient.publish(TOPIC_PUBLISH_ONLINE, onlinePayload.c_str());
    } else {
        int rc = mqttClient.state();
        Serial.print("[MQTT] Gagal terhubung, rc=");
        Serial.print(rc);
        Serial.print(" -> ");
        Serial.println(describeMqttState(rc));
    }
}

void setup() {
    Serial.begin(115200);
    delay(1000);

    Serial.println();
    Serial.println("=== Eco-Light ESP32 ===");
    Serial.print("ROOM_ID : ");
    Serial.println(ROOM_ID);
    Serial.print("AC mode : ");
    Serial.println(AC_MODE == AC_MODE_IR ? "IR" : "RELAY (uji)");

    initRelays();
    initPZEM();
    initAC();

    mqttClient.setServer(MQTT_BROKER, MQTT_PORT);
    mqttClient.setCallback(on_message);
    mqttClient.setBufferSize(1024);
    mqttClient.setKeepAlive(30);

    connectWiFi();
    if (WiFi.status() == WL_CONNECTED) {
        connectMQTT();
    }
}

void loop() {
    unsigned long currentMillis = millis();

    if (WiFi.status() != WL_CONNECTED) {
        if (currentMillis - lastWiFiRetry >= MQTT_RECONNECT_INTERVAL_MS) {
            connectWiFi();
            lastWiFiRetry = millis();
        }
    } else {
        if (!mqttClient.connected()) {
            if (currentMillis - lastMQTTRetry >= MQTT_RECONNECT_INTERVAL_MS) {
                lastMQTTRetry = currentMillis;
                connectMQTT();
            }
        } else {
            mqttClient.loop();
        }
    }

    if (currentMillis - lastEnergyPublish >= ENERGY_PUBLISH_INTERVAL_MS) {
        lastEnergyPublish = currentMillis;

        float v = 0.0, i = 0.0, p = 0.0, e = 0.0, f = 0.0, pf = 0.0;
        bool pzemOk = readPZEM(v, i, p, e, f, pf);

        if (!pzemOk) {
            Serial.println("[PZEM] GAGAL baca. Cek kabel RX/TX, catu 5V, dan tegangan AC ke PZEM.");
        } else {
            Serial.print("[PZEM] voltage:");
            Serial.print(v, 1);
            Serial.print(" current:");
            Serial.print(i, 2);
            Serial.print(" power:");
            Serial.println(p, 1);

            if (mqttClient.connected()) {
                StaticJsonDocument<256> doc;
                doc["room_id"] = ROOM_ID;
                doc["voltage"] = v;
                doc["current"] = i;
                doc["power"] = p;
                doc["energy"] = e;
                doc["frequency"] = f;
                doc["pf"] = pf;
                doc["timestamp"] = getISO8601Time();

                String payload;
                serializeJson(doc, payload);
                mqttClient.publish(TOPIC_PUBLISH_ENERGY, payload.c_str());
                Serial.print("[ENERGY] Published to ");
                Serial.println(TOPIC_PUBLISH_ENERGY);
            }
        }
    }
}