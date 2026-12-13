#pragma once

#include <QObject>
#include <QtQml/qqmlregistration.h>

class DayNightController;

// 照明の明るさ。昼/夜それぞれのマスター輝度と、文字盤・目盛り・針・警告灯の個別トリムを持つ。
// 出力は各層の opacity (0..1) として QML に渡し、テクスチャの再描画を発生させない。
class BrightnessController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("BrightnessController is provided by Cluster")

    Q_PROPERTY(double dayLevel READ dayLevel WRITE setDayLevel NOTIFY inputsChanged)
    Q_PROPERTY(double nightLevel READ nightLevel WRITE setNightLevel NOTIFY inputsChanged)
    Q_PROPERTY(double dialTrim READ dialTrim WRITE setDialTrim NOTIFY inputsChanged)
    Q_PROPERTY(double scaleTrim READ scaleTrim WRITE setScaleTrim NOTIFY inputsChanged)
    Q_PROPERTY(double needleTrim READ needleTrim WRITE setNeedleTrim NOTIFY inputsChanged)
    Q_PROPERTY(double lampTrim READ lampTrim WRITE setLampTrim NOTIFY inputsChanged)

    Q_PROPERTY(double master READ master NOTIFY outputsChanged)
    Q_PROPERTY(double dialOpacity READ dialOpacity NOTIFY outputsChanged)
    Q_PROPERTY(double glowOpacity READ glowOpacity NOTIFY outputsChanged)
    Q_PROPERTY(double scaleOpacity READ scaleOpacity NOTIFY outputsChanged)
    Q_PROPERTY(double needleOpacity READ needleOpacity NOTIFY outputsChanged)
    Q_PROPERTY(double lampOpacity READ lampOpacity NOTIFY outputsChanged)
    Q_PROPERTY(double displayOpacity READ displayOpacity NOTIFY outputsChanged)

public:
    explicit BrightnessController(DayNightController *dayNight, QObject *parent = nullptr);

    double dayLevel() const { return m_day; }
    void setDayLevel(double v);
    double nightLevel() const { return m_night; }
    void setNightLevel(double v);
    double dialTrim() const { return m_dialTrim; }
    void setDialTrim(double v);
    double scaleTrim() const { return m_scaleTrim; }
    void setScaleTrim(double v);
    double needleTrim() const { return m_needleTrim; }
    void setNeedleTrim(double v);
    double lampTrim() const { return m_lampTrim; }
    void setLampTrim(double v);

    double master() const;
    double dialOpacity() const;
    double glowOpacity() const;
    double scaleOpacity() const;
    double needleOpacity() const;
    double lampOpacity() const;
    double displayOpacity() const;

    // 現在のモード (昼/夜) のマスター輝度を増減する
    Q_INVOKABLE void step(double delta);

signals:
    void inputsChanged();
    void outputsChanged();

private:
    void setValue(double &member, double v, const char *key);
    static double toOpacity(double level, double floor);

    DayNightController *m_dayNight;
    double m_day = 1.0;
    double m_night = 0.6;
    double m_dialTrim = 1.0;
    double m_scaleTrim = 1.0;
    double m_needleTrim = 1.0;
    double m_lampTrim = 1.0;
};
