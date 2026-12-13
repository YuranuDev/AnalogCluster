#include "SimulationDataSource.h"

#include "Clock.h"

#include <QStringList>
#include <algorithm>
#include <cmath>
#include <numbers>

using Vehicle::SignalId;

namespace {
// 1980～90年代の 5MT FR ターボ車を想定した諸元
constexpr double kGearRatio[] = {0.0, 3.587, 2.022, 1.384, 1.000, 0.861};
constexpr int kTopGear = 5;
constexpr double kFinalRatio = 4.111;
constexpr double kTireCircumference = 1.94; // m
constexpr double kIdleRpm = 800.0;
constexpr double kRevLimit = 8200.0;

double clamp01(double v) { return std::clamp(v, 0.0, 1.0); }

QString signalName(int id)
{
    switch (static_cast<SignalId>(id)) {
    case SignalId::Speed:          return QStringLiteral("車速");
    case SignalId::Rpm:            return QStringLiteral("回転数");
    case SignalId::CoolantTemp:    return QStringLiteral("水温");
    case SignalId::IntakePressure: return QStringLiteral("吸気圧");
    case SignalId::IntakeAirTemp:  return QStringLiteral("吸気温");
    case SignalId::FuelLevel:      return QStringLiteral("燃料");
    case SignalId::Gear:           return QStringLiteral("ギア");
    case SignalId::Headlight:      return QStringLiteral("ライト");
    case SignalId::BatteryVoltage: return QStringLiteral("バッテリー");
    default:                       return QStringLiteral("?");
    }
}
} // namespace

SimulationDataSource::SimulationDataSource(QObject *parent)
    : VehicleDataSource(parent)
    , m_rng(QRandomGenerator::securelySeeded())
{
}

void SimulationDataSource::start()
{
    if (!m_timer) {
        m_timer = new QTimer(this);
        m_timer->setTimerType(Qt::PreciseTimer);
        m_timer->setInterval(10);
        connect(m_timer, &QTimer::timeout, this, &SimulationDataSource::onTimer);
    }
    m_lastMono = Clock::monoMs();
    enterPhase(Phase::Idle, 2.5);
    QList<int> all;
    for (int i = 0; i < int(SignalId::Count); ++i)
        all.append(i);
    emit capabilitiesChanged(all);
    emit sourceInfoChanged({{QStringLiteral("state"), QStringLiteral("live")},
                            {QStringLiteral("vehicle"), QStringLiteral("Simulation (5MT turbo)")},
                            {QStringLiteral("src"), QStringLiteral("simulation")}});
    emit linkStateChanged(true);
    emitInjectionState();
    m_timer->start();
}

void SimulationDataSource::stop()
{
    if (m_timer)
        m_timer->stop();
}

void SimulationDataSource::onTimer()
{
    const qint64 now = Clock::monoMs();
    double dt = (now - m_lastMono) / 1000.0;
    m_lastMono = now;
    dt = std::clamp(dt, 0.0, 0.1);
    step(dt);
    ++m_tickCount;
    publish(now);
}

double SimulationDataSource::uniform(double lo, double hi)
{
    return lo + (hi - lo) * m_rng.generateDouble();
}

double SimulationDataSource::noise(double amplitude)
{
    return (m_rng.generateDouble() * 2.0 - 1.0) * amplitude;
}

double SimulationDataSource::wheelRpm(int gear) const
{
    if (gear <= 0 || gear > kTopGear)
        return 0.0;
    return m_speed / kTireCircumference * 60.0 * kGearRatio[gear] * kFinalRatio;
}

void SimulationDataSource::enterPhase(Phase p, double duration)
{
    m_phase = p;
    m_phaseTime = 0.0;
    m_phaseDuration = duration;
}

