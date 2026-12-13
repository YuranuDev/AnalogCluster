#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Assetto Corsa → AnalogCluster テレメトリーブリッジ

ゲームPC (Windows) で実行し、Assetto Corsa の共有メモリ (acpmf_physics / acpmf_graphics / acpmf_static)
を読んで、クラスターPCへ UDP (JSON) で送信する。Python 3.8 以降の標準ライブラリのみで動作。

    python ac_bridge.py                              # クラスターを自動で探して送る (既定)
    python ac_bridge.py --host 192.168.1.50          # クラスターPCを指定
    python ac_bridge.py --dump                       # 送らずに読み取り値を表示 (動作確認用)

送信内容 (docs/telemetry-protocol.md):
    speed / rpm / gear / fuel(%) / intakePressure(kPa, ターボ車のみ) と、車名・最高回転
ピットリミッター・タイヤ空気圧低下 (14 psi 未満) の表示灯も送る。
Assetto Corsa の共有メモリには水温・吸気温・ライト・エンジン警告などがないため、これらは「非対応」として通知する。
"""

import argparse
import ctypes
import json
import socket
import sys
import time

PROTO = "acl-telemetry"
DEFAULT_PORT = 47610

c_int = ctypes.c_int
c_float = ctypes.c_float
c_wchar = ctypes.c_wchar  # Windows では 2 バイト (AC 側の wchar_t と同じ)


# --------------------------------------------------------------------------
# 共有メモリの構造体 (Assetto Corsa 公式 Shared Memory Reference に準拠)
# 必要な先頭部分だけを定義している。AC 側は #pragma pack(4)。
# --------------------------------------------------------------------------
class Physics(ctypes.Structure):
    _pack_ = 4
    _fields_ = [
        ("packetId", c_int),
        ("gas", c_float),
        ("brake", c_float),
        ("fuel", c_float),            # 残量 (L)
        ("gear", c_int),              # 0=R, 1=N, 2=1速 ...
        ("rpms", c_int),
        ("steerAngle", c_float),
        ("speedKmh", c_float),
        ("velocity", c_float * 3),
        ("accG", c_float * 3),
        ("wheelSlip", c_float * 4),
        ("wheelLoad", c_float * 4),
        ("wheelsPressure", c_float * 4),
        ("wheelAngularSpeed", c_float * 4),
        ("tyreWear", c_float * 4),
        ("tyreDirtyLevel", c_float * 4),
        ("tyreCoreTemperature", c_float * 4),
        ("camberRAD", c_float * 4),
        ("suspensionTravel", c_float * 4),
        ("drs", c_float),
        ("tc", c_float),
        ("heading", c_float),
        ("pitch", c_float),
        ("roll", c_float),
        ("cgHeight", c_float),
        ("carDamage", c_float * 5),
        ("numberOfTyresOut", c_int),
        ("pitLimiterOn", c_int),
        ("abs", c_float),
        ("kersCharge", c_float),
        ("kersInput", c_float),
        ("autoShifterOn", c_int),
        ("rideHeight", c_float * 2),
        ("turboBoost", c_float),      # 過給圧 (bar, ゲージ圧)
        ("ballast", c_float),
        ("airDensity", c_float),
        ("airTemp", c_float),
        ("roadTemp", c_float),
    ]


class Graphics(ctypes.Structure):
    _pack_ = 4
    _fields_ = [
        ("packetId", c_int),
        ("status", c_int),            # 0=OFF, 1=REPLAY, 2=LIVE, 3=PAUSE
        ("session", c_int),
    ]


class Static(ctypes.Structure):
    _pack_ = 4
    _fields_ = [
        ("smVersion", c_wchar * 15),
        ("acVersion", c_wchar * 15),
        ("numberOfSessions", c_int),
        ("numCars", c_int),
        ("carModel", c_wchar * 33),
        ("track", c_wchar * 33),
        ("playerName", c_wchar * 33),
        ("playerSurname", c_wchar * 33),
        ("playerNick", c_wchar * 33),
        ("sectorCount", c_int),
        ("maxTorque", c_float),
        ("maxPower", c_float),
        ("maxRpm", c_int),
        ("maxFuel", c_float),
        ("suspensionMaxTravel", c_float * 4),
        ("tyreRadius", c_float * 4),
        ("maxTurboBoost", c_float),
    ]


STATUS_NAMES = {0: "menu", 1: "replay", 2: "live", 3: "paused"}


class SharedPage:
    """AC が作成した名前付き共有メモリを「開くだけ」で読む。

    mmap(tagname=...) は領域が無いと新規作成してしまい、AC より先に起動したときに
    AC 側と異なるサイズの領域ができる恐れがあるため、OpenFileMappingW を使う。
    """

    FILE_MAP_READ = 0x0004

    def __init__(self, tag, struct_type):
        self.tag = tag
        self.struct_type = struct_type
        self.size = ctypes.sizeof(struct_type)
        self.handle = None
        self.addr = None
        k32 = ctypes.WinDLL("kernel32", use_last_error=True)
        self._open = k32.OpenFileMappingW
        self._open.restype = ctypes.c_void_p
        self._open.argtypes = [ctypes.c_uint32, ctypes.c_int, ctypes.c_wchar_p]
        self._map = k32.MapViewOfFile
        self._map.restype = ctypes.c_void_p
        self._map.argtypes = [ctypes.c_void_p, ctypes.c_uint32, ctypes.c_uint32, ctypes.c_uint32, ctypes.c_size_t]
        self._unmap = k32.UnmapViewOfFile
        self._unmap.argtypes = [ctypes.c_void_p]
        self._close = k32.CloseHandle
        self._close.argtypes = [ctypes.c_void_p]

    def try_open(self):
        if self.addr:
            return True
        h = self._open(self.FILE_MAP_READ, 0, self.tag)
        if not h:
            return False  # AC がまだ起動していない
        a = self._map(h, self.FILE_MAP_READ, 0, 0, self.size)
        if not a:
            self._close(h)
            return False
        self.handle, self.addr = h, a
        return True

    def read(self):
        return self.struct_type.from_buffer_copy(ctypes.string_at(self.addr, self.size))

    def close(self):
        if self.addr:
            self._unmap(self.addr)
        if self.handle:
            self._close(self.handle)
        self.addr = self.handle = None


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


# --------------------------------------------------------------------------
def build_packet(seq, phys, gfx, stat, stalled):
    status = STATUS_NAMES.get(gfx.status, "menu")
    state = status
    if status == "live" and stalled:
        state = "paused"  # LIVE 表示でも物理が止まっている (ロード中・ウィンドウ切替など)

    has_turbo = stat.maxTurboBoost > 0.0
    caps = ["speed", "rpm", "gear", "pitLimiter", "tirePressure"]
    if stat.maxFuel > 0.0:
        caps.append("fuel")
    if has_turbo:
        caps.append("intakePressure")

    pkt = {
        "proto": PROTO,
        "v": 1,
        "src": "ac-bridge",
        "seq": seq,
        "state": state,
        "caps": caps,
    }
    if state == "live":
        d = {
            "speed": round(max(0.0, phys.speedKmh), 2),
            "rpm": int(phys.rpms),
            "gear": int(phys.gear) - 1,  # 0=R,1=N,2=1速 → -1,0,1
        }
        if stat.maxFuel > 0.0:
            d["fuel"] = round(max(0.0, min(100.0, phys.fuel / stat.maxFuel * 100.0)), 1)
        if has_turbo:
            d["intakePressure"] = round(phys.turboBoost * 100.0, 1)  # bar → kPa
        d["pitLimiter"] = 1 if phys.pitLimiterOn else 0
        # パンク・極端な低圧 (psi)。AC では通常 20～35 psi
        d["tirePressure"] = 1 if min(phys.wheelsPressure) < 14.0 else 0
        pkt["d"] = d
    return pkt


def build_meta(stat):
    meta = {
        "vehicle": stat.carModel,
        "track": stat.track,
        # 60fps 前提。ゲームが重くなっても誤検出しないよう余裕を持たせる
        "timeouts": {"speed": 500, "rpm": 500, "gear": 1000, "intakePressure": 500, "fuel": 3000},
    }
    if stat.maxRpm > 0:
        meta["maxRpm"] = int(stat.maxRpm)
    return meta


def main():
    ap = argparse.ArgumentParser(description="Assetto Corsa → AnalogCluster telemetry bridge")
    ap.add_argument("--host", default="auto",
                    help="クラスターPCのIPアドレス (既定 auto: LAN 内を自動で探す)")
    ap.add_argument("--port", type=int, default=DEFAULT_PORT, help="送信先 UDP ポート (既定 47610)")
    ap.add_argument("--rate", type=float, default=60.0, help="送信レート Hz (既定 60)")
    ap.add_argument("--dump", action="store_true", help="送信せず値を表示する (構造体の確認用)")
    args = ap.parse_args()

    if sys.platform != "win32":
        print("このブリッジは Assetto Corsa を動かす Windows PC で実行してください。", file=sys.stderr)
        return 1

    physics = SharedPage("Local\\acpmf_physics", Physics)
    graphics = SharedPage("Local\\acpmf_graphics", Graphics)
    static = SharedPage("Local\\acpmf_static", Static)

    sock = None
    if not args.dump:
        sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        sock.setsockopt(socket.SOL_SOCKET, socket.SO_BROADCAST, 1)
        sock.bind(("", 0))
    disc = Discovery(sock, args.port, args.host, "ac-bridge") if sock else None

    def send(obj):
        dest = disc.destination()
        if dest:
            try:
                sock.sendto(json.dumps(obj, separators=(",", ":")).encode("utf-8"), dest)
            except OSError:
                pass

    interval = 1.0 / max(1.0, args.rate)
    seq = 0
    last_packet_id = None
    last_packet_change = time.monotonic()
    last_meta = 0.0
    last_dump = 0.0

    print(f"ac_bridge: {'dump mode' if args.dump else f'{disc.describe()} / {args.rate:.0f} Hz'}"
          " (Ctrl+C で終了)")
    try:
        next_t = time.monotonic()
        while True:
            now = time.monotonic()
            if not (physics.try_open() and graphics.try_open() and static.try_open()):
                # AC 未起動: 待機中であることだけ知らせる
                seq += 1
                if args.dump:
                    if now - last_dump >= 1.0:
                        last_dump = now
                        print("Assetto Corsa の共有メモリを待っています...")
                else:
                    disc.poll()
                    send({"proto": PROTO, "v": 1, "src": "ac-bridge", "seq": seq, "state": "menu"})
                time.sleep(1.0)
                next_t = time.monotonic()
                continue

            phys = physics.read()
            gfx = graphics.read()
            stat = static.read()

            if phys.packetId != last_packet_id:
                last_packet_id = phys.packetId
                last_packet_change = now
            stalled = (now - last_packet_change) > 0.5

            seq += 1
            pkt = build_packet(seq, phys, gfx, stat, stalled)
            if now - last_meta >= 1.0:
                pkt["meta"] = build_meta(stat)
                last_meta = now

            if args.dump:
                if now - last_dump >= 0.25:
                    last_dump = now
                    print(f"[{pkt['state']:7}] car={stat.carModel!r} maxRpm={stat.maxRpm} "
                          f"maxFuel={stat.maxFuel:.1f}L maxBoost={stat.maxTurboBoost:.2f} | "
                          f"speed={phys.speedKmh:6.1f} rpm={phys.rpms:5d} gear={phys.gear} "
                          f"fuel={phys.fuel:5.1f}L boost={phys.turboBoost:5.2f}bar pkt={phys.packetId}")
            else:
                disc.poll()
                send(pkt)

            next_t += interval
            delay = next_t - time.monotonic()
            if delay > 0:
                time.sleep(delay)
            else:
                next_t = time.monotonic()  # 遅れたら追いつこうとせず仕切り直す
    except KeyboardInterrupt:
        pass
    finally:
        if sock:
            # 終了を明示 (クラスター側はすぐに NO SIGNAL 表示へ)
            try:
                send({"proto": PROTO, "v": 1, "src": "ac-bridge", "seq": seq + 1, "state": "offline"})
            except OSError:
                pass
            sock.close()
        physics.close()
        graphics.close()
        static.close()
    return 0


if __name__ == "__main__":
    sys.exit(main())
