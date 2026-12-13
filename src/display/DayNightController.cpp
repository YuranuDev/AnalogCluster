#include "DayNightController.h"

#include "GaugeMath.h"

#include <QSettings>

DayNightController::DayNightController(QObject *parent)
    : QObject(parent)
{
    m_mode = static_cast<Mode>(QSettings().value(QStringLiteral("display/dayNightMode"), int(Auto)).toInt());
    m_factor = night() ? 1.0 : 0.0;
    m_lastNight = night();

    m_anim.setDuration(500);
    m_anim.setEasingCurve(QEasingCurve::InOutQuad);
    connect(&m_anim, &QVariantAnimation::valueChanged, this, [this](const QVariant &v) {
        m_factor = v.toDouble();
        emit colorsChanged();
    });
}

void DayNightController::setMode(Mode m)
{
    if (m_mode == m)
        return;
    m_mode = m;
    QSettings().setValue(QStringLiteral("display/dayNightMode"), int(m));
    emit modeChanged();
    retarget();
}

QString DayNightController::modeText() const
{
    switch (m_mode) {
    case Auto:  return QStringLiteral("AUTO");
    case Day:   return QStringLiteral("DAY");
    case Night: return QStringLiteral("NIGHT");
    }
    return {};
}

void DayNightController::setHeadlightOn(bool on)
{
    if (m_headlight == on)
        return;
    m_headlight = on;
    emit headlightOnChanged();
    retarget();
}

bool DayNightController::night() const
{
    switch (m_mode) {
    case Day:   return false;
    case Night: return true;
    case Auto:  return m_headlight;
    }
    return false;
}

void DayNightController::cycleMode()
{
    setMode(static_cast<Mode>((int(m_mode) + 1) % 3));
}

void DayNightController::retarget()
{
    const bool n = night();
    if (n != m_lastNight) {
        m_lastNight = n;
        emit nightChanged();
    }
    const double target = n ? 1.0 : 0.0;
    if (qFuzzyCompare(1.0 + m_factor, 1.0 + target))
        return;
    m_anim.stop();
    m_anim.setStartValue(m_factor);
    m_anim.setEndValue(target);
    m_anim.start();
}

QColor DayNightController::blend(const QColor &day, const QColor &night) const
{
    return GaugeMath::mix(day, night, m_factor);
}

// モダン表示のパレット。昼はコントラスト高め、夜は白を抑えて目に優しく。
QColor DayNightController::scaleColor() const     { return blend(QColor(0xE8, 0xEB, 0xF0), QColor(0xC4, 0xCA, 0xD3)); }
QColor DayNightController::legendColor() const    { return blend(QColor(0x80, 0x89, 0x94), QColor(0x6B, 0x73, 0x7E)); }
QColor DayNightController::needleColor() const    { return blend(QColor(0xFF, 0x6A, 0x3D), QColor(0xFF, 0x5E, 0x33)); }
QColor DayNightController::accentColor() const    { return needleColor(); }
QColor DayNightController::backlightColor() const { return blend(QColor(0x9F, 0xB4, 0xD0), QColor(0x7D, 0x93, 0xB2)); }
QColor DayNightController::redColor() const       { return blend(QColor(0xFF, 0x3B, 0x30), QColor(0xF0, 0x38, 0x2E)); }
QColor DayNightController::amberColor() const     { return blend(QColor(0xFF, 0xB0, 0x20), QColor(0xF0, 0xA2, 0x1C)); }
QColor DayNightController::greenColor() const     { return blend(QColor(0x2E, 0xD1, 0x6A), QColor(0x29, 0xB8, 0x5E)); }
QColor DayNightController::blueColor() const      { return blend(QColor(0x3D, 0x8B, 0xFF), QColor(0x36, 0x7C, 0xE8)); }
QColor DayNightController::displayColor() const   { return blend(QColor(0xF4, 0xF6, 0xF9), QColor(0xD8, 0xDD, 0xE4)); }
QColor DayNightController::trackColor() const     { return blend(QColor(0x1C, 0x21, 0x28), QColor(0x15, 0x19, 0x1F)); }
QColor DayNightController::subtleColor() const    { return blend(QColor(0x3A, 0x41, 0x4B), QColor(0x2E, 0x34, 0x3C)); }