void SimulationDataSource::step(double dt)
{
    m_phaseTime += dt;
    const double kmh = m_speed * 3.6;

    // ---- 運転操作 (簡易ドライバーモデル) ----
    switch (m_phase) {
    case Phase::Idle:
        m_gear = 0;
        m_throttle = 0.0;
        m_brake = m_speed > 0.0 ? 3.0 : 0.0;
        // 停車中にときどきドアを開ける
        m_doorOpen = m_speed <= 0.0 && m_phaseDuration > 4.0 && m_phaseTime > 1.0 && m_phaseTime < m_phaseDuration - 1.5;
        if (m_phaseTime > m_phaseDuration) {
            m_doorOpen = false;
            m_turnSide = (m_rng.generateDouble() < 0.5) ? -1 : 1; // 発進時にウインカー
            m_turnTimer = 3.0;
            m_gear = 1;
            m_brake = 0.0;
            m_targetThrottle = uniform(0.45, 1.0);
            // 4回に1回はレッドゾーン付近まで回す (Peak Hold / Shift Assist / 過回転警告の確認用)
            m_shiftRpm = (m_rng.generateDouble() < 0.25) ? uniform(7400.0, 8100.0) : uniform(4200.0, 6800.0);
            m_targetSpeedKmh = uniform(50.0, 175.0);
            enterPhase(Phase::Accelerate);
        }
        break;

    case Phase::Accelerate:
        m_throttle += std::clamp(m_targetThrottle - m_throttle, -3.0 * dt, 2.0 * dt);
        if (m_rpm >= m_shiftRpm && m_gear < kTopGear) {
            enterPhase(Phase::Shifting, uniform(0.30, 0.50));
        } else if (kmh >= m_targetSpeedKmh) {
            enterPhase(Phase::Cruise, uniform(6.0, 12.0));
        }
        break;

    case Phase::Shifting:
        m_throttle = std::max(0.0, m_throttle - 8.0 * dt);
        if (m_phaseTime > m_phaseDuration) {
            m_gear = std::min(kTopGear, m_gear + 1);
            m_shiftRpm = std::max(4000.0, m_shiftRpm + uniform(-300.0, 200.0));
            enterPhase(Phase::Accelerate);
        }
        break;

    case Phase::Cruise: {
        const double want = std::clamp(0.18 + (m_targetSpeedKmh - kmh) * 0.05, 0.0, 0.6);
        m_throttle += std::clamp(want - m_throttle, -1.5 * dt, 1.5 * dt);
        if (m_rpm > 3200.0 && m_gear < kTopGear)
            ++m_gear;
        else if (m_rpm < 1400.0 && m_gear > 1)
            --m_gear;
        if (m_phaseTime > m_phaseDuration) {
            m_brake = uniform(1.5, 4.0);
            m_turnSide = (m_rng.generateDouble() < 0.5) ? -1 : 1; // 減速前にウインカー
            m_turnTimer = 3.5;
            enterPhase(Phase::Decelerate);
        }
        break;
    }

    case Phase::Decelerate:
        m_throttle = std::max(0.0, m_throttle - 4.0 * dt);
        if (m_gear > 1 && m_rpm < 1500.0)
            --m_gear;
        if (kmh < 8.0)
            m_gear = 0; // クラッチを切る
        if (m_speed <= 0.0) {
            m_speed = 0.0;
            m_brake = 0.0;
            enterPhase(Phase::Idle, uniform(2.0, 5.0));
        }
        break;
    }

    // ---- エンジン回転 ----
    double effThrottle = m_throttle;
    if (m_rpm >= kRevLimit)
        effThrottle = 0.0; // レブリミッター (燃料カット)

    double targetRpm = kIdleRpm;
    double rpmRate = 6.0;
    if (m_phase == Phase::Shifting) {
        targetRpm = std::max(kIdleRpm, wheelRpm(std::min(kTopGear, m_gear + 1)));
        rpmRate = 7.0;
    } else if (m_gear == 0) {
        targetRpm = kIdleRpm + effThrottle * 5500.0;
        rpmRate = 5.0;
    } else {
        const double w = wheelRpm(m_gear);
        // 1速低速域は半クラッチ
        if (m_gear == 1 && kmh < 14.0)
            targetRpm = std::max(w, 1100.0 + effThrottle * 2600.0);
        else
            targetRpm = std::max(w, kIdleRpm * 0.9);
        rpmRate = 15.0;
    }
    m_rpm += (targetRpm - m_rpm) * std::min(1.0, dt * rpmRate);

    // ---- 過給圧 ----
    const double spool = clamp01((m_rpm - 2000.0) / 2500.0);
    double boostTarget;
    if (m_gear > 0 && effThrottle > 0.15 && m_phase != Phase::Shifting) {
        const double peak = (m_scenario == Overboost) ? 128.0 : 88.0;
        boostTarget = -20.0 + effThrottle * (peak + 20.0) * spool - (1.0 - spool) * 25.0 * (1.0 - effThrottle);
    } else {
        boostTarget = -62.0 + effThrottle * 30.0;
    }
    const double boostTau = boostTarget > m_boost ? 0.45 : 0.12;
    m_boost += (boostTarget - m_boost) * std::min(1.0, dt / boostTau);

    // ---- 車両運動 ----
    double accel = 0.0;
    if (m_gear > 0 && m_phase != Phase::Shifting) {
        const double rpmN = clamp01((m_rpm - 1000.0) / 6500.0);
        const double torque = 0.55 + 0.45 * std::sin(rpmN * std::numbers::pi);
        const double boostGain = 1.0 + std::max(0.0, m_boost) / 150.0;
        accel = effThrottle * 3.4 * (kGearRatio[m_gear] / kGearRatio[1]) * torque * boostGain;
    }
    const double drag = (m_speed > 0.01 ? 0.12 : 0.0) + 0.00042 * m_speed * m_speed;
    m_speed = std::max(0.0, m_speed + (accel - drag - m_brake) * dt);

    // ---- 表示灯 ----
    m_runTime += dt;
    m_turnTimer = std::max(0.0, m_turnTimer - dt);
    // 1・2速で全開近く回すとトラクション制御が介入する想定
    m_traction = m_phase == Phase::Accelerate && m_gear <= 2 && m_throttle > 0.85 && m_rpm > 4200.0;

    // ---- 熱・燃料 ----
    double coolantTarget = 86.0 + m_throttle * 5.0 + (m_rpm > 6000.0 ? 3.0 : 0.0);
    double coolantTau = 35.0;
    if (m_scenario == Overheat) {
        coolantTarget = 122.0;
        coolantTau = 45.0;
    }
    m_coolant += (coolantTarget - m_coolant) * std::min(1.0, dt / coolantTau);

    const double iatTarget = 26.0 + std::max(0.0, m_boost) * 0.22 + (m_scenario == Overheat ? 22.0 : 0.0);
    m_iat += (iatTarget - m_iat) * std::min(1.0, dt / 6.0);

    m_fuel -= (0.004 + m_throttle * m_rpm / 8000.0 * 0.03) * dt;
    if (m_fuel < 6.0)
        m_fuel = 85.0; // 給油
}

