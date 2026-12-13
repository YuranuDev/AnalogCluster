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

// 昼: 白い印刷文字 / 夜: 電球照明らしい淡い暖色
QColor DayNightController::scaleColor() const     { return blend(QColor(0xF2, 0xEE, 0xE6), QColor(0xFF, 0xDF, 0xAE)); }
QColor DayNightController::legendColor() const    { return blend(QColor(0xC9, 0xC4, 0xBA), QColor(0xE6, 0xC4, 0x8E)); }
QColor DayNightController::needleColor() const    { return blend(QColor(0xFF, 0x4B, 0x1F), QColor(0xFF, 0x5E, 0x26)); }
QColor DayNightController::backlightColor() const { return blend(QColor(0xFF, 0xF3, 0xDC), QColor(0xFF, 0xB8, 0x60)); }
QColor DayNightController::redColor() const       { return blend(QColor(0xE3, 0x26, 0x2A), QColor(0xFF, 0x3A, 0x2E)); }
QColor DayNightController::amberColor() const     { return blend(QColor(0xFF, 0x9A, 0x1F), QColor(0xFF, 0xA2, 0x34)); }
QColor DayNightController::displayColor() const   { return blend(QColor(0xEE, 0xE8, 0xDA), QColor(0xFF, 0xD2, 0x96)); }
