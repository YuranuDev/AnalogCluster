#include "VehicleData.h"

#include "Clock.h"

#include <QSettings>
#include <cmath>

using Vehicle::SignalId;

VehicleData::VehicleData(QObject *parent)
    : QObject(parent)
{
    m_signals.resize(static_cast<int>(SignalId::Count));
    auto add = [this](SignalId id, const QString &name, const QString &unit,
                      double minV, double maxV, int timeoutMs) {
        m_signals[static_cast<int>(id)] =
            new VehicleSignal(Vehicle::keyFor(id), name, unit, minV, maxV, timeoutMs, this);
    };
    // タイムアウトは各信号の想定更新周期の数倍。データソースが meta.timeouts で上書きできる。
    add(SignalId::Speed,          QStringLiteral("車速"),     QStringLiteral("km/h"),  0.0,    400.0,  400);
    add(SignalId::Rpm,            QStringLiteral("エンジン回転数"), QStringLiteral("rpm"), 0.0, 20000.0, 400);
    add(SignalId::CoolantTemp,    QStringLiteral("水温"),     QStringLiteral("°C"),  -40.0,   150.0, 3000);
    add(SignalId::IntakePressure, QStringLiteral("吸気圧"),   QStringLiteral("kPa"), -101.3,  300.0,  400);
    add(SignalId::IntakeAirTemp,  QStringLiteral("吸気温"),   QStringLiteral("°C"),  -40.0,   150.0, 3000);
    add(SignalId::FuelLevel,      QStringLiteral("燃料残量"), QStringLiteral("%"),     0.0,   100.0, 5000);
    add(SignalId::Gear,           QStringLiteral("ギア"),     QString(),             -1.0,    10.0, 1000);
    add(SignalId::Headlight,      QStringLiteral("ライト信号"), QString(),             0.0,     1.0, 5000);
    // 警告灯・表示灯 (0/1)
    add(SignalId::TurnLeft,       QStringLiteral("左ウインカー"), QString(),            0.0,     1.0, 2000);
    add(SignalId::TurnRight,      QStringLiteral("右ウインカー"), QString(),            0.0,     1.0, 2000);
    add(SignalId::HighBeam,       QStringLiteral("ハイビーム"),   QString(),            0.0,     1.0, 3000);
    add(SignalId::CheckEngine,    QStringLiteral("エンジン警告"), QString(),            0.0,     1.0, 5000);
    add(SignalId::OilPressure,    QStringLiteral("油圧警告"),     QString(),            0.0,     1.0, 3000);
    add(SignalId::BatteryVoltage, QStringLiteral("バッテリー電圧"), QStringLiteral("V"), 0.0,    30.0, 5000);
    add(SignalId::Abs,            QStringLiteral("ABS 警告"),     QString(),            0.0,     1.0, 3000);
    add(SignalId::Traction,       QStringLiteral("トラクション制御"), QString(),        0.0,     1.0, 1000);
    add(SignalId::ParkingBrake,   QStringLiteral("パーキングブレーキ"), QString(),      0.0,     1.0, 3000);
    add(SignalId::Seatbelt,       QStringLiteral("シートベルト"), QString(),            0.0,     1.0, 3000);
    add(SignalId::Door,           QStringLiteral("半ドア"),       QString(),            0.0,     1.0, 3000);
    add(SignalId::TirePressure,   QStringLiteral("タイヤ空気圧"), QString(),            0.0,     1.0, 5000);
    add(SignalId::PitLimiter,     QStringLiteral("ピットリミッター"), QString(),        0.0,     1.0, 3000);

    connect(gearPosition(), &VehicleSignal::valueChanged, this, &VehicleData::gearTextChanged);
    connect(speed(), &VehicleSignal::sampleAccepted, this, &VehicleData::integrateDistance);

    // 鮮度チェック (通信途絶の検出)
    m_tick.setInterval(100);
    connect(&m_tick, &QTimer::timeout, this, [this] {
        const qint64 now = Clock::monoMs();
        for (auto *s : std::as_const(m_signals))
            s->tick(now);
    });
    m_tick.start();

    QSettings settings;
    m_odoKm = settings.value(QStringLiteral("trip/odometer"), 0.0).toDouble();
    m_tripAKm = settings.value(QStringLiteral("trip/a"), 0.0).toDouble();
    m_tripBKm = settings.value(QStringLiteral("trip/b"), 0.0).toDouble();

    m_saveTimer.setInterval(30000);
    connect(&m_saveTimer, &QTimer::timeout, this, &VehicleData::saveOdometer);
    m_saveTimer.start();
}

VehicleData::~VehicleData()
{
    saveOdometer();
}

