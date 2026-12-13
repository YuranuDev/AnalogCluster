#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
実車 (OBD-II / ELM327) → AnalogCluster テレメトリーブリッジ

ELM327 互換アダプター (USB / Bluetooth シリアル) から OBD-II PID を読み、
クラスターへ UDP (JSON) で送信する。クラスターと同じPCで動かす場合は --host 127.0.0.1。

    pip install obd
    python obd_bridge.py                                  # アダプターもクラスターも自動検出
    python obd_bridge.py --serial /dev/ttyUSB0 --host 127.0.0.1
    python obd_bridge.py --list                           # 車両が対応している項目を表示

送信: speed / rpm / coolant / intakePressure (MAP - 大気圧) / intakeAirTemp / fuel /
      checkEngine (MIL) / batteryVoltage (ELM327 の電源電圧)
ギア・ライト・ウインカー・ドアなどは OBD-II の標準 PID にないため「非対応」として通知する。

ELM327 は 1 秒あたり 10～20 PID 程度しか読めないため、回転数・車速・吸気圧を優先して読み、
温度・燃料はゆっくり読む。各信号のタイムアウトもそれに合わせてクラスターへ通知する。
"""

import argparse
import json
import socket
import sys
import threading
import time

try:
    import obd
    from obd import OBDStatus
except ImportError:
    print("python-OBD が必要です:  pip install obd", file=sys.stderr)
    sys.exit(1)

PROTO = "acl-telemetry"
DEFAULT_PORT = 47610
STANDARD_BARO_KPA = 101.3

# (クラスターのキー, OBD コマンド, 単位変換, 読み取り間隔 秒)
FAST = 0.0      # 毎周回
SLOW = 1.0
VERY_SLOW = 5.0


def _kph(r):
    return r.value.to("kph").magnitude


def _rpm(r):
    return r.value.magnitude


def _degc(r):
    return r.value.to("degC").magnitude


def _kpa(r):
    return r.value.to("kilopascal").magnitude


def _percent(r):
    return r.value.magnitude


def _mil(r):
    return 1.0 if r.value.MIL else 0.0


def _volt(r):
    return r.value.to("volt").magnitude


SIGNALS = [
    ("rpm", obd.commands.RPM, _rpm, FAST),
    ("speed", obd.commands.SPEED, _kph, FAST),
    ("intakePressure", obd.commands.INTAKE_PRESSURE, _kpa, FAST),   # 絶対圧。大気圧を引いて送る
    ("coolant", obd.commands.COOLANT_TEMP, _degc, SLOW),
    ("intakeAirTemp", obd.commands.INTAKE_TEMP, _degc, SLOW),
    ("fuel", obd.commands.FUEL_LEVEL, _percent, VERY_SLOW),
    ("checkEngine", obd.commands.STATUS, _mil, VERY_SLOW),          # MIL (エンジン警告灯)
    ("batteryVoltage", obd.commands.ELM_VOLTAGE, _volt, SLOW),      # アダプターの電源電圧 = バッテリー電圧
]

# ELM327 の速度に合わせたタイムアウト (ms)
TIMEOUTS = {"rpm": 1500, "speed": 1500, "intakePressure": 1500,
            "coolant": 6000, "intakeAirTemp": 6000, "fuel": 15000,
            "checkEngine": 15000, "batteryVoltage": 6000}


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


class Poller(threading.Thread):
    """OBD を順番に問い合わせ、最新値を保持する。"""

    def __init__(self, conn, signals, baro_cmd):
        super().__init__(daemon=True)
        self.conn = conn
        self.signals = signals
        self.baro_cmd = baro_cmd
        self.baro_kpa = STANDARD_BARO_KPA
        self.values = {}          # key -> (value, monotonic time)
        self.lock = threading.Lock()
        self.running = True
        self.last_read = {}

    def run(self):
        last_baro = 0.0
        while self.running:
            now = time.monotonic()
            if self.baro_cmd is not None and now - last_baro > 30.0:
                r = self.conn.query(self.baro_cmd)
                if not r.is_null():
                    self.baro_kpa = _kpa(r)
                last_baro = now

            for key, cmd, conv, every in self.signals:
                now = time.monotonic()
                if every > 0 and now - self.last_read.get(key, 0.0) < every:
                    continue
                self.last_read[key] = now
                r = self.conn.query(cmd)
                if r.is_null():
                    continue  # 応答なし: 値を更新しない (クラスター側でタイムアウト → 途絶表示)
                try:
                    v = conv(r)
                except Exception:
                    continue
                if key == "intakePressure":
                    v = v - self.baro_kpa
                with self.lock:
                    self.values[key] = (float(v), time.monotonic())
            if not self.conn.is_connected():
                time.sleep(0.5)

    def snapshot(self, max_age):
        now = time.monotonic()
        with self.lock:
            return {k: round(v, 2) for k, (v, t) in self.values.items() if now - t <= max_age}


def main():
    ap = argparse.ArgumentParser(description="OBD-II (ELM327) → AnalogCluster telemetry bridge")
    ap.add_argument("--serial", default=None, help="シリアルポート (例: /dev/ttyUSB0, COM3)。省略で自動検出")
    ap.add_argument("--baud", type=int, default=None, help="ボーレート (省略で自動)")
    ap.add_argument("--host", default="auto", help="クラスターPCのIPアドレス (既定 auto: 同じPC・LAN 内を自動で探す)")
    ap.add_argument("--port", type=int, default=DEFAULT_PORT, help="送信先 UDP ポート (既定 47610)")
    ap.add_argument("--rate", type=float, default=20.0, help="送信レート Hz (既定 20)")
    ap.add_argument("--vehicle", default="OBD-II", help="クラスターに表示する車両名")
    ap.add_argument("--max-rpm", type=int, default=0, help="レブリミット (指定するとレッドゾーンを自動設定)")
    ap.add_argument("--list", action="store_true", help="対応 PID を表示して終了")
    args = ap.parse_args()

    print("OBD アダプターに接続中...")
    conn = obd.OBD(portstr=args.serial, baudrate=args.baud, fast=False, timeout=0.3)
    if conn.status() != OBDStatus.CAR_CONNECTED:
        print(f"車両に接続できません (状態: {conn.status()})。イグニッションONとアダプターを確認してください。",
              file=sys.stderr)

    supported = [s for s in SIGNALS if conn.supports(s[1])]
    if args.list:
        for key, cmd, _, _ in SIGNALS:
            print(f"{key:16} {cmd.name:20} {'対応' if conn.supports(cmd) else '非対応'}")
        return 0

    baro_cmd = obd.commands.BAROMETRIC_PRESSURE if conn.supports(obd.commands.BAROMETRIC_PRESSURE) else None
    poller = Poller(conn, supported, baro_cmd)
    poller.start()

    caps = [s[0] for s in supported]
    print(f"送信先 {disc.describe()}  対応項目: {', '.join(caps) or 'なし'}")

    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    sock.setsockopt(socket.SOL_SOCKET, socket.SO_BROADCAST, 1)
    sock.bind(("", 0))
    disc = Discovery(sock, args.port, args.host, "obd-bridge")

    def send(obj):
        dest = disc.destination()
        if dest:
            try:
                sock.sendto(json.dumps(obj, separators=(",", ":")).encode("utf-8"), dest)
            except OSError:
                pass
    interval = 1.0 / max(1.0, args.rate)
    seq = 0
    last_meta = 0.0

    try:
        while True:
            now = time.monotonic()
            seq += 1
            connected = conn.status() == OBDStatus.CAR_CONNECTED
            pkt = {"proto": PROTO, "v": 1, "src": "obd-bridge", "seq": seq,
                   "state": "live" if connected else "offline", "caps": caps}
            if connected:
                # 古い値は送らない (クラスター側で途絶として扱わせる)
                pkt["d"] = poller.snapshot(max_age=3.0)
            if now - last_meta >= 1.0:
                meta = {"vehicle": args.vehicle, "timeouts": {k: TIMEOUTS[k] for k in caps}}
                if args.max_rpm > 0:
                    meta["maxRpm"] = args.max_rpm
                pkt["meta"] = meta
                last_meta = now
            disc.poll()
            send(pkt)
            time.sleep(interval)
    except KeyboardInterrupt:
        pass
    finally:
        poller.running = False
        try:
            send({"proto": PROTO, "v": 1, "src": "obd-bridge", "seq": seq + 1, "state": "offline"})
        except OSError:
            pass
        sock.close()
        conn.close()
    return 0


if __name__ == "__main__":
    sys.exit(main())
