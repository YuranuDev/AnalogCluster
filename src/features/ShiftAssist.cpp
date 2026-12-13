#include "ShiftAssist.h"

#include "VehicleData.h"

#include <QSettings>
#include <algorithm>
#include <cmath>

ShiftAssist::ShiftAssist(VehicleData *vehicle, QObject *parent)
    : QObject(parent)
    , m_vehicle(vehicle)
{
    loadSaved();
    m_autoFromSource = QSettings().value(QStringLiteral("shift/autoFromSource"), true).toBool();

    connect(vehicle->rpm(), &VehicleSignal::valueChanged, this, &ShiftAssist::update);
    connect(vehicle->gearPosition(), &VehicleSignal::valueChanged, this, &ShiftAssist::update);
    connect(this, &ShiftAssist::settingsChanged, this, &ShiftAssist::update);
}

void ShiftAssist::loadSaved()
{
    QSettings s;
    m_enabled = s.value(QStringLiteral("shift/enabled"), true).toBool();
    m_target = s.value(QStringLiteral("shift/target"), 6800.0).toDouble();
    m_approach = s.value(QStringLiteral("shift/approach"), 800.0).toDouble();
    m_redline = s.value(QStringLiteral("shift/redline"), 7500.0).toDouble();
    m_topGear = s.value(QStringLiteral("shift/topGear"), 5).toInt();
}

void ShiftAssist::setAutoFromSource(bool on)
{
    if (m_autoFromSource == on)
        return;
    m_autoFromSource = on;
    QSettings().setValue(QStringLiteral("shift/autoFromSource"), on);
    if (!on && m_autoActive)
        clearAutoLimits();
    else if (on && m_lastAutoRedline > 0.0)
        applyAutoLimits(m_lastAutoRedline);
    emit settingsChanged();
}

void ShiftAssist::applyAutoLimits(double redlineRpm)
{
    if (redlineRpm <= 0.0)
        return;
    m_lastAutoRedline = redlineRpm;
    if (!m_autoFromSource)
        return;
    m_redline = std::clamp(std::round(redlineRpm / 100.0) * 100.0, 3000.0, 10000.0);
    m_target = std::clamp(m_redline - 400.0, 2000.0, 10000.0);
    m_autoActive = true;
    emit settingsChanged();
}

void ShiftAssist::clearAutoLimits()
{
    m_lastAutoRedline = 0.0;
    if (!m_autoActive)
        return;
    const bool autoSetting = m_autoFromSource;
    loadSaved();
    m_autoFromSource = autoSetting;
    m_autoActive = false;
    emit settingsChanged();
}

void ShiftAssist::setEnabled(bool e)
{
    if (m_enabled == e)
        return;
    m_enabled = e;
    persist();
    emit settingsChanged();
}

void ShiftAssist::setTargetRpm(double rpm)
{
    rpm = std::clamp(rpm, 2000.0, 10000.0);
    if (qFuzzyCompare(m_target, rpm))
        return;
    m_target = rpm;
    persist();
    emit settingsChanged();
}

void ShiftAssist::setApproachRpm(double rpm)
{
    rpm = std::clamp(rpm, 100.0, 3000.0);
    if (qFuzzyCompare(m_approach, rpm))
        return;
    m_approach = rpm;
    persist();
    emit settingsChanged();
}

void ShiftAssist::setRedlineRpm(double rpm)
{
    rpm = std::clamp(rpm, 3000.0, 10000.0);
    if (qFuzzyCompare(m_redline, rpm))
        return;
    m_redline = rpm;
    persist();
    emit settingsChanged();
}

void ShiftAssist::setTopGear(int g)
{
    g = std::clamp(g, 1, 8);
    if (m_topGear == g)
        return;
    m_topGear = g;
    persist();
    emit settingsChanged();
}

void ShiftAssist::persist()
{
    QSettings s;
    s.setValue(QStringLiteral("shift/enabled"), m_enabled);
    s.setValue(QStringLiteral("shift/target"), m_target);
    s.setValue(QStringLiteral("shift/approach"), m_approach);
    s.setValue(QStringLiteral("shift/redline"), m_redline);
    s.setValue(QStringLiteral("shift/topGear"), m_topGear);
}

void ShiftAssist::update()
{
    int stage = 0;
    double progress = 0.0;
    bool overRev = false;

    VehicleSignal *rpmSig = m_vehicle->rpm();
    if (rpmSig->isValid()) {
        const double rpm = rpmSig->value();
        overRev = rpm >= m_redline;

        if (m_enabled) {
            // ギアが不明なときは「上がある」とみなさず、レッドゾーン表示だけにする
            VehicleSignal *gearSig = m_vehicle->gearPosition();
            const int gear = gearSig->isValid() ? int(std::lround(gearSig->value())) : -99;
            const bool canShiftUp = gear >= 1 && gear < m_topGear;

            if (overRev)
                stage = 3;
            else if (canShiftUp && rpm >= m_target)
                stage = 2;
            else if (canShiftUp && rpm >= m_target - m_approach)
                stage = 1;

            if (canShiftUp)
                progress = std::clamp((rpm - (m_target - m_approach)) / m_approach, 0.0, 1.0);
        }
    }

    if (stage != m_stage || !qFuzzyCompare(1.0 + progress, 1.0 + m_progress) || overRev != m_overRev) {
        m_stage = stage;
        m_progress = progress;
        m_overRev = overRev;
        emit stateChanged();
    }
}
