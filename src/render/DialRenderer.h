#pragma once

#include "GaugeLayerItem.h"

#include <QColor>

// 文字盤。モダン表示: ベゼルなしのごく薄い円盤・外周のヘアライン・目盛りトラック・単位表記。
class DialRenderer : public GaugeLayerItem
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(QString legend MEMBER m_legend NOTIFY propertiesChanged)
    Q_PROPERTY(QString subLegend MEMBER m_subLegend NOTIFY propertiesChanged)
    Q_PROPERTY(QColor legendColor MEMBER m_legendColor NOTIFY propertiesChanged)
    Q_PROPERTY(double legendY MEMBER m_legendY NOTIFY propertiesChanged)        // 中心からの縦位置 (半径比, 上がマイナス)
    Q_PROPERTY(double legendSize MEMBER m_legendSize NOTIFY propertiesChanged)  // 半径比
    Q_PROPERTY(QColor faceColor MEMBER m_faceColor NOTIFY propertiesChanged)    // 円盤の中心色 (外周は透明へ)
    Q_PROPERTY(QColor ringColor MEMBER m_ringColor NOTIFY propertiesChanged)    // 外周ヘアライン
    Q_PROPERTY(QColor trackColor MEMBER m_trackColor NOTIFY propertiesChanged)  // 目盛りトラック
    Q_PROPERTY(double trackRadius MEMBER m_trackRadius NOTIFY propertiesChanged) // トラック外周 (半径比)
    Q_PROPERTY(double trackWidth MEMBER m_trackWidth NOTIFY propertiesChanged)   // 半径比
    Q_PROPERTY(bool showRing MEMBER m_showRing NOTIFY propertiesChanged)

public:
    explicit DialRenderer(QQuickItem *parent = nullptr);
    void paint(QPainter *painter) override;

signals:
    void propertiesChanged();

private:
    QString m_legend;
    QString m_subLegend;
    QColor m_legendColor = QColor(0x8A, 0x92, 0x9C);
    double m_legendY = 0.62;
    double m_legendSize = 0.05;
    QColor m_faceColor = QColor(0x12, 0x16, 0x1C);
    QColor m_ringColor = QColor(0x2A, 0x30, 0x38);
    QColor m_trackColor = QColor(0x1A, 0x1E, 0x25);
    double m_trackRadius = 0.86;
    double m_trackWidth = 0.035;
    bool m_showRing = true;
};
