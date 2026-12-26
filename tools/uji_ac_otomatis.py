"""
uji_ac_otomatis.py - Pengirim perintah AC otomatis untuk pengujian di tangga (tanpa klik dashboard).

Mengirim perintah AC ke broker MQTT dengan format yang sama seperti backend:
  {"command":"ON","room_id":...,"temperature":24,"source":"uji_otomatis","timestamp":...}
lalu menunggu balasan ESP32 di devices/<ROOM>/status/response dan mencatat
waktu (milidetik) dari publish sampai balasan firmware diterima. Hasil disimpan ke CSV.

CATATAN: skrip ini mengukur sisi perangkat lunak (publish -> firmware mengeksekusi -> balasan).
Respons FISIK AC (bunyi "bip", panel unit) dicatat dari VIDEO. Skrip membunyikan beep di laptop
saat perintah dikirim agar momen publish terdengar di rekaman audio.

Contoh:
  pip install paho-mqtt
  python uji_ac_otomatis.py --broker 127.0.0.1 --user U --password P --label jarak_0.5m --mode onoff --cycles 10
  python uji_ac_otomatis.py ... --label suhu --mode suhu --temps 24,26,22,28,20,24
"""
import argparse
import csv
import datetime
import json
import os
import statistics
import threading
import time

import paho.mqtt.client as mqtt

try:
    import winsound  # hanya ada di Windows
except ImportError:
    winsound = None


def beep():
    if winsound:
        try:
            winsound.Beep(1200, 180)
        except Exception:
            pass
    else:
        print("\a", end="", flush=True)


def build_client(client_id):
    try:  # paho-mqtt >= 2.0
        return mqtt.Client(mqtt.CallbackAPIVersion.VERSION2, client_id=client_id)
    except AttributeError:
        return mqtt.Client(client_id=client_id)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--broker", default="127.0.0.1")
    ap.add_argument("--port", type=int, default=1883)
    ap.add_argument("--room", default="ROM-1464452b")
    ap.add_argument("--user", default="")
    ap.add_argument("--password", default="")
    ap.add_argument("--label", default="uji", help="nama uji, mis. jarak_0.5m (dipakai untuk nama file)")
    ap.add_argument("--mode", choices=["onoff", "suhu"], default="onoff")
    ap.add_argument("--cycles", type=int, default=10, help="mode onoff: jumlah siklus (1 siklus = ON lalu OFF)")
    ap.add_argument("--temp", type=float, default=24, help="mode onoff: suhu saat ON")
    ap.add_argument("--temps", default="24,26,22,28,20,24", help="mode suhu: daftar suhu, dipisah koma")
    ap.add_argument("--interval", type=float, default=8.0, help="jeda antar perintah (detik)")
    ap.add_argument("--timeout", type=float, default=3.0, help="batas tunggu balasan firmware (detik)")
    ap.add_argument("--start-delay", type=int, default=15, help="hitung mundur sebelum mulai (detik)")
    args = ap.parse_args()

    # Susun daftar perintah: (nama, command, suhu)
    steps = []
    if args.mode == "onoff":
        for _ in range(args.cycles):
            steps.append(("ON", "ON", args.temp))
            steps.append(("OFF", "OFF", args.temp))
    else:
        for t in args.temps.split(","):
            steps.append((f"SUHU_{t.strip()}", "ON", float(t)))

    topic_cmd = f"devices/{args.room}/ac"
    topic_resp = f"devices/{args.room}/status/response"

    state = {"payload": None, "t": None}
    got = threading.Event()

    def on_connect(client, userdata, *rest):
        client.subscribe([(topic_resp, 0), (f"devices/{args.room}/status/online", 0)])

    def on_message(client, userdata, msg):
        if msg.topic == topic_resp:
            try:
                state["payload"] = json.loads(msg.payload.decode())
            except Exception:
                return
            state["t"] = time.perf_counter()
            got.set()

    cl = build_client("uji-ac-otomatis")
    if args.user:
        cl.username_pw_set(args.user, args.password)
    cl.on_connect = on_connect
    cl.on_message = on_message
    cl.connect(args.broker, args.port, keepalive=30)
    cl.loop_start()
    time.sleep(1.0)

    os.makedirs("hasil_uji", exist_ok=True)
    stamp = datetime.datetime.now().strftime("%Y%m%d_%H%M%S")
    path = os.path.join("hasil_uji", f"AC_{args.label}_{stamp}.csv")
    rows = []

    print(f"\n=== UJI AC '{args.label}' | mode={args.mode} | {len(steps)} perintah | jeda {args.interval}s ===")
    print("Pastikan KY-005 sudah terpasang di tangga dan kamera siap merekam.")
    for s in range(args.start_delay, 0, -1):
        print(f"  mulai dalam {s} detik...", end="\r", flush=True)
        time.sleep(1)
    print(" " * 40)

    ok = 0
    latencies = []
    for i, (name, command, temp) in enumerate(steps, start=1):
        payload = {
            "command": command,
            "room_id": args.room,
            "temperature": temp,
            "source": "uji_otomatis",
            "timestamp": datetime.datetime.now(datetime.timezone.utc).strftime("%Y-%m-%dT%H:%M:%S.%f")[:-3] + "Z",
        }
        got.clear()
        state["payload"] = None
        wall = datetime.datetime.now().strftime("%H:%M:%S.%f")[:-3]
        t0 = time.perf_counter()
        cl.publish(topic_cmd, json.dumps(payload))
        beep()
        print(f"[{i:02d}/{len(steps)}] {wall} KIRIM {name:<8}", end=" ", flush=True)

        latency_ms = None
        verdict = "TIMEOUT"
        deadline = t0 + args.timeout
        while time.perf_counter() < deadline:
            if got.wait(timeout=max(0.0, deadline - time.perf_counter())):
                p = state["payload"] or {}
                st = str(p.get("ac_status") or "").lower()
                tp = p.get("temperature")
                want = "on" if command == "ON" else "off"
                temp_ok = True if command == "OFF" else (tp is not None and abs(float(tp) - temp) < 0.01)
                if st == want and temp_ok:
                    latency_ms = (state["t"] - t0) * 1000.0
                    verdict = "ACK"
                    break
                got.clear()
        if verdict == "ACK":
            ok += 1
            latencies.append(latency_ms)
            print(f"-> ACK firmware {latency_ms:.0f} ms")
        else:
            print("-> TIDAK ADA BALASAN (cek ESP32/WiFi/broker)")
        rows.append([i, name, command, temp, wall, verdict,
                     "" if latency_ms is None else f"{latency_ms:.0f}",
                     "", ""])  # kolom manual: AC merespons? (Y/T), catatan

        if i < len(steps):
            time.sleep(args.interval)

    cl.loop_stop()
    with open(path, "w", newline="", encoding="utf-8-sig") as f:
        w = csv.writer(f)
        w.writerow(["no", "perintah", "command", "suhu", "waktu_kirim", "ack_firmware",
                    "latensi_ms", "AC_merespons_(isi_dari_video:Y/T)", "catatan"])
        w.writerows(rows)

    print("\n=== RINGKASAN ===")
    print(f"ACK firmware : {ok}/{len(steps)} ({100.0 * ok / len(steps):.0f}%)")
    if latencies:
        print(f"Latensi publish->ACK (ms): min {min(latencies):.0f} | rata-rata {statistics.mean(latencies):.0f} | maks {max(latencies):.0f}")
    print(f"File hasil   : {path}")
    print("Kolom 'AC_merespons' diisi manual dari video (Y = AC berbunyi/berubah, T = tidak).")


if __name__ == "__main__":
    main()