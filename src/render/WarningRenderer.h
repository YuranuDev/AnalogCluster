#pragma once

#include "GaugeLayerItem.h"

#include <QColor>

// 警告表示。2つのモードを持つ。
//  Lamp: 文字入りの警告灯窓 (消灯時もスモーク窓として見える)
//  Arc : 文字盤の一部 (指定した値範囲の帯) を点灯させる
// 点滅は QML 側で active を切り替えて行う。
class WarningRenderer : public GaugeLayerItem
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(Mode mode MEMBER m_mode NOTIFY propertiesChanged)
    Q_PROPERTY(bool active MEMBER m_active NOTIFY propertiesChanged)
    Q_PROPERTY(QColor color MEMBER m_color NOTIFY propertiesChanged)
    Q_PROPERTY(QString text MEMBER m_text NOTIFY propertiesChanged)
    Q_PROPERTY(double fromValue MEMBER m_fromValue NOTIFY propertiesChanged)
    Q_PROPERTY(double toValue MEMBER m_toValue NOTIFY propertiesChanged)
    Q_PROPERTY(double radiusRatio MEMBER m_radiusRatio NOTIFY propertiesChanged)
    Q_PROPERTY(double thicknessRatio MEMBER m_thicknessRatio NOTIFY propertiesChanged)

public:
    enum Mode { Lamp, Arc };
    Q_ENUM(Mode)

    explicit WarningRenderer(QQuickItem *parent = nullptr);
    void paint(QPainter *painter) override;

signals:
    void propertiesChanged();

private:
    void paintLamp(QPainter *p);
    void paintArc(QPainter *p);

    Mode m_mode = Lamp;
    bool m_active = false;
    QColor m_color = QColor(0xFF, 0x9A, 0x1F);
    QString m_text;
    double m_fromValue = 0.0;
    double m_toValue = 0.0;
    double m_radiusRatio = 0.70;
    double m_thicknessRatio = 0.03;
};