void SimulationDataSource::publish(qint64 monoMs)
{
    if (m_linkLost)
        return;

    // 送信周期: 高速系 50Hz / ギア 10Hz / 温度 2Hz / 燃料・ライト 1Hz
    if (m_tickCount % 2 == 0) {
        emitValue(SignalId::Rpm, std::max(0.0, m_rpm + noise(12.0)), monoMs);
        emitValue(SignalId::Speed, std::max(0.0, m_speed * 3.6 + noise(0.25)), monoMs);
        emitValue(SignalId::IntakePressure, m_boost + noise(0.8), monoMs);
    }
    if (m_tickCount % 10 == 0)
        emitValue(SignalId::Gear, m_gear, monoMs);
    if (m_tickCount % 50 == 0) {
        emitValue(SignalId::CoolantTemp, m_coolant + noise(0.15), monoMs);
        emitValue(SignalId::IntakeAirTemp, m_iat + noise(0.2), monoMs);
    }
    if (m_tickCount % 100 == 0) {
        emitValue(SignalId::FuelLevel, std::clamp(m_fuel + noise(0.3), 0.0, 100.0), monoMs);
        emitValue(SignalId::Headlight, m_headlight ? 1.0 : 0.0, monoMs);
        emitValue(SignalId::BatteryVoltage, (m_rpm > 600.0 ? 14.1 : 12.5) + noise(0.08), monoMs);
        emitValue(SignalId::CheckEngine, 0.0, monoMs);
        emitValue(SignalId::OilPressure, m_rpm < 300.0 ? 1.0 : 0.0, monoMs);
        emitValue(SignalId::Abs, 0.0, monoMs);
        emitValue(SignalId::TirePressure, 0.0, monoMs);
        emitValue(SignalId::PitLimiter, 0.0, monoMs);
    }
    if (m_tickCount % 10 == 5) {
        const bool turning = m_turnTimer > 0.0;
        emitValue(SignalId::TurnLeft, turning && m_turnSide < 0 ? 1.0 : 0.0, monoMs);
        emitValue(SignalId::TurnRight, turning && m_turnSide > 0 ? 1.0 : 0.0, monoMs);
        emitValue(SignalId::HighBeam, m_headlight && m_speed * 3.6 > 80.0 ? 1.0 : 0.0, monoMs);
        emitValue(SignalId::Traction, m_traction ? 1.0 : 0.0, monoMs);
        emitValue(SignalId::ParkingBrake, (m_phase == Phase::Idle && m_speed <= 0.0) ? 1.0 : 0.0, monoMs);
        emitValue(SignalId::Seatbelt, m_runTime < 8.0 ? 1.0 : 0.0, monoMs);
        emitValue(SignalId::Door, m_doorOpen ? 1.0 : 0.0, monoMs);
    }
}

