#include "SensorDiagnostics.h"

#include "VehicleData.h"

#include <QDateTime>
#include <cmath>

SensorDiagnostics::SensorDiagnostics(VehicleData *vehicle, QObject *parent)
    : QAbstractListModel(parent)
    , m_vehicle(vehicle)
{
    m_timer.setInterval(250);
    connect(&m_timer, &QTimer::timeout, this, [this] {
        if (rowCount() > 0)
            emit dataChanged(index(0), index(rowCount() - 1));
        emit summaryChanged();
    });
}

int SensorDiagnostics::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_vehicle->signalList().size();
}

QVariant SensorDiagnostics::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= rowCount())
        return {};
    const VehicleSignal *s = m_vehicle->signalList().at(index.row());
    switch (role) {
    case KeyRole:    return s->key();
    case NameRole:   return s->displayName();
    case UnitRole:   return s->unit();
    case ValueTextRole: {
        if (s->updateCount() == 0)
            return QStringLiteral("—");
        const QString v = QString::number(s->lastValue(), 'f', std::abs(s->lastValue()) < 100.0 ? 1 : 0);
        // 無効値は値の前に印を付けて、正常値と見間違えないようにする
        return s->isValid() ? v : QStringLiteral("✕ ") + v;
    }
    case StatusRole:     return int(s->status());
    case StatusTextRole: return s->statusText();
    case CategoryRole:
        if (s->isValid())
            return QStringLiteral("正常");
        if (!s->isSupported())
            return QStringLiteral("非対応");
        if (s->isSensorFault())
            return QStringLiteral("センサー異常");
        if (s->isCommFault())
            return QStringLiteral("通信異常");
        return QStringLiteral("未受信");
    case AgeTextRole:
        return s->ageMs() < 0 ? QStringLiteral("—") : QStringLiteral("%1 ms").arg(s->ageMs());
    case RateTextRole:
        return QStringLiteral("%1 Hz").arg(s->updateRateHz(), 0, 'f', 1);
    case UpdateCountRole: return s->updateCount();
    case FaultCountRole:  return s->faultCount();
    case LastUpdateRole:
        return s->lastUpdateEpochMs() > 0
            ? QDateTime::fromMSecsSinceEpoch(s->lastUpdateEpochMs()).toString(QStringLiteral("HH:mm:ss.zzz"))
            : QStringLiteral("—");
    case ReasonRole: return s->faultReason();
    default:
        return {};
    }
}

QHash<int, QByteArray> SensorDiagnostics::roleNames() const
{
    return {
        {KeyRole, "key"},
        {NameRole, "name"},
        {UnitRole, "unit"},
        {ValueTextRole, "valueText"},
        {StatusRole, "status"},
        {StatusTextRole, "statusText"},
        {CategoryRole, "category"},
        {AgeTextRole, "ageText"},
        {RateTextRole, "rateText"},
        {UpdateCountRole, "updateCount"},
        {FaultCountRole, "faultCount"},
        {LastUpdateRole, "lastUpdate"},
        {ReasonRole, "reason"},
    };
}

void SensorDiagnostics::setActive(bool a)
{
    if (a == active())
        return;
    if (a)
        m_timer.start();
    else
        m_timer.stop();
    emit activeChanged();
}

int SensorDiagnostics::okCount() const
{
    int n = 0;
    for (const VehicleSignal *s : m_vehicle->signalList())
        n += s->isValid() ? 1 : 0;
    return n;
}

int SensorDiagnostics::faultCount() const
{
    int n = 0;
    for (const VehicleSignal *s : m_vehicle->signalList())
        n += (!s->isValid() && s->isSupported()) ? 1 : 0;
    return n;
}
