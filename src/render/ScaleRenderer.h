#pragma once

#include "GaugeLayerItem.h"

#include <QColor>
#include <QFont>

// 目盛り・数字・レッドゾーン帯。透過照明された印刷インクを再現する。
class ScaleRenderer : public GaugeLayerItem
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(QColor color MEMBER m_color NOTIFY propertiesChanged)
    Q_PROPERTY(QColor redColor MEMBER m_redColor NOTIFY propertiesChanged)
    Q_PROPERTY(QColor cautionColor MEMBER m_cautionColor NOTIFY propertiesChanged)
    Q_PROPERTY(double outerRadius MEMBER m_outerRadius NOTIFY propertiesChanged)   // 半径比
    Q_PROPERTY(double majorLength MEMBER m_majorLength NOTIFY propertiesChanged)
    Q_PROPERTY(double minorLength MEMBER m_minorLength NOTIFY propertiesChanged)
    Q_PROPERTY(double majorWidth MEMBER m_majorWidth NOTIFY propertiesChanged)
    Q_PROPERTY(double minorWidth MEMBER m_minorWidth NOTIFY propertiesChanged)
    Q_PROPERTY(double numberSize MEMBER m_numberSize NOTIFY propertiesChanged)
    Q_PROPERTY(double labelInset MEMBER m_labelInset NOTIFY propertiesChanged)     // 目盛り外周から数字中心までの距離 (半径比)
    Q_PROPERTY(double bandWidth MEMBER m_bandWidth NOTIFY propertiesChanged)       // レッドゾーン帯の太さ (半径比)
    Q_PROPERTY(double diffusion MEMBER m_diffusion NOTIFY propertiesChanged)       // 光の拡散 (0..1)
    Q_PROPERTY(bool showNumbers MEMBER m_showNumbers NOTIFY propertiesChanged)
    Q_PROPERTY(double tickInset MEMBER m_tickInset NOTIFY propertiesChanged)        // トラック外周から目盛り外端までの距離 (半径比)
    Q_PROPERTY(int numberWeight MEMBER m_numberWeight NOTIFY propertiesChanged)     // QFont::Weight (100～900)
    Q_PROPERTY(QColor minorColor MEMBER m_minorColor NOTIFY propertiesChanged)      // 小目盛りの色 (無効色なら color)
    Q_PROPERTY(bool showBands MEMBER m_showBands NOTIFY propertiesChanged)

public:
    explicit ScaleRenderer(QQuickItem *parent = nullptr);
    void paint(QPainter *painter) override;

signals:
    void propertiesChanged();

private:
    QColor m_color = QColor(0xF2, 0xEE, 0xE6);
    QColor m_redColor = QColor(0xE3, 0x26, 0x2A);
    QColor m_cautionColor = QColor(0xFF, 0x9A, 0x1F);
    double m_outerRadius = 0.86;
    double m_majorLength = 0.10;
    double m_minorLength = 0.048;
    double m_majorWidth = 0.016;
    double m_minorWidth = 0.007;
    double m_numberSize = 0.12;
    double m_labelInset = 0.22;
    double m_bandWidth = 0.030;
    double m_diffusion = 1.0;
    bool m_showNumbers = true;
    double m_tickInset = 0.0;
    int m_numberWeight = QFont::DemiBold;
    QColor m_minorColor;
    bool m_showBands = true;
};
