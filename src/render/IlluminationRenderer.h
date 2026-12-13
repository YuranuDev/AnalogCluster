#pragma once

#include "GaugeLayerItem.h"

#include <QColor>
#include <QVariantList>

// 物理メーターの透過照明 (文字盤外周の電球からの光漏れ) を再現する層。
// 強さは QML 側の opacity で調光する。
class IlluminationRenderer : public GaugeLayerItem
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(QColor color MEMBER m_color NOTIFY propertiesChanged)
    Q_PROPERTY(QVariantList lampAngles MEMBER m_lampAngles NOTIFY propertiesChanged) // 電球位置 (度)
    Q_PROPERTY(double faceRadius MEMBER m_faceRadius NOTIFY propertiesChanged)
    Q_PROPERTY(double intensity MEMBER m_intensity NOTIFY propertiesChanged)

public:
    explicit IlluminationRenderer(QQuickItem *parent = nullptr);
    void paint(QPainter *painter) override;

signals:
    void propertiesChanged();

private:
    QColor m_color = QColor(0xFF, 0xF3, 0xDC);
    QVariantList m_lampAngles = {-140.0, 140.0, 0.0};
    double m_faceRadius = 0.93;
    double m_intensity = 1.0;
};
