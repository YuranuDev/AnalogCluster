#include "BrightnessController.h"

#include "DayNightController.h"

#include <QSettings>
#include <algorithm>

BrightnessController::BrightnessController(DayNightController *dayNight, QObject *parent)
    : QObject(parent)
    , m_dayNight(dayNight)
{
    QSettings s;
    m_day = s.value(QStringLiteral("brightness/day"), 1.0).toDouble();
    m_night = s.value(QStringLiteral("brightness/night"), 0.6).toDouble();
    m_dialTrim = s.value(QStringLiteral("brightness/dialTrim"), 1.0).toDouble();
    m_scaleTrim = s.value(QStringLiteral("brightness/scaleTrim"), 1.0).toDouble();
    m_needleTrim = s.value(QStringLiteral("brightness/needleTrim"), 1.0).toDouble();
    m_lampTrim = s.value(QStringLiteral("brightness/lampTrim"), 1.0).toDouble();

    connect(dayNight, &DayNightController::colorsChanged, this, &BrightnessController::outputsChanged);
    connect(this, &BrightnessController::inputsChanged, this, &BrightnessController::outputsChanged);
}

void BrightnessController::setValue(double &member, double v, const char *key)
{
    v = std::clamp(v, 0.05, 1.0);
    if (qFuzzyCompare(member, v))
        return;
    member = v;
    QSettings().setValue(QString::fromLatin1(key), v);
    emit inputsChanged();
}

void BrightnessController::setDayLevel(double v)   { setValue(m_day, v, "brightness/day"); }
void BrightnessController::setNightLevel(double v) { setValue(m_night, v, "brightness/night"); }
void BrightnessController::setDialTrim(double v)   { setValue(m_dialTrim, v, "brightness/dialTrim"); }
void BrightnessController::setScaleTrim(double v)  { setValue(m_scaleTrim, v, "brightness/scaleTrim"); }
void BrightnessController::setNeedleTrim(double v) { setValue(m_needleTrim, v, "brightness/needleTrim"); }
void BrightnessController::setLampTrim(double v)   { setValue(m_lampTrim, v, "brightness/lampTrim"); }

void BrightnessController::step(double delta)
{
    if (m_dayNight->night())
        setNightLevel(m_night + delta);
    else
        setDayLevel(m_day + delta);
}

double BrightnessController::master() const
{
    const double f = m_dayNight->nightFactor();
    return m_day + (m_night - m_day) * f;
}

double BrightnessController::toOpacity(double level, double floor)
{
    return std::clamp(floor + (1.0 - floor) * level, 0.0, 1.0);
}

// 黒い文字盤の上に重ねるため、opacity を下げる = そのまま暗くなる
double BrightnessController::dialOpacity() const   { return toOpacity(master() * m_dialTrim, 0.35); }
double BrightnessController::scaleOpacity() const  { return toOpacity(master() * m_scaleTrim, 0.15); }
double BrightnessController::needleOpacity() const { return toOpacity(master() * m_needleTrim, 0.30); }
double BrightnessController::lampOpacity() const   { return toOpacity(master() * m_lampTrim, 0.35); }
double BrightnessController::displayOpacity() const { return toOpacity(master(), 0.25); }

// 照明の光漏れは夜ほど目立つ (昼は外光に負ける)
double BrightnessController::glowOpacity() const
{
    const double f = m_dayNight->nightFactor();
    return std::clamp(master() * m_dialTrim * (0.25 + 0.75 * f), 0.0, 1.0);
}
