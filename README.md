# AnalogCluster

Qt 6 / C++20 / QML で作る、アナログメーターの形を残したモダンなフルデジタル・インストルメントクラスター。

**形はアナログ、表現はモダン。** 細いトラックと値に合わせて伸びる光の帯、中心から浮いた短い針、中央の大きな数字、実車同様のアイコン式警告灯で構成しています。
車両通信なしでも、内蔵シミュレーターで全機能が動作します。

---

## ビルド

必要環境: Qt 6.5 以上 (Core / Gui / Network / Qml / Quick / QuickControls2)、CMake 3.21 以上、Ninja、C++20 対応コンパイラ

ビルドスクリプトは CMake + Ninja を使い、並列ジョブ数は `nproc` です。出力は `build/<release|debug>/`。

### Linux (車載PC・EGLFS)

```bash
sudo apt install ninja-build cmake        # 未導入なら
./build.sh                                # Release
./build.sh --debug --clean                # Debug をクリーンビルド
./build.sh --qt ~/Qt/6.8.0/gcc_64         # Qt の場所を指定 (環境変数 QT_DIR でも可)
./build.sh --run -- --source net          # ビルドして起動 (-- 以降は起動オプション)
./build.sh --install /opt/analog-cluster  # インストール
```

### Windows

```powershell
.\build.ps1 -Qt C:\Qt\6.8.0\msvc2022_64          # 省略時は C:\Qt から最新の Qt 6 を自動検出
.\build.ps1 -Debug -Clean
.\build.ps1 -Deploy                                # windeployqt で Qt の DLL をコピー
.\build.ps1 -Run -AppArgs '--source','net'
```

`build.cmd` から呼んでも同じです (実行ポリシーを気にせず使えます)。
MSVC 版 Qt のときは Visual Studio の開発者環境を、MinGW 版のときは Qt 付属の MinGW を自動で読み込みます。Ninja / CMake が PATH に無ければ Qt 付属のもの (`C:\Qt\Tools`) を使います。
`nproc` が無い環境 (通常の PowerShell) では、同じ値になる論理プロセッサ数を使います。

### 起動

```bash
build/release/analog-cluster              # 描画先は自動判定
build/release/analog-cluster --fullscreen
build/release/analog-cluster --no-startup # 起動アニメーションを省略
```

### 描画先の自動判定 (Linux)

起動時に環境を見て Qt の描画先 (QPA プラットフォーム) を自動で選びます。選ばれた描画先は起動ログに `[display] eglfs - EGLFS / KMS (/dev/dri/card0)` のように出ます。

| 状況 | 描画先 |
|---|---|
| Wayland デスクトップ上で起動 | `wayland` (失敗時 `xcb`) — 通常のウィンドウ |
| X11 デスクトップ上で起動 | `xcb` — 通常のウィンドウ |
| SSH などから起動したが、同じユーザーのデスクトップが動いている | そのデスクトップに表示 |
| デスクトップなし (コンソール・systemd サービス・自動起動) で GPU あり | `eglfs` (KMS で画面に直接描画、常に全画面、カーソル非表示) |
| デスクトップなしで GPU なし | `linuxfb` (ソフトウェア描画。針は簡易表示になります) |

手動で決めたい場合:

```bash
analog-cluster --display eglfs     # auto / desktop / eglfs / linuxfb  (環境変数 CLUSTER_DISPLAY でも可)
QT_QPA_PLATFORM=eglfs analog-cluster   # Qt の標準指定はそのまま優先されます
```

EGLFS / linuxfb で起動するユーザーは `video`・`render`・`input` グループに入っている必要があります (`sudo usermod -aG video,render,input $USER`)。権限が足りない場合は起動ログに警告が出ます。
Windows では OS 標準の描画先をそのまま使います。

### データソースの選択

| 起動オプション | 内容 |
|---|---|
| `--source sim` | 内蔵シミュレーター (既定) |
| `--source net [--port 47610]` | ネットワーク受信。Assetto Corsa ブリッジ / OBD ブリッジなどから UDP で受け取る |
| `--source ac-udp --ac-host 192.168.1.20` | Assetto Corsa 標準の UDP テレメトリーに直接接続 (車速・回転・ギアのみ) |

