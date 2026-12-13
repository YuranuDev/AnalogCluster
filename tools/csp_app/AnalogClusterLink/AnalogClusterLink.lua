--[[
  AnalogCluster Link (Custom Shaders Patch 用 Lua アプリ)

  プレイヤー車両の状態 (ac.StateCar) を読み、AnalogCluster テレメトリープロトコル v1
  (docs/telemetry-protocol.md) の JSON にして UDP で送る。Python ブリッジは不要。

  - CSP のバージョンによって存在しない項目があるため、各項目は pcall で安全に読み、
    読めた項目だけを caps (対応信号) としてクラスターへ通知する。
  - ゲームのポーズ・メニュー・リプレイ中は state を変えて送り、値は送らない。
  - 送信先は既定で自動探索: LAN にブロードキャストで probe を送り、返事をくれたクラスターへ送る。
  - 設定 (送信先・ポート・レート) はアプリのウィンドウで変更でき、ac.storage に保存される。
]]

local PROTO = 'acl-telemetry'

local settings = ac.storage({
  autoFind = true,          -- true: クラスターを自動で探す / false: manualHost に送る
  manualHost = '',
  port = 47610,
  rate = 60,                -- 送信レート (Hz)
  enabled = true,
})

-- ---------------------------------------------------------------------------
-- ソケット
-- ---------------------------------------------------------------------------
local socket = nil
local udp = nil
local socketError = nil

local function openSocket()
  if udp then
    pcall(function() udp:close() end)
    udp = nil
  end
  if not socket then
    local ok, lib = pcall(require, 'shared/socket')
    if not ok or not lib then
      socketError = 'shared/socket を読み込めません (CSP が古い可能性があります)'
      return
    end
    socket = lib
  end
  local ok, err = pcall(function()
    udp = socket.udp()
    udp:settimeout(0)
    udp:setsockname('*', 0)          -- 返事 (announce) を受け取るためにポートを確定させる
    udp:setoption('broadcast', true)
  end)
  socketError = ok and nil or ('UDP ソケットを開けません: ' .. tostring(err))
end

-- ---------------------------------------------------------------------------
-- 最小の JSON エンコーダー (数値・真偽・文字列・配列・オブジェクト)
-- ---------------------------------------------------------------------------
local function encodeString(s)
  s = tostring(s):gsub('[%c"\\]', function(c)
    if c == '"' then return '\\"' end
    if c == '\\' then return '\\\\' end
    if c == '\n' then return '\\n' end
    if c == '\r' then return '\\r' end
    if c == '\t' then return '\\t' end
    return string.format('\\u%04x', c:byte())
  end)
  return '"' .. s .. '"'
end

local encode
local function isArray(t)
  local n = 0
  for k in pairs(t) do
    if type(k) ~= 'number' then return false end
    n = n + 1
  end
  return n == #t
end

