#pragma once

#include "GaugeSpec.h"

#include <QAbstractAnimation>
#include <QColor>
#include <QPointer>
#include <QQuickItem>
#include <QtQml/qqmlregistration.h>

class NeedleRenderer;

// 画面の垂直同期 (Qt Quick のアニメーションドライバ) に同期して針の物理演算を進める
class NeedleTicker : public QAbstractAnimation
{
public:
    explicit NeedleTicker(NeedleRenderer *owner);
    int duration() const override { return -1; }

protected:
    void updateCurrentTime(int currentTime) override;
    void updateState(State newState, State oldState) override;

private:
    NeedleRenderer *m_owner;
    int m_last = 0;
};

// メーター針。Scene Graph のジオメトリで描画し、回転は変換行列だけを更新する。
// 入力値 (value) と表示値 (displayValue) を分離し、2次遅れ系 + 最大角速度制限で
// 実機のムーブメントに近い自然な動きにする。
class NeedleRenderer : public QQuickItem
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(GaugeSpec *spec READ spec WRITE setSpec NOTIFY specChanged)
    Q_PROPERTY(double value READ value WRITE setValue NOTIFY valueChanged)           // NaN で休止位置
    Q_PROPERTY(bool parked READ parked WRITE setParked NOTIFY parkedChanged)
    Q_PROPERTY(double displayValue READ displayValue NOTIFY displayValueChanged)
    Q_PROPERTY(double displayAngle READ displayAngle NOTIFY displayValueChanged)
    Q_PROPERTY(bool moving READ moving NOTIFY movingChanged)

    Q_PROPERTY(NeedleStyle needleStyle MEMBER m_style NOTIFY appearanceChanged)
    Q_PROPERTY(QColor color MEMBER m_color NOTIFY appearanceChanged)
    Q_PROPERTY(QColor hubColor MEMBER m_hubColor NOTIFY appearanceChanged)
    Q_PROPERTY(double lengthRatio MEMBER m_lengthRatio NOTIFY appearanceChanged)
    Q_PROPERTY(double tailRatio MEMBER m_tailRatio NOTIFY appearanceChanged)
    Q_PROPERTY(double widthRatio MEMBER m_widthRatio NOTIFY appearanceChanged)
    Q_PROPERTY(double tipWidthRatio MEMBER m_tipWidthRatio NOTIFY appearanceChanged)
    Q_PROPERTY(double hubRadiusRatio MEMBER m_hubRadiusRatio NOTIFY appearanceChanged)
    Q_PROPERTY(bool hubVisible MEMBER m_hubVisible NOTIFY appearanceChanged)
    Q_PROPERTY(bool shadowVisible MEMBER m_shadowVisible NOTIFY appearanceChanged)
    Q_PROPERTY(double innerRatio MEMBER m_innerRatio NOTIFY appearanceChanged)  // >0 で中心から離れた「浮いた針」(根元の半径比)
    Q_PROPERTY(double glowRatio MEMBER m_glowRatio NOTIFY appearanceChanged)    // >0 で影の代わりに柔らかい光 (広がり半径比)

    // 動特性
    Q_PROPERTY(double riseFrequency MEMBER m_riseOmega NOTIFY dynamicsChanged)  // rad/s (値が増える方向)
    Q_PROPERTY(double fallFrequency MEMBER m_fallOmega NOTIFY dynamicsChanged)  // rad/s (値が減る方向)
    Q_PROPERTY(double damping MEMBER m_damping NOTIFY dynamicsChanged)          // 減衰比 (1.0 で臨界減衰)
    Q_PROPERTY(double maxSpeed MEMBER m_maxSpeed NOTIFY dynamicsChanged)        // 最大角速度 deg/s
    Q_PROPERTY(bool instant MEMBER m_instant NOTIFY dynamicsChanged)            // 補間なし

public:
    enum NeedleStyle { Main, PeakMarker };
    Q_ENUM(NeedleStyle)

    explicit NeedleRenderer(QQuickItem *parent = nullptr);

    GaugeSpec *spec() const { return m_spec; }
    void setSpec(GaugeSpec *spec);
    double value() const { return m_value; }
    void setValue(double v);
    bool parked() const { return m_parked; }
    void setParked(bool p);
    double displayValue() const { return m_displayValue; }
    double displayAngle() const { return m_angle; }
    bool moving() const;

signals:
    void specChanged();
    void valueChanged();
    void parkedChanged();
    void displayValueChanged();
    void movingChanged();
    void appearanceChanged();
    void dynamicsChanged();

protected:
    QSGNode *updatePaintNode(QSGNode *oldNode, UpdatePaintNodeData *) override;
    void geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry) override;

private:
    friend class NeedleTicker;
    void advance(double dt);
    void kick();
    double targetAngle() const;
    void syncDisplay();

    QPointer<GaugeSpec> m_spec;
    QMetaObject::Connection m_specConnection;
    NeedleTicker *m_ticker = nullptr;

    double m_value = 0.0;
    bool m_parked = false;
    bool m_initialized = false;
    double m_angle = 0.0;     // 現在の表示角度
    double m_velocity = 0.0;  // deg/s
    double m_displayValue = 0.0;

    NeedleStyle m_style = Main;
    QColor m_color = QColor(0xFF, 0x4B, 0x1F);
    QColor m_hubColor = QColor(0x1C, 0x1C, 0x1E);
    double m_lengthRatio = 0.80;
    double m_tailRatio = 0.17;
    double m_widthRatio = 0.026;
    double m_tipWidthRatio = 0.005;
    double m_hubRadiusRatio = 0.075;
    bool m_hubVisible = true;
    bool m_shadowVisible = true;
    double m_innerRatio = 0.0;
    double m_glowRatio = 0.0;

    double m_riseOmega = 16.0;
    double m_fallOmega = 11.0;
    double m_damping = 0.82;
    double m_maxSpeed = 720.0;
    bool m_instant = false;

    bool m_geometryDirty = true;
};