設定画面 (S キー) の「データソース」からも切り替えられ、選択は次回起動時に引き継がれます (起動オプションは保存されません)。

## Assetto Corsa と接続する

どの送信元 (CSP アプリ / Python ブリッジ / OBD ブリッジ) も、**同じ LAN 内のクラスターを自動で探して接続**します。IP の設定は要りません (仕組みは docs/telemetry-protocol.md の「自動探索」)。

3 つの方法があります。**Custom Shaders Patch (CSP) を入れているなら A がおすすめ**です (取れる項目が最も多く、Python も不要)。

| 項目 | A: CSP アプリ | B: Python ブリッジ | C: AC 直結 (UDP) |
|---|---|---|---|
| 車速・回転数・ギア | ○ | ○ | ○ |
| ブースト (ターボ車) | ○ | ○ | — |
| 燃料 | ○ | ○ | — |
| 水温 (AC の近似値) | ○ | — | — |
| ヘッドライト / ハイビーム | ○ | — | — |
| ウインカー / ハザード | ○ | — | — |
| トラクション制御作動 | ○ | — | ○ |
| ピットリミッター | ○ | ○ | — |
| パーキングブレーキ (サイドブレーキ) | ○ | — | — |
| エンジン損傷 → エンジン警告 / ブロー → 油圧警告 | ○ | — | — |
| タイヤ空気圧低下 | ○ | ○ | — |
| レッドゾーン自動設定 | ○ | ○ | — |
| 必要なもの | CSP | Python 3.8+ | なし |

AC が提供しない項目 (シートベルト・半ドア・ABS 警告・充電など) はメーター上で薄い表示 / `N/A` になり、警告は出ません。
CSP アプリの項目は CSP のバージョンによって増減します。読めた項目だけを自動で「対応」として送るので、診断画面 (D) で確認してください。

### A: CSP アプリ (AnalogCluster Link)

```
[ゲームPC]  Assetto Corsa + CSP ── AnalogCluster Link (Lua アプリ) ──UDP 47610──▶ [クラスターPC] analog-cluster --source net
```

1. `tools/csp_app/dist/AnalogClusterLink.zip` を Content Manager のウィンドウにドラッグ&ドロップしてインストール
   (作り直すときは `python tools/csp_app/make_zip.py`。手動なら `tools/csp_app/AnalogClusterLink` を `assettocorsa/apps/lua/` にコピー)
2. クラスターPCで `analog-cluster --source net` (または設定画面でデータソースを「ネットワーク」に)
3. ゲームでコースに出れば、アプリが LAN 内のクラスターを**自動で探して接続**します (IP の入力は不要)
4. 状態・送信先・対応項目はゲーム内のアプリ一覧から **AnalogCluster Link** を開くと確認できます。ウィンドウを閉じても送信は続きます
5. クラスターPCのファイアウォールで UDP 47610 の受信を許可してください

見つからない場合は、ウィンドウの「クラスターを自動で探す」を外して IP を直接入力できます。

ゲームのポーズ・メニュー・リプレイ中はメーターに `PAUSED` と表示されます。
ゲーム内の値の対応は次のとおりです。
- エンジン警告: `engineLifeLeft` が 700 未満 (オーバーレブなどで損傷)。油圧警告: エンジンブロー (0)
- ハイビーム: ヘッドライト点灯中かつロービームでない、またはパッシング中
- ウインカー: CSP の点滅状態を 0.9 秒保持して「作動中」として送り、点滅はクラスター側で行う

### B: Python ブリッジ (CSP なし)

```
[ゲームPC (Windows)]                         [クラスターPC (Linux など)]
 Assetto Corsa ── 共有メモリ ── ac_bridge.py ──UDP 47610──▶ analog-cluster --source net
```

1. ゲームPCに Python 3.8 以上を入れ、`tools/ac_bridge/ac_bridge.py` をコピー
2. ゲームPCで `python ac_bridge.py` (クラスターを自動で探します。固定するなら `--host <IP>`)
3. クラスターPCで `analog-cluster --source net`