VehicleSignal *VehicleData::signal(SignalId id) const
{
    const int i = static_cast<int>(id);
    return (i >= 0 && i < m_signals.size()) ? m_signals[i] : nullptr;
}

VehicleSignal *VehicleData::signalByKey(const QString &key) const
{
    const int id = Vehicle::idForKey(key);
    return id >= 0 ? signal(static_cast<SignalId>(id)) : nullptr;
}

int VehicleData::idForKey(const QString &key) const
{
    return Vehicle::idForKey(key);
}

void VehicleData::resetForNewSource()
{
    for (auto *s : std::as_const(m_signals))
        s->resetState();
    if (m_linkUp) {
        m_linkUp = false;
        emit linkUpChanged();
    }
    m_lastSpeedMono = -1;
    m_sourceState.clear();
    m_vehicleName.clear();
    m_sourcePeer.clear();
    m_sourceError.clear();
    emit sourceInfoChanged();
    emit gearTextChanged();
}

void VehicleData::onCapabilitiesChanged(const QList<int> &supportedIds)
{
    for (int i = 0; i < m_signals.size(); ++i)
        m_signals[i]->setSupported(supportedIds.contains(i));
}

void VehicleData::onSourceInfoChanged(const QVariantMap &info)
{
    m_sourceState = info.value(QStringLiteral("state")).toString();
    m_vehicleName = info.value(QStringLiteral("vehicle")).toString();
    m_sourcePeer = info.value(QStringLiteral("peer")).toString();
    m_sourceError = info.value(QStringLiteral("error")).toString();

    const QVariantMap timeouts = info.value(QStringLiteral("timeouts")).toMap();
    for (auto it = timeouts.cbegin(); it != timeouts.cend(); ++it) {
        if (auto *s = signal(static_cast<SignalId>(Vehicle::idForKey(it.key()))))
            s->setTimeoutMs(it.value().toInt());
    }
    emit sourceInfoChanged();
    emit sourceMetaReceived(info);
}

QString VehicleData::gearText() const
{
    auto *g = gearPosition();
    if (!g->isValid())
        return QStringLiteral("-");
    const int gear = static_cast<int>(std::lround(g->value()));
    if (gear < 0)
        return QStringLiteral("R");
    if (gear == 0)
        return QStringLiteral("N");
    return QString::number(gear);
}

void VehicleData::resetTripA()
{
    m_tripAKm = 0.0;
    emit tripChanged();
    saveOdometer();
}

void VehicleData::resetTripB()
{
    m_tripBKm = 0.0;
    emit tripChanged();
    saveOdometer();
}

void VehicleData::onSample(SignalId id, double value, qint64 monoMs)
{
    if (!m_linkUp)
        onLinkStateChanged(true); // サンプルが届いた = 通信路は生きている
    if (auto *s = signal(id))
        s->ingest(value, monoMs);
}

void VehicleData::onSensorFault(SignalId id, const QString &reason, qint64 monoMs)
{
    if (auto *s = signal(id))
        s->reportSensorFault(reason, monoMs);
}

void VehicleData::onLinkStateChanged(bool up)
{
    if (m_linkUp == up)
        return;
    m_linkUp = up;
    for (auto *s : std::as_const(m_signals))
        s->setLinkUp(up);
    if (!up)
        m_lastSpeedMono = -1;
    emit linkUpChanged();
}

void VehicleData::integrateDistance(double kmh, qint64 monoMs)
{
    if (m_lastSpeedMono >= 0) {
        const double dt = (monoMs - m_lastSpeedMono) / 1000.0;
        // 長い欠落区間は積算しない (推定で距離を作らない)
        if (dt > 0.0 && dt < 1.0) {
            const double km = (kmh + m_lastSpeedKmh) * 0.5 / 3600.0 * dt;
            m_odoKm += km;
            m_tripAKm += km;
            m_tripBKm += km;
        }
    }
    m_lastSpeedMono = monoMs;
    m_lastSpeedKmh = kmh;

    // 表示単位 (0.1 km) が変わったときだけ通知
    const qint64 key = static_cast<qint64>(m_tripAKm * 10.0) ^ (static_cast<qint64>(m_tripBKm * 10.0) << 1)
                     ^ (static_cast<qint64>(m_odoKm) << 20);
    if (key != m_lastTripEmitKey) {
        m_lastTripEmitKey = key;
        emit tripChanged();
    }
}

void VehicleData::saveOdometer()
{
    QSettings settings;
    settings.setValue(QStringLiteral("trip/odometer"), m_odoKm);
    settings.setValue(QStringLiteral("trip/a"), m_tripAKm);
    settings.setValue(QStringLiteral("trip/b"), m_tripBKm);
}
