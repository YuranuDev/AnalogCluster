#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
ネットワーク受信の動作確認用。ゲームも車もなしで、テレメトリーパケットを送る。

    python send_test.py --host 192.168.1.50
    python send_test.py --profile ac       # アセコル相当 (水温など非対応)
    python send_test.py --pause-every 20   # 20 秒ごとに 5 秒ポーズ状態を送る
"""

import argparse
import json
import math
import socket
import time

PROTO = "acl-telemetry"


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--host", default="127.0.0.1")
    ap.add_argument("--port", type=int, default=47610)
    ap.add_argument("--rate", type=float, default=60.0)
    ap.add_argument("--profile", choices=["full", "ac"], default="full")
    ap.add_argument("--pause-every", type=float, default=0.0)
    args = ap.parse_args()

    caps = ["speed", "rpm", "gear", "fuel", "intakePressure"]
    if args.profile == "full":
        caps += ["coolant", "intakeAirTemp", "headlight", "turnLeft", "turnRight", "highBeam", "checkEngine",
                 "oilPressure", "batteryVoltage", "abs", "traction", "parkingBrake", "seatbelt", "door", "tirePressure"]
    else:
        caps += ["pitLimiter", "tirePressure"]

    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    sock.setsockopt(socket.SOL_SOCKET, socket.SO_BROADCAST, 1)
    target = (args.host, args.port)
    t0 = time.monotonic()
    seq = 0
    last_meta = 0.0
    print(f"sending to {target[0]}:{target[1]} ({args.profile})  Ctrl+C で終了")
    try:
        while True:
            t = time.monotonic() - t0
            seq += 1
            state = "live"
            if args.pause_every > 0 and (t % args.pause_every) > args.pause_every - 5.0:
                state = "paused"
            phase = (t % 12.0) / 12.0
            rpm = 900 + 6800 * abs(math.sin(phase * math.pi * 3))
            gear = 1 + int(phase * 5)
            pkt = {"proto": PROTO, "v": 1, "src": "send-test", "seq": seq, "state": state, "caps": caps,
                   "d": {
                       "speed": round(phase * 170, 1),
                       "rpm": int(rpm),
                       "gear": gear,
                       "fuel": round(60 - (t / 60.0) % 50, 1),
                       "intakePressure": round(-60 + 150 * max(0.0, math.sin(phase * math.pi * 3)), 1),
                       "coolant": 88.0,
                       "intakeAirTemp": 35.0,
                       "headlight": 0,
                       "turnLeft": 1 if (t % 10) < 3 else 0,
                       "turnRight": 0,
                       "highBeam": 1 if phase > 0.7 else 0,
                       "checkEngine": 1 if (t % 30) > 25 else 0,
                       "oilPressure": 0,
                       "batteryVoltage": 14.1,
                       "abs": 0,
                       "traction": 1 if gear <= 2 and rpm > 5000 else 0,
                       "parkingBrake": 1 if phase < 0.05 else 0,
                       "seatbelt": 1 if t < 8 else 0,
                       "door": 0,
                       "tirePressure": 0,
                       "pitLimiter": 0,
                   }}
            pkt["d"] = {k: v for k, v in pkt["d"].items() if k in caps}
            if time.monotonic() - last_meta > 1.0:
                pkt["meta"] = {"vehicle": "send_test.py", "maxRpm": 8000}
                last_meta = time.monotonic()
            sock.sendto(json.dumps(pkt, separators=(",", ":")).encode(), target)
            time.sleep(1.0 / args.rate)
    except KeyboardInterrupt:
        pass


if __name__ == "__main__":
    main()