ブリッジは AC より先に起動しても構いません (AC が起動するまで待機します)。
`python ac_bridge.py --dump` で、送信せずに読み取った値を表示できます。

### C: AC 直結 (UDP)

`analog-cluster --source ac-udp --ac-host <ゲームPCのIP>`。ゲームPC側の準備は不要ですが、車速・回転数・ギア・トラクション制御作動だけです。

**A と B を同時に動かした場合**、クラスターは先に受信した送信元にロックします (混ざりません)。

## 実車と接続する (OBD-II)

ELM327 互換アダプターを使う場合:

```bash
pip install obd
python tools/obd_bridge/obd_bridge.py --max-rpm 7500                   # クラスターを自動で探す (同じPCでも可)
python tools/obd_bridge/obd_bridge.py --list                            # 車両の対応項目を確認
analog-cluster --source net
```

車速・回転・水温・吸気圧 (MAP から大気圧を引いた値)・吸気温・燃料に対応します (車両側が対応していれば)。
ELM327 は 1 秒に 10～20 項目程度しか読めないため、針の動きはアセコルより粗くなります。タイムアウトはブリッジが自動で長めに申告します。

CAN を直接読むゲートウェイやマイコンなど、別の送信元を作る場合は [docs/telemetry-protocol.md](docs/telemetry-protocol.md) の形式で送れば同じように表示できます。
ゲームも車もない状態で受信を試すには `python tools/send_test.py` (自動で探します) (`--profile ac` でアセコル相当の項目だけを送信)。

### EGLFS (デスクトップ環境なし)

デスクトップのないコンソールや systemd サービスから起動すれば、自動で EGLFS になります (上記「描画先の自動判定」)。

- EGLFS では自動的に全画面になります。
- MSAA は既定で 4x。GPU が対応していない場合は `CLUSTER_MSAA=0` で無効化してください (針はフェザー処理済みなので MSAA なしでも縁は滑らかです)。
- 入力デバイスがない環境では `QT_QPA_EGLFS_DISABLE_INPUT=1` などをお好みで。

### フォント (任意・推奨)

実行ファイル横の `fonts/` フォルダ (または環境変数 `CLUSTER_FONT_DIR`) に置いた `.ttf/.otf` を起動時に読み込みます。

| 用途 | 推奨フォント (いずれも OFL) | なしの場合 |
|---|---|---|
| 目盛り・ラベル | Inter / Barlow | DejaVu Sans など |
| 大きな数字 | Barlow Semi Condensed / Inter | DejaVu Sans |
| 診断・設定画面の日本語 | Noto Sans CJK JP | システムの Sans |

組み込み Linux で日本語フォントがない場合、診断・設定画面の日本語が豆腐になります。メーター本体は英数字のみなので影響しません。

---

## 画面構成と警告灯

| 場所 | 内容 |
|---|---|
| 上部中央 | ウインカー (左右)・ヘッドライト・ハイビーム |
| 左 (タコメーター) | 中央にギア・回転数、上にシフトインジケーター。下部にエンジン系警告灯 |
| 右 (スピードメーター) | 中央に車速。下部に車体系警告灯 |
| 中央 | ブースト計・水温計・燃料計・情報カード (警告メッセージ / ODO・TRIP / ピーク)・センサー/通信状態 |

