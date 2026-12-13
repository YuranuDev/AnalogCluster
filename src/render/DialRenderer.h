#pragma once

#include "GaugeLayerItem.h"

#include <QColor>

// 文字盤 (ベゼル・黒い文字盤面・奥行きの落ち影・単位表記)
class DialRenderer : public GaugeLayerItem
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(QString legend MEMBER m_legend NOTIFY propertiesChanged)
    Q_PROPERTY(QString subLegend MEMBER m_subLegend NOTIFY propertiesChanged)
    Q_PROPERTY(QColor legendColor MEMBER m_legendColor NOTIFY propertiesChanged)
    Q_PROPERTY(double legendY MEMBER m_legendY NOTIFY propertiesChanged)        // 中心からの縦位置 (半径比, 上がマイナス)
    Q_PROPERTY(double legendSize MEMBER m_legendSize NOTIFY propertiesChanged)  // 半径比
    Q_PROPERTY(double faceRadius MEMBER m_faceRadius NOTIFY propertiesChanged)  // 半径比
    Q_PROPERTY(bool bezel MEMBER m_bezel NOTIFY propertiesChanged)

public:
    explicit DialRenderer(QQuickItem *parent = nullptr);
    void paint(QPainter *painter) override;

signals:
    void propertiesChanged();

private:
    QString m_legend;
    QString m_subLegend;
    QColor m_legendColor = QColor(0xCF, 0xCA, 0xC0);
    double m_legendY = -0.30;
    double m_legendSize = 0.065;
    double m_faceRadius = 0.93;
    bool m_bezel = true;
};
