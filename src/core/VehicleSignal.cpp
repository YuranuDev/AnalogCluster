#include "VehicleSignal.h"

#include <QDateTime>
#include <algorithm>
#include <cmath>
#include <limits>

VehicleSignal::VehicleSignal(const QString &key, const QString &displayName, const QString &unit,
                             double minPlausible, double maxPlausible, int timeoutMs,
                             QObject *parent)
    : QObject(parent)
    , m_key(key)
    , m_displayName(displayName)
    , m_unit(unit)
    , m_min(minPlausible)
    , m_max(maxPlausible)
    , m_defaultTimeoutMs(timeoutMs)
    , m_timeoutMs(timeoutMs)
{
}

double VehicleSignal::value() const
{
    return m_status == Ok ? m_value : std::numeric_limits<double>::quiet_NaN();
}

QString VehicleSignal::statusText() const
{
    switch (m_status) {
    case NoData:      return QStringLiteral("未受信");
    case Ok:          return QStringLiteral("正常");
    case Stale:       return QStringLiteral("通信途絶");
    case LinkDown:    return QStringLiteral("通信断");
    case SensorFault: return QStringLiteral("センサー異常");
    case OutOfRange:  return QStringLiteral("異常値");
    case Unsupported: return QStringLiteral("非対応");
    }
    return {};
}

void VehicleSignal::ingest(double value, qint64 monoMs)
{
    ++m_updateCount;
    m_supported = true; // 値が届いた = このソースは対応している
    if (m_lastSampleMono >= 0) {
        const double dt = (monoMs - m_lastSampleMono) / 1000.0;
        if (dt > 0.0) {
            const double inst = 1.0 / dt;
            m_rateHz = (m_rateHz <= 0.0) ? inst : m_rateHz * 0.9 + inst * 0.1;
        }
    }
    m_lastSampleMono = monoMs;
    m_lastMessageMono = monoMs;
    m_lastEpochMs = QDateTime::currentMSecsSinceEpoch();
    m_raw = value;

    if (!std::isfinite(value) || value < m_min || value > m_max) {
        setStatus(OutOfRange, QStringLiteral("範囲外の値 %1 %2").arg(value, 0, 'f', 1).arg(m_unit));
        emit valueChanged();
        return;
    }

    m_value = value;
    setStatus(Ok);
    emit valueChanged();
    emit sampleAccepted(value, monoMs);
}

void VehicleSignal::reportSensorFault(const QString &reason, qint64 monoMs)
{
    m_lastMessageMono = monoMs;
    setStatus(SensorFault, reason);
}

void VehicleSignal::setLinkUp(bool up)
{
    if (!m_supported)
        return; // 非対応の信号は通信状態に関係なく「非対応」のまま
    if (!up)
        setStatus(LinkDown, QStringLiteral("通信路切断"));
    else if (m_status == LinkDown)
        setStatus(NoData, QStringLiteral("再接続待ち"));
}

void VehicleSignal::tick(qint64 monoMs)
{
    const qint64 newAge = m_lastSampleMono < 0 ? -1 : monoMs - m_lastSampleMono;
    if (newAge != m_ageMs) {
        m_ageMs = newAge;
        if (m_ageMs > 2 * m_timeoutMs)
            m_rateHz = 0.0;
        emit ageChanged();
    }

    // サンプルも異常報告も来なくなったら、どの状態であっても通信途絶として扱う
    if (m_status == Ok || m_status == SensorFault || m_status == OutOfRange) {
        if (m_lastMessageMono >= 0 && monoMs - m_lastMessageMono > m_timeoutMs)
            setStatus(Stale, QStringLiteral("%1 ms 以上更新なし").arg(m_timeoutMs));
    }
}

void VehicleSignal::setSupported(bool supported)
{
    if (m_supported == supported)
        return;
    m_supported = supported;
    if (!supported)
        setStatus(Unsupported, QStringLiteral("データソースが提供しない項目"));
    else if (m_status == Unsupported)
        setStatus(NoData);
}

void VehicleSignal::setTimeoutMs(int ms)
{
    ms = std::clamp(ms, 50, 60000);
    if (ms == m_timeoutMs)
        return;
    m_timeoutMs = ms;
    emit timeoutChanged();
}

void VehicleSignal::resetState()
{
    m_supported = true;
    m_lastSampleMono = -1;
    m_lastMessageMono = -1;
    m_ageMs = -1;
    m_rateHz = 0.0;
    setTimeoutMs(m_defaultTimeoutMs);
    setStatus(NoData);
    emit ageChanged();
}

void VehicleSignal::setStatus(Status s, const QString &reason)
{
    if (s == m_status && reason == m_reason)
        return;
    const bool wasFault = m_status != Ok && m_status != NoData && m_status != Unsupported;
    const bool isFault = s != Ok && s != NoData && s != Unsupported;
    if (isFault && (!wasFault || s != m_status))
        ++m_faultCount;
    m_status = s;
    m_reason = reason;
    emit statusChanged();
    emit valueChanged(); // value() は status に依存する
}
