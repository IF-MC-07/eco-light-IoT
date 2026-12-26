"""
sim_esp32.py - Simulator ESP32 Eco-Light (TANPA alat).

Meniru perilaku firmware main.cpp pada sisi MQTT:
  - subscribe devices/<ROOM>/light/+ , devices/<ROOM>/ac , devices/<ROOM>/status/request
  - saat menerima perintah lampu/AC -> ubah state internal -> publish status/response
  - status AC bernilai null sampai ada perintah AC pertama (sama seperti firmware: acKnown)

TIDAK mengirim data energi (agar tabel energy_logs tidak tercemar data palsu).
TIDAK mengumumkan "online" kecuali diberi --announce (karena backend memicu
boot_recovery saat menerima status/online).

Pemakaian:
  pip install paho-mqtt
  python sim_esp32.py --broker 127.0.0.1 --room ROM-1464452b
Opsi: --user USER --password PASS  (jika broker memakai autentikasi)
"""
import argparse
import json
import time
import paho.mqtt.client as mqtt


def build_client(client_id):
    try:  # paho-mqtt >= 2.0
        return mqtt.Client(mqtt.CallbackAPIVersion.VERSION2, client_id=client_id)
    except AttributeError:  # paho-mqtt 1.x
        return mqtt.Client(client_id=client_id)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--broker", default="127.0.0.1")
    ap.add_argument("--port", type=int, default=1883)
    ap.add_argument("--room", default="ROM-1464452b")
    ap.add_argument("--user", default="")
    ap.add_argument("--password", default="")
    ap.add_argument("--announce", action="store_true",
                    help="publish status/online saat terhubung (memicu boot_recovery di backend)")
    args = ap.parse_args()

    room = args.room
    state = {
        "ac_known": False,
        "ac_power": False,
        "ac_temp": 24.0,
        "lights": {1: "off", 2: "off", 3: "off", 4: "off"},
    }

    def status_payload():
        p = {
            "room_id": room,
            "lights": [{"relay_channel": c, "status": s} for c, s in state["lights"].items()],
        }
        if state["ac_known"]:
            p["ac_status"] = "on" if state["ac_power"] else "off"
            p["temperature"] = state["ac_temp"]
        else:
            p["ac_status"] = None
            p["temperature"] = None
        return json.dumps(p)

    def publish_status(client):
        client.publish(f"devices/{room}/status/response", status_payload())
        print(f"  -> status/response {status_payload()}")

    def on_connect(client, userdata, *rest):
        client.subscribe([
            (f"devices/{room}/light/+", 0),
            (f"devices/{room}/ac", 0),
            (f"devices/{room}/status/request", 0),
        ])
        print(f"[SIM] Terhubung ke broker, room={room}. Menunggu perintah (Ctrl+C untuk berhenti)...")
        if args.announce:
            client.publish(f"devices/{room}/status/online",
                           json.dumps({"room_id": room, "status": "online"}))

    def on_message(client, userdata, msg):
        raw = msg.payload.decode(errors="replace")
        print(f"[SIM] {time.strftime('%H:%M:%S')} masuk | {msg.topic} | {raw}")
        try:
            d = json.loads(raw) if raw else {}
        except json.JSONDecodeError as e:
            print(f"  ! JSON tidak valid: {e}")
            return

        if msg.topic.endswith("/ac"):
            power = None
            if isinstance(d.get("command"), str):          # format lama/backend: {"command":"ON"}
                power = d["command"].lower() == "on"
            elif "power" in d:                              # format: {"power":true,"temp":22}
                power = bool(d["power"])
            if power is None:
                print("  ! payload AC tanpa command/power - diabaikan")
                return
            temp = d.get("temperature", d.get("temp"))
            if power and temp is not None:
                t = float(temp)
                state["ac_temp"] = t if 16 <= t <= 30 else 24.0   # sama dengan AC_MIN/MAX_TEMP firmware
            state["ac_power"] = power
            state["ac_known"] = True
            print(f"  [AC] {'ON' if power else 'OFF'} | set-point {state['ac_temp']:.0f} C | mode=SIMULASI")
        elif "/light/" in msg.topic:
            try:
                ch = int(msg.topic.rsplit("/", 1)[1])
            except ValueError:
                return
            if ch in state["lights"] and isinstance(d.get("command"), str):
                state["lights"][ch] = d["command"].lower()
                print(f"  [RELAY] channel {ch} -> {state['lights'][ch].upper()}")
        # topik status/request atau perintah lain: tetap balas status
        publish_status(client)

    cl = build_client(f"sim-esp32-{room}")
    if args.user:
        cl.username_pw_set(args.user, args.password)
    cl.on_connect = on_connect
    cl.on_message = on_message
    cl.connect(args.broker, args.port, keepalive=30)
    try:
        cl.loop_forever()
    except KeyboardInterrupt:
        print("\n[SIM] Berhenti.")


if __name__ == "__main__":
    main()