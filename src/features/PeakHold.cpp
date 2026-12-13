#include "PeakHold.h"

#include "VehicleData.h"

#include <QSettings>

PeakHold::PeakHold(VehicleData *vehicle, QObject *parent)
    : QObject(parent)
{
    m_showMarkers = QSettings().value(QStringLiteral("peak/showMarkers"), true).toBool();

    auto hook = [this](VehicleSignal *sig, double PeakHold::*maxV, bool PeakHold::*has, QDateTime PeakHold::*when) {
        connect(sig, &VehicleSignal::sampleAccepted, this, [this, maxV, has, when](double v, qint64) {
            bool dirty = false;
            track(v, this->*maxV, this->*has, this->*when, dirty);
            if (dirty)
                emit changed();
        });
    };
    hook(vehicle->rpm(), &PeakHold::m_maxRpm, &PeakHold::m_hasRpm, &PeakHold::m_rpmTime);
    hook(vehicle->speed(), &PeakHold::m_maxSpeed, &PeakHold::m_hasSpeed, &PeakHold::m_speedTime);
    hook(vehicle->intakePressure(), &PeakHold::m_maxBoost, &PeakHold::m_hasBoost, &PeakHold::m_boostTime);
}

void PeakHold::track(double v, double &maxV, bool &has, QDateTime &when, bool &dirty)
{
    if (!has || v > maxV) {
        maxV = v;
        has = true;
        when = QDateTime::currentDateTime();
        dirty = true;
    }
}

void PeakHold::setShowMarkers(bool show)
{
    if (m_showMarkers == show)
        return;
    m_showMarkers = show;
    QSettings().setValue(QStringLiteral("peak/showMarkers"), show);
    emit showMarkersChanged();
}

void PeakHold::resetAll()
{
    m_hasRpm = m_hasSpeed = m_hasBoost = false;
    m_maxRpm = m_maxSpeed = m_maxBoost = 0.0;
    m_rpmTime = m_speedTime = m_boostTime = QDateTime();
    emit changed();
}

void PeakHold::resetRpm()
{
    m_hasRpm = false;
    m_maxRpm = 0.0;
    m_rpmTime = QDateTime();
    emit changed();
}

void PeakHold::resetSpeed()
{
    m_hasSpeed = false;
    m_maxSpeed = 0.0;
    m_speedTime = QDateTime();
    emit changed();
}

void PeakHold::resetBoost()
{
    m_hasBoost = false;
    m_maxBoost = 0.0;
    m_boostTime = QDateTime();
    emit changed();
}