void SimulationDataSource::emitValue(SignalId id, double value, qint64 monoMs)
{
    const int key = static_cast<int>(id);
    if (m_dropout.contains(key))
        return; // この信号だけ途絶
    if (m_sensorFault.contains(key)) {
        emit sensorFaultReported(id, QStringLiteral("センサー断線を検出 (シミュレーション)"), monoMs);
        return;
    }
    if (m_forcedLamp.contains(key))
        value = (id == SignalId::BatteryVoltage) ? 10.8 : 1.0;
    if (m_implausible.contains(key)) {
        // 物理的にあり得ない値 (短絡・ノイズ化けを想定)
        double bad = 0.0;
        switch (id) {
        case SignalId::CoolantTemp:    bad = 215.0; break;
        case SignalId::IntakePressure: bad = 900.0; break;
        case SignalId::Speed:          bad = 655.35; break;
        case SignalId::Rpm:            bad = 16383.0; break;
        default:                       bad = 9999.0; break;
        }
        emit sampleReady(id, bad, monoMs);
        return;
    }
    emit sampleReady(id, value, monoMs);
}

void SimulationDataSource::toggleLinkLoss()
{
    m_linkLost = !m_linkLost;
    emit linkStateChanged(!m_linkLost);
    emitInjectionState();
}

void SimulationDataSource::toggleSensorFault(int signalId)
{
    if (!m_sensorFault.remove(signalId))
        m_sensorFault.insert(signalId);
    emitInjectionState();
}

void SimulationDataSource::toggleImplausible(int signalId)
{
    if (!m_implausible.remove(signalId))
        m_implausible.insert(signalId);
    emitInjectionState();
}

void SimulationDataSource::toggleDropout(int signalId)
{
    if (!m_dropout.remove(signalId))
        m_dropout.insert(signalId);
    emitInjectionState();
}

void SimulationDataSource::toggleForcedLamp(int signalId)
{
    if (!m_forcedLamp.remove(signalId))
        m_forcedLamp.insert(signalId);
    emitInjectionState();
}

void SimulationDataSource::setScenario(int scenario)
{
    m_scenario = (m_scenario == scenario) ? Normal : scenario;
    emitInjectionState();
}

void SimulationDataSource::toggleHeadlight()
{
    m_headlight = !m_headlight;
}

void SimulationDataSource::clearInjections()
{
    m_sensorFault.clear();
    m_implausible.clear();
    m_dropout.clear();
    m_forcedLamp.clear();
    m_scenario = Normal;
    if (m_linkLost) {
        m_linkLost = false;
        emit linkStateChanged(true);
    }
    emitInjectionState();
}

void SimulationDataSource::emitInjectionState()
{
    QStringList parts;
    if (m_linkLost)
        parts << QStringLiteral("通信断");
    for (int id : std::as_const(m_sensorFault))
        parts << signalName(id) + QStringLiteral(":センサー異常");
    for (int id : std::as_const(m_implausible))
        parts << signalName(id) + QStringLiteral(":異常値");
    for (int id : std::as_const(m_dropout))
        parts << signalName(id) + QStringLiteral(":途絶");
    for (int id : std::as_const(m_forcedLamp))
        parts << Vehicle::keyFor(static_cast<SignalId>(id)) + QStringLiteral(":点灯");
    if (m_scenario == Overheat)
        parts << QStringLiteral("オーバーヒート");
    else if (m_scenario == Overboost)
        parts << QStringLiteral("オーバーブースト");
    emit injectionStateChanged(parts.isEmpty() ? QStringLiteral("なし") : parts.join(QStringLiteral(" / ")));
}
