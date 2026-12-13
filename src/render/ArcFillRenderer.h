#pragma once

#include "GaugeSpec.h"

#include <QColor>
#include <QPointer>
#include <QQuickItem>
#include <QtQml/qqmlregistration.h>

// 目盛りのトラックを「最小値から現在値まで」光らせる帯 (モダン表示の主役)。
// Scene Graph の頂点カラー付きリボンで描き、値が変わるたびにジオメトリだけ作り直す (数百頂点)。
// value には針の表示値 (NeedleRenderer.displayValue) を渡すと、針と完全に同期して伸び縮みする。
class ArcFillRenderer : public QQuickItem
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(GaugeSpec *spec READ spec WRITE setSpec NOTIFY specChanged)
    Q_PROPERTY(double value READ value WRITE setValue NOTIFY valueChanged)
    Q_PROPERTY(double radiusRatio MEMBER m_radiusRatio NOTIFY appearanceChanged)   // 帯の外周 (半径比)
    Q_PROPERTY(double widthRatio MEMBER m_widthRatio NOTIFY appearanceChanged)     // 帯の太さ (半径比)
    Q_PROPERTY(QColor startColor MEMBER m_startColor NOTIFY appearanceChanged)     // 始点の色 (アルファ込み)
    Q_PROPERTY(QColor endColor MEMBER m_endColor NOTIFY appearanceChanged)         // 先端の色
    Q_PROPERTY(QColor redColor MEMBER m_redColor NOTIFY appearanceChanged)         // レッドゾーン内の色
    Q_PROPERTY(double tailLength MEMBER m_tailLength NOTIFY appearanceChanged)     // 先端からこの角度 (度) より手前は startColor へ減衰。0 で全体グラデーション

public:
    explicit ArcFillRenderer(QQuickItem *parent = nullptr);

    GaugeSpec *spec() const { return m_spec; }
    void setSpec(GaugeSpec *spec);
    double value() const { return m_value; }
    void setValue(double v);

signals:
    void specChanged();
    void valueChanged();
    void appearanceChanged();

protected:
    QSGNode *updatePaintNode(QSGNode *oldNode, UpdatePaintNodeData *) override;

private:
    QPointer<GaugeSpec> m_spec;
    QMetaObject::Connection m_specConnection;
    double m_value = 0.0;
    double m_radiusRatio = 0.86;
    double m_widthRatio = 0.035;
    QColor m_startColor = QColor(255, 255, 255, 20);
    QColor m_endColor = QColor(255, 255, 255, 200);
    QColor m_redColor = QColor(0xFF, 0x3B, 0x30);
    double m_tailLength = 0.0;
};