警告灯のアイコンは [Material Design Icons](https://pictogrammers.com/library/mdi/) (Apache License 2.0、`third_party/MaterialDesignIcons/LICENSE`) を使い、色は実車の規則 (赤=危険、アンバー=注意、緑・青=作動表示) に合わせています。
起動演出中は実車のバルブチェックと同じく全灯が点灯します。消灯中の灯はうっすら、現在のデータソースが提供しない灯はさらに薄く表示されます。

| 警告灯 | キー | シミュレーター | AC: CSP アプリ | AC: Python ブリッジ | AC 直結 | OBD |
|---|---|---|---|---|---|---|
| エンジン警告 | `checkEngine` | ○ | ○ (損傷) | — | — | ○ (MIL) |
| 油圧 | `oilPressure` | ○ | ○ (ブロー) | — | — | — |
| 充電 (バッテリー電圧) | `batteryVoltage` | ○ | — | — | — | ○ |
| 水温 | (水温から判定) | ○ | ○ | — | — | ○ |
| トラクション制御作動 | `traction` | ○ | ○ | — | ○ | — |
| 過給圧 | (吸気圧から判定) | ○ | ○ | ○ | — | ○ |
| 吸気温 | (吸気温から判定) | ○ | — | — | — | ○ |
| ABS | `abs` | ○ | — | — | — | — |
| パーキングブレーキ | `parkingBrake` | ○ | ○ | — | — | — |
| タイヤ空気圧 | `tirePressure` | ○ | ○ | ○ | — | — |
| 燃料残量 | (燃料から判定) | ○ | ○ | ○ | — | ○ |
| シートベルト | `seatbelt` | ○ | — | — | — | — |
| 半ドア | `door` | ○ | — | — | — | — |
| ピットリミッター | `pitLimiter` | ○ | ○ | ○ | — | — |
| ウインカー / ハイビーム / ライト | `turnLeft` `turnRight` `highBeam` `headlight` | ○ | ○ | — | — | — |

「—」の灯も、送信元が対応するキーを送れば点灯します (例: 実車の CAN ゲートウェイ)。
アイコンを差し替える・増やすときは `tools/gen_icons.js` を編集して `qml/Icons.qml` を再生成してください。

## 操作キー

| キー | 動作 |
|---|---|
| D / H / S | センサー診断 / 警告履歴 / 設定 を開閉 |
| Esc | オーバーレイを閉じる |
| N | 昼夜モード切替 (AUTO → DAY → NIGHT) |
| L | ライト信号 ON/OFF (シミュレーション。AUTO 時は昼夜が連動) |
| ↑ / ↓ | 現在モード (昼/夜) の明るさ |
| P / M | ピークホールドのリセット / ピークマーカー表示切替 |
| A | Shift Assist 表示の有効・無効 |
| T / R | TRIP A/B 切替 / 表示中の TRIP をリセット |
| Space | 起動アニメーションの再生 (再生中はスキップ) |
| F5 | 通信断 (通信路全体) |
| F6 | 水温センサー断線 (センサー異常) |
| F7 | 吸気圧に異常値を注入 |
| F8 | 車速データのみ途絶 |
| F9 / F10 | オーバーヒート / オーバーブーストのシナリオ (再押下で解除) |
| F12 | 異常注入をすべて解除 |
| F11 | 全画面切替 |
| F1 | 操作ガイドを再表示 |

診断画面 (D) からもボタンで同じ異常注入ができます。油圧・エンジン警告・充電・ABS・タイヤ空気圧・ハザードの点灯テストもあります。

---

## アーキテクチャ

```
src/
├── core/        車両データモデル
│   ├── VehicleSignal     値・単位・更新時刻・有効性・通信状態を持つ1信号
│   ├── VehicleData       Speed / RPM / CoolantTemperature / IntakePressure /
│   │                     IntakeAirTemperature / FuelLevel / GearPosition / Headlight + ODO/TRIP
│   ├── SignalId          通信モジュールとの契約 (信号ID)
│   └── Clock             共有の単調増加クロック
├── backend/     通信モジュール (専用スレッドで動作、UI から独立)
│   ├── VehicleDataSource     抽象インターフェース
│   ├── SimulationDataSource  走行シミュレーター + 異常注入
│   ├── NetworkDataSource     UDP/JSON 受信 (AC ブリッジ・OBD ブリッジなど)
│   └── AcUdpDataSource       Assetto Corsa 標準 UDP テレメトリー
tools/
├── csp_app/                  ゲームPC用: CSP Lua アプリ (AnalogCluster Link) と CM 用 zip 生成
├── ac_bridge/ac_bridge.py    ゲームPC用: AC 共有メモリ → UDP
├── obd_bridge/obd_bridge.py  実車用: ELM327 → UDP
└── send_test.py              受信確認用の疑似送信
├── render/      InstrumentRenderer
│   ├── DialRenderer          文字盤 (ベゼル・黒い文字盤・落ち影・単位表記)
│   ├── ScaleRenderer         目盛り・数字・レッドゾーン帯 (透過照明の滲み込み)
│   ├── NeedleRenderer        針 (Scene Graph ジオメトリ + 動特性)
│   ├── IlluminationRenderer  電球照明の光漏れ・ムラ
│   ├── WarningRenderer       文字盤の帯点灯 (過回転・水温・過給圧)
│   ├── ArcFillRenderer       値に合わせて伸びる光の帯
│   └── GaugeSpec             目盛り仕様 (各レンダラーで共有)
├── features/    DigitalFeatures
│   ├── PeakHold / WarningMemory / AdaptiveWarning / ShiftAssist / SensorDiagnostics
├── display/     DisplayController
│   ├── DayNightController / BrightnessController / StartupAnimationController
└── app/ClusterApp   QML シングルトン "Cluster"。各モジュールの生成・接続・スレッド管理
qml/             画面構成 (Main / Gauge / Tachometer / Speedometer / CenterPanel / TelltaleIcon / 各オーバーレイ)
qml/Icons.qml    警告灯アイコン (tools/gen_icons.js で Material Design Icons から生成)
```

### データの流れ

```
[VehicleDataSource (別スレッド)] --sampleReady / sensorFaultReported / linkStateChanged (キュー接続)-->
[VehicleData (GUIスレッド)] --VehicleSignal--> [DigitalFeatures] / [QML] --> [Renderers]
```

UI はシリアルや CAN を直接触りません。OBD・CAN 実装は `VehicleDataSource` を継承して `ClusterApp` のコンストラクタで差し替えるだけです。

### 異常時の表示方針 (古い値を正常値として出さない)

- データソースが提供しない項目は `Unsupported` (非対応) になり、`N/A` 表示・警告なしになります。

- `VehicleSignal::value` は **status が Ok 以外のとき NaN** を返します。UI が古い値を表示し続けることが構造上できません。
- 状態は **通信異常** (`Stale`: その信号だけ途絶 / `LinkDown`: 通信路全体の断) と **センサー異常** (`SensorFault`: センサーからの異常報告 / `OutOfRange`: 物理的にあり得ない値) を区別します。
- 無効時、針は **0 点より手前の休止位置 (ストッパー位置)** に落ちます。0 km/h などの「それらしい値」には落とさず、文字盤に `SENSOR` / `NO SIGNAL` / `WAIT` のプレートを点灯させ、液晶は `----` になります。
- ピークホールドとトリップ積算は有効なサンプルだけを使います。

### 描画と性能

- 値の帯 (`ArcFillRenderer`) は針の表示値に同期して伸び縮みし、レッドゾーン内は赤に変わります。Shift Assist の段階で先端色が白 → アンバー → 赤になります。
- 針は中心から離れた短いポインター (`NeedleRenderer` の `innerRatio`) で、目盛りとトラックの上だけを横切ります。データが無いときは消えます。

- 文字盤・目盛り・照明・警告は `QQuickPaintedItem` でテクスチャにキャッシュし、**内容が変わらない限り再描画しません**。
- 調光 (昼夜・個別トリム) は各層の `opacity` で行うため、明るさを変えても再描画は発生しません (黒い文字盤の上に重ねているので opacity = 輝度になります)。
- 針は `QSGGeometryNode` (頂点カラー、エッジのフェザー処理、稜線と左右の陰影で立体感) で描き、**動かすときは変換行列だけ**を更新します。センターキャップは簡易ライティングのドーム。
- 針の動きは 2 次遅れ系 (ばね-ダンパー) + 最大角速度制限。上昇側と下降側で固有振動数を変えています。Qt Quick のアニメーションドライバ (垂直同期) で進め、静止したら更新要求を止めます。
- 液晶表示は 100ms〜1s 周期でサンプリングし、数字のちらつきを防いでいます。

### 保存されるもの

`QSettings` (組織名・アプリ名ともに `AnalogCluster`): 明るさ、昼夜モード、Shift Assist 設定、過給圧上限、起動アニメ有無、ピークマーカー表示、ODO/TRIP。
警告履歴: `QStandardPaths::AppDataLocation/warning_history.json` (前回終了時に発生中だった警告は「電源断」付きの履歴として読み込まれます)。

---

## 各機能の仕様

**Peak Hold**: 最高回転数・最高速度・最大ブースト圧を時刻つきで記録。メーター外周に赤いくさび形マーカー、中央下段に数値。P でリセット。

**Warning Memory**: 発生時刻・解除時刻・継続時間・重大度・区分 (車両/センサー/通信)。発生中は背景色で区別。5 秒以内の再発は同じ記録の回数として加算 (チャタリング対策)。最大 300 件。

**Adaptive Warning**:
| 項目 | 注意 | 警告 | 特記 |
|---|---|---|---|
| 水温 | 105°C (101°C で解除) | 112°C (108°C で解除) | 100°C 以上で 0.6°C/s 以上の上昇なら早期注意。注意が 30 秒続くと警告へ格上げ |
| 吸気温 | 55°C | 65°C | 60 秒継続で格上げ |
| 過給圧 | 設定上限 (既定 95kPa ≒ 0.97kg/cm²) | 上限 + 15kPa | 3 秒継続で格上げ。デバウンス 250ms |
| 燃料 | 12% | 5% | 5 秒デバウンス |
| センサー異常 | — | 水温・吸気圧・車速・回転数 | その他は注意 |
| 通信異常 | 信号個別の途絶 | 通信路全体の断 | 通信路断のときは個別の途絶警告をまとめる |

立ち上がりのみデバウンス、解除はヒステリシスで判定。警告時は警告灯に加え、文字盤の該当帯 (水温計 H 側、ブースト計レッドゾーン、タコメーターのレッドゾーン) を点灯させます。

**Shift Assist**: 目標回転の手前 (既定 800rpm) から文字盤内側の帯が点灯 → 目標で SHIFT ランプ点灯 → レッドゾーンで赤点滅。トップギア (既定 5 速) とギア不明時はシフトアップ表示を出しません。

**Day / Night**: AUTO はライト信号に連動 (信号が無効な間は直前の状態を保持)。目盛りは昼は白、夜は淡い暖色に 0.5 秒で遷移。照明の光漏れは夜ほど強く見えます。

**Startup Animation**: ロゴ → 針のフルスイープ → 休止位置。設定で無効化可、Space で再生/スキップ。

---

## 残課題 (Phase 3 以降)

- 実機 (EGLFS + 実 GPU) での 60 FPS 計測と、`QSG_RENDER_TIMING=1` 等によるフレーム時間の確認
- 長時間動作試験 (メモリリーク確認)。警告履歴は上限 300 件、モデル更新はタイマー経由に限定してあります
- Assetto Corsa ブリッジの共有メモリ構造体は公式リファレンスに合わせていますが、実機で `--dump` による確認が必要です
- AC 直結 (UDP) のパケット位置 (車速 +8 / 回転数 +68 / ギア +76) も実機での確認が必要です
- SocketCAN を直接読むデータソース (車種ごとの CAN ID 変換表が必要)
- スピードメーターは 180 km/h までなので、それ以上は針が振り切れます (液晶表示は実際の値)
- 吸気圧は「大気圧基準のゲージ圧 (kPa)」を前提にしています。OBD の MAP (絶対圧) を使う場合はデータソース側で大気圧を引いてください
- ギア信号を持たない車両では、車速と回転数の比からギアを推定する処理をデータソース側に追加する必要があります
- 文字盤の質感は手持ちのモニターで要調整 (`DialRenderer` / `ScaleRenderer` の色と `diffusion`、`IlluminationRenderer` の強さ)
- 1080p 以外の解像度では全体を縮尺表示します。ペイント層のテクスチャはアイテム寸法基準なので、縮小表示時はわずかにシャープさが落ちます