encode = function(v)
  local t = type(v)
  if t == 'number' then
    if v ~= v or v == math.huge or v == -math.huge then return 'null' end
    if math.floor(v) == v and math.abs(v) < 1e15 then return string.format('%d', v) end
    return (string.format('%.3f', v):gsub('0+$', ''):gsub('%.$', ''))
  elseif t == 'boolean' then
    return v and 'true' or 'false'
  elseif t == 'string' then
    return encodeString(v)
  elseif t == 'table' then
    local parts = {}
    if next(v) ~= nil and isArray(v) then
      for i = 1, #v do parts[#parts + 1] = encode(v[i]) end
      return '[' .. table.concat(parts, ',') .. ']'
    end
    for k, val in pairs(v) do
      parts[#parts + 1] = encodeString(k) .. ':' .. encode(val)
    end
    return '{' .. table.concat(parts, ',') .. '}'
  end
  return 'null'
end

-- ---------------------------------------------------------------------------
-- 車両状態の安全な読み取り
-- ---------------------------------------------------------------------------
local function read(obj, field)
  local ok, v = pcall(function() return obj[field] end)
  if ok then return v end
  return nil
end

-- 複数の候補名のうち、最初に読めたもの
local function readAny(obj, fields)
  for i = 1, #fields do
    local v = read(obj, fields[i])
    if v ~= nil then return v end
  end
  return nil
end

local function flag(v)
  if v == nil then return nil end
  if type(v) == 'boolean' then return v and 1 or 0 end
  if type(v) == 'number' then return v > 0.5 and 1 or 0 end
  return nil
end

-- ウインカーは点滅の位相で true/false が切り替わる場合があるため、
-- 一定時間内に一度でも点灯していれば「作動中」とみなす (点滅はクラスター側で行う)
local turnHold = { left = 0, right = 0 }
local TURN_HOLD_SEC = 0.9

local hasTurbo = false
local lastCarIndex = -1

local function collect(car, dt)
  local d = {}

  local speed = read(car, 'speedKmh')
  if speed then d.speed = math.max(0, speed) end
  local rpm = read(car, 'rpm')
  if rpm then d.rpm = math.max(0, rpm) end
  local gear = read(car, 'gear')                 -- CSP: -1=R, 0=N, 1..
  if gear then d.gear = gear end

  -- 燃料 (L → %)
  local fuel, maxFuel = read(car, 'fuel'), read(car, 'maxFuel')
  if fuel and maxFuel and maxFuel > 0 then
    d.fuel = math.max(0, math.min(100, fuel / maxFuel * 100))
  end

  -- 水温 (AC 本体の近似値)
  local water = read(car, 'waterTemperature')
  if water then d.coolant = water end

  -- 過給圧 (bar → kPa)。NA 車は 0 のままなので、一度でも過給したら対応扱いにする
  local boost = read(car, 'turboBoost')
  if boost then
    if boost > 0.01 then hasTurbo = true end
    if hasTurbo then d.intakePressure = boost * 100 end
  end

  -- ライト類
  local head = flag(read(car, 'headlightsActive'))
  if head ~= nil then d.headlight = head end
  local low = read(car, 'lowBeams')
  local flash = flag(read(car, 'flashingLightsActive'))
  if head ~= nil and low ~= nil then
    local high = (head == 1 and not low) and 1 or 0
    if flash == 1 then high = 1 end
    d.highBeam = high
  elseif flash ~= nil then
    d.highBeam = flash
  end

  -- ウインカー / ハザード
  local hazard = read(car, 'hazardLights') == true
  local l = read(car, 'turningLeftLights')
  local r = read(car, 'turningRightLights')
  if l ~= nil or r ~= nil or hazard then
    turnHold.left = (l == true or hazard) and TURN_HOLD_SEC or math.max(0, turnHold.left - dt)
    turnHold.right = (r == true or hazard) and TURN_HOLD_SEC or math.max(0, turnHold.right - dt)
    d.turnLeft = turnHold.left > 0 and 1 or 0
    d.turnRight = turnHold.right > 0 and 1 or 0
  end

  -- 制御の作動
  local tc = flag(readAny(car, { 'tractionControlInAction', 'tcInAction' }))
  if tc ~= nil then d.traction = tc end
  local limiter = flag(readAny(car, { 'manualPitsSpeedLimiterEnabled', 'speedLimiterInAction', 'pitLimiterOn' }))
  if limiter ~= nil then d.pitLimiter = limiter end

  -- パーキングブレーキ (サイドブレーキの入力)
  local hb = read(car, 'handbrake')
  if hb then d.parkingBrake = hb > 0.5 and 1 or 0 end

  -- エンジンの損傷 (engineLifeLeft: 1000 が新品、0 でブロー)
  local life = read(car, 'engineLifeLeft')
  if life then
    d.checkEngine = life < 700 and 1 or 0
    d.oilPressure = life <= 0 and 1 or 0       -- エンジンブロー = 油圧警告で知らせる
  end

  -- タイヤ空気圧 (psi)。パンク・極端な低圧で警告
  local wheels = read(car, 'wheels')
  if wheels then
    local minP = nil
    for i = 0, 3 do
      local w = read(wheels, i)
      local p = w and read(w, 'tyrePressure')
      if p then minP = minP and math.min(minP, p) or p end
    end
    if minP then d.tirePressure = minP < 14 and 1 or 0 end
  end

  return d
end

local function simState(sim)
  if not sim then return 'live' end
  if read(sim, 'isInMainMenu') == true then return 'menu' end
  if read(sim, 'isReplayActive') == true then return 'replay' end
  if read(sim, 'isPaused') == true then return 'paused' end
  return 'live'
end

-- ---------------------------------------------------------------------------
-- 自動探索 (docs/telemetry-protocol.md「自動探索」)
-- ---------------------------------------------------------------------------
local discovery = {
  ip = nil, port = nil, name = '',  -- 見つかったクラスター
  lastReply = -1e9,
  lastProbe = -1e9,
  broadcasts = nil,
}
local PROBE_SEARCHING, PROBE_CONNECTED, LOST_AFTER, FALLBACK_AFTER = 1.0, 2.0, 7.0, 5.0
local clock = 0  -- script.update の dt を積算した時刻 (秒)

local function broadcastAddresses()
  if discovery.broadcasts then return discovery.broadcasts end
  local list = { '255.255.255.255', '127.0.0.1' }
  pcall(function()
    local hostname = socket.dns.gethostname()
    local _, info = socket.dns.toip(hostname)
    for _, ip in ipairs(info and info.ip or {}) do
      local a, b, c = ip:match('^(%d+)%.(%d+)%.(%d+)%.%d+$')
      if a and a ~= '127' then list[#list + 1] = a .. '.' .. b .. '.' .. c .. '.255' end -- /24 を想定
    end
  end)
  discovery.broadcasts = list
  return list
end

local function pollDiscovery()
  if not settings.autoFind or not udp then return end
  -- 返事の受信
  for _ = 1, 16 do
    local data, ip, port = udp:receivefrom()
    if not data then break end
    if data:find('"acl%-discover"') and data:find('"announce"') then
      local clusterPort = tonumber(data:match('"port"%s*:%s*(%d+)')) or settings.port
      local same = discovery.ip == ip and discovery.port == clusterPort
      if not discovery.ip or same or clock - discovery.lastReply > LOST_AFTER then
        discovery.ip, discovery.port = ip, clusterPort
        discovery.name = data:match('"name"%s*:%s*"([^"]*)"') or ''
        discovery.lastReply = clock
      end
    end
  end
  if discovery.ip and clock - discovery.lastReply > LOST_AFTER then
    discovery.ip, discovery.port = nil, nil   -- 応答が途絶えた → 探し直す
  end
  -- probe の送信
  local interval = discovery.ip and PROBE_CONNECTED or PROBE_SEARCHING
  if clock - discovery.lastProbe >= interval then
    discovery.lastProbe = clock
    local probe = '{"proto":"acl-discover","v":1,"type":"probe","src":"csp-link"}'
    for _, addr in ipairs(broadcastAddresses()) do
      pcall(function() udp:sendto(probe, addr, tonumber(settings.port) or 47610) end)
    end
  end
end

-- データの送り先。まだ見つからないときは nil (送らない)
local function destination()
  if not settings.autoFind then
    if settings.manualHost ~= '' then return settings.manualHost, tonumber(settings.port) or 47610 end
    return nil
  end
  if discovery.ip then return discovery.ip, discovery.port end
  if clock > FALLBACK_AFTER then return '255.255.255.255', tonumber(settings.port) or 47610 end
  return nil
end

local function describeDestination()
  if not settings.autoFind then
    return settings.manualHost ~= '' and (settings.manualHost .. ' (手動)') or '未設定'
  end
  if discovery.ip then
    return string.format('%s %s:%d (自動検出)', discovery.name, discovery.ip, discovery.port)
  end
  return '探索中…'
end

-- ---------------------------------------------------------------------------
-- 送信ループ
-- ---------------------------------------------------------------------------
local seq = 0
local sendTimer = 0
local metaTimer = 1e9
local lastSent = {}
local lastCaps = {}
local sentCount = 0
local lastSendError = nil
local lastState = '-'

local function send(packet)
  if not udp then return end
  local host, port = destination()
  if not host then return end
  local ok, err = pcall(function()
    local _, e = udp:sendto(encode(packet), host, port)
    if e then error(e) end
  end)
  if ok then
    sentCount = sentCount + 1
    lastSendError = nil
  else
    lastSendError = tostring(err)
  end
end

local function capsOf(d)
  local caps = {}
  for k in pairs(d) do caps[#caps + 1] = k end
  table.sort(caps)
  return caps
end

function script.update(dt)
  if not settings.enabled then return end
  if not udp and not socketError then openSocket() end
  if not udp then return end

  clock = clock + dt
  pollDiscovery()

  sendTimer = sendTimer + dt
  metaTimer = metaTimer + dt
  local interval = 1 / math.max(1, tonumber(settings.rate) or 60)
  if sendTimer < interval then return end
  sendTimer = 0

  local car = ac.getCar(0)
  local sim = ac.getSim()
  if not car then return end

  local carIndex = read(car, 'index') or 0
  if carIndex ~= lastCarIndex then
    lastCarIndex = carIndex
    hasTurbo = false
  end

  seq = seq + 1
  local state = simState(sim)
  lastState = state
  local packet = { proto = PROTO, v = 1, src = 'csp-link', seq = seq, state = state }

  local d = collect(car, interval)
  lastSent = d
  if state == 'live' then packet.d = d end

  -- 対応信号と付加情報は 1 秒ごと
  if metaTimer >= 1 then
    metaTimer = 0
    lastCaps = capsOf(d)
    packet.caps = lastCaps
    local okName, carName = pcall(ac.getCarName, 0)
    local meta = {
      vehicle = (okName and carName) or 'Assetto Corsa',
      timeouts = { speed = 500, rpm = 500, gear = 1000, intakePressure = 500, fuel = 3000, coolant = 3000,
                   turnLeft = 2000, turnRight = 2000 },
    }
    local maxRpm = readAny(car, { 'rpmLimiter', 'maxRpm' })
    if maxRpm and maxRpm > 0 then meta.maxRpm = maxRpm end
    packet.meta = meta
  end

  send(packet)
end

-- ---------------------------------------------------------------------------
-- 設定ウィンドウ
-- ---------------------------------------------------------------------------
function script.windowMain(dt)
  ui.text('AnalogCluster Link')
  ui.separator()

  if ui.checkbox('送信する', settings.enabled) then
    settings.enabled = not settings.enabled
  end

  if ui.checkbox('クラスターを自動で探す', settings.autoFind) then
    settings.autoFind = not settings.autoFind
  end
  if not settings.autoFind then
    local host, hostChanged = ui.inputText('送信先 IP', settings.manualHost)
    if hostChanged then settings.manualHost = host end
  end
  local portText, portChanged = ui.inputText('ポート', tostring(settings.port))
  if portChanged and tonumber(portText) then settings.port = tonumber(portText) end
  local rate, rateChanged = ui.slider('##rate', settings.rate, 10, 120, '送信レート: %.0f Hz')
  if rateChanged then settings.rate = math.floor(rate + 0.5) end

  ui.separator()
  if socketError then
    ui.textColored(socketError, rgbm(1, 0.4, 0.3, 1))
    if ui.button('再試行') then
      socketError = nil
      openSocket()
    end
  else
    ui.text('送信先: ' .. describeDestination())
    ui.text(string.format('状態: %s   送信数: %d', lastState, sentCount))
    if lastSendError then ui.textColored('送信エラー: ' .. lastSendError, rgbm(1, 0.4, 0.3, 1)) end
    ui.text('対応している項目 (' .. #lastCaps .. '):')
    ui.textWrapped(table.concat(lastCaps, ', '))
    local d = lastSent
    if d.rpm then
      ui.text(string.format('%.0f km/h   %.0f rpm   gear %s', d.speed or 0, d.rpm or 0, tostring(d.gear)))
    end
  end
end
