#pragma once

#include <QColor>
#include <QObject>
#include <QVariantAnimation>
#include <QtQml/qqmlregistration.h>

// 昼夜の照明切り替え。Auto のときは車両ライト信号に連動する。
// nightFactor (0=昼, 1=夜) をなめらかに遷移させ、各色はそれに応じて補間する。
class DayNightController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("DayNightController is provided by Cluster")

    Q_PROPERTY(Mode mode READ mode WRITE setMode NOTIFY modeChanged)
    Q_PROPERTY(QString modeText READ modeText NOTIFY modeChanged)
    Q_PROPERTY(bool headlightOn READ headlightOn WRITE setHeadlightOn NOTIFY headlightOnChanged)
    Q_PROPERTY(bool night READ night NOTIFY nightChanged)
    Q_PROPERTY(double nightFactor READ nightFactor NOTIFY colorsChanged)
    Q_PROPERTY(QColor scaleColor READ scaleColor NOTIFY colorsChanged)
    Q_PROPERTY(QColor legendColor READ legendColor NOTIFY colorsChanged)
    Q_PROPERTY(QColor needleColor READ needleColor NOTIFY colorsChanged)
    Q_PROPERTY(QColor backlightColor READ backlightColor NOTIFY colorsChanged)
    Q_PROPERTY(QColor redColor READ redColor NOTIFY colorsChanged)
    Q_PROPERTY(QColor amberColor READ amberColor NOTIFY colorsChanged)
    Q_PROPERTY(QColor displayColor READ displayColor NOTIFY colorsChanged)
    Q_PROPERTY(QColor accentColor READ accentColor NOTIFY colorsChanged)
    Q_PROPERTY(QColor greenColor READ greenColor NOTIFY colorsChanged)
    Q_PROPERTY(QColor blueColor READ blueColor NOTIFY colorsChanged)
    Q_PROPERTY(QColor trackColor READ trackColor NOTIFY colorsChanged)
    Q_PROPERTY(QColor subtleColor READ subtleColor NOTIFY colorsChanged)

public:
    enum Mode { Auto, Day, Night };
    Q_ENUM(Mode)

    explicit DayNightController(QObject *parent = nullptr);

    Mode mode() const { return m_mode; }
    void setMode(Mode m);
    QString modeText() const;
    bool headlightOn() const { return m_headlight; }
    void setHeadlightOn(bool on);
    bool night() const;
    double nightFactor() const { return m_factor; }

    QColor scaleColor() const;
    QColor legendColor() const;
    QColor needleColor() const;
    QColor backlightColor() const;
    QColor redColor() const;
    QColor amberColor() const;
    QColor displayColor() const;
    QColor accentColor() const;
    QColor greenColor() const;
    QColor blueColor() const;
    QColor trackColor() const;
    QColor subtleColor() const;

    Q_INVOKABLE void cycleMode();

signals:
    void modeChanged();
    void headlightOnChanged();
    void nightChanged();
    void colorsChanged();

private:
    void retarget();
    QColor blend(const QColor &day, const QColor &night) const;

    Mode m_mode = Auto;
    bool m_headlight = false;
    bool m_lastNight = false;
    double m_factor = 0.0;
    QVariantAnimation m_anim;
};
