#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
ネットワーク受信の動作確認用。ゲームも車もなしで、テレメトリーパケットを送る。

    python send_test.py                    # クラスターを自動で探す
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


# ---------------------------------------------------------------------------
# 自動探索 (docs/telemetry-protocol.md「自動探索」)
#   LAN にブロードキャストで probe を送り、返事 (announce) をくれたクラスターへユニキャストで送る。
#   返事が途切れたら探し直す。返事が一度も無い場合は 5 秒後からブロードキャストで送る (旧動作)。
# ---------------------------------------------------------------------------
class Discovery:
    PROBE_INTERVAL_SEARCHING = 1.0
    PROBE_INTERVAL_CONNECTED = 2.0
    LOST_AFTER = 7.0
    FALLBACK_AFTER = 5.0

    def __init__(self, sock, port, manual_host=None, src="bridge"):
        self.sock = sock
        self.port = port
        self.manual = None if (not manual_host or manual_host.lower() == "auto") else manual_host
        self.src = src
        self.target = None          # (ip, port)
        self.target_name = ""
        self.last_reply = 0.0
        self.last_probe = 0.0
        self.started = time.monotonic()
        self.sock.setblocking(False)

    @staticmethod
    def _broadcast_addresses():
        addrs = {"255.255.255.255", "127.0.0.1"}
        try:
            for ip in socket.gethostbyname_ex(socket.gethostname())[2]:
                if not ip.startswith("127."):
                    addrs.add(ip.rsplit(".", 1)[0] + ".255")   # /24 を想定したサブネット宛て
        except OSError:
            pass
        return addrs

    def poll(self):
        if self.manual:
            return
        now = time.monotonic()
        # 返事の受信
        while True:
            try:
                data, addr = self.sock.recvfrom(2048)
            except (BlockingIOError, InterruptedError):
                break
            except OSError:
                break   # Windows: 宛先なしの ICMP で ConnectionResetError になることがある
            try:
                msg = json.loads(data.decode("utf-8"))
            except ValueError:
                continue
            if msg.get("proto") != "acl-discover" or msg.get("type") != "announce":
                continue
            target = (addr[0], int(msg.get("port", self.port)))
            if self.target is None or self.target == target or (now - self.last_reply) > self.LOST_AFTER:
                if self.target != target:
                    print(f"クラスターを検出: {msg.get('name', '?')} {target[0]}:{target[1]}")
                self.target = target
                self.target_name = msg.get("name", "")
                self.last_reply = now
        if self.target and now - self.last_reply > self.LOST_AFTER:
            print("クラスターの応答が途絶えました。探し直します")
            self.target = None
        # probe の送信
        interval = self.PROBE_INTERVAL_CONNECTED if self.target else self.PROBE_INTERVAL_SEARCHING
        if now - self.last_probe >= interval:
            self.last_probe = now
            probe = json.dumps({"proto": "acl-discover", "v": 1, "type": "probe", "src": self.src}).encode("utf-8")
            for a in self._broadcast_addresses():
                try:
                    self.sock.sendto(probe, (a, self.port))
                except OSError:
                    pass

    def destination(self):
        """データの送り先。まだ見つからないときは None (送らない)。"""
        if self.manual:
            return (self.manual, self.port)
        if self.target:
            return self.target
        if time.monotonic() - self.started > self.FALLBACK_AFTER:
            return ("255.255.255.255", self.port)
        return None

    def describe(self):
        if self.manual:
            return f"{self.manual}:{self.port} (手動)"
        if self.target:
            return f"{self.target[0]}:{self.target[1]} (自動検出)"
        return "探索中 (ブロードキャスト)"


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--host", default="auto")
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
    sock.bind(("", 0))
    disc = Discovery(sock, args.port, args.host, "send-test")
    t0 = time.monotonic()
    seq = 0
    last_meta = 0.0
    print(f"{disc.describe()} ({args.profile})  Ctrl+C で終了")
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
            disc.poll()
            dest = disc.destination()
            if dest:
                sock.sendto(json.dumps(pkt, separators=(",", ":")).encode(), dest)
            time.sleep(1.0 / args.rate)
    except KeyboardInterrupt:
        pass


if __name__ == "__main__":
    main()
