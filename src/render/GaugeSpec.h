#pragma once

#include <QObject>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>
#include <cmath>
#include <limits>

// メーター1個分の目盛り仕様。Dial / Scale / Needle / Warning の各レンダラーで共有する。
// 角度は「真上 = 0°、時計回りが正」の度数法。
class GaugeSpec : public QObject
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(double minValue MEMBER m_min NOTIFY changed)
    Q_PROPERTY(double maxValue MEMBER m_max NOTIFY changed)
    Q_PROPERTY(double startAngle MEMBER m_startAngle NOTIFY changed)
    Q_PROPERTY(double sweepAngle MEMBER m_sweepAngle NOTIFY changed)
    Q_PROPERTY(double majorStep MEMBER m_majorStep NOTIFY changed)
    Q_PROPERTY(int minorDivisions MEMBER m_minorDivisions NOTIFY changed)
    Q_PROPERTY(double labelStep MEMBER m_labelStep NOTIFY changed)      // 0 のとき majorStep
    Q_PROPERTY(double labelScale MEMBER m_labelScale NOTIFY changed)    // 表示値 = 値 × labelScale
    Q_PROPERTY(int labelDecimals MEMBER m_labelDecimals NOTIFY changed)
    Q_PROPERTY(double redFrom MEMBER m_redFrom NOTIFY changed)          // NaN でなし
    Q_PROPERTY(double redTo MEMBER m_redTo NOTIFY changed)
    Q_PROPERTY(double cautionFrom MEMBER m_cautionFrom NOTIFY changed)
    Q_PROPERTY(double cautionTo MEMBER m_cautionTo NOTIFY changed)
    Q_PROPERTY(QVariantList customLabels MEMBER m_customLabels NOTIFY changed) // [{value: 50, text: "C"}, ...]
    Q_PROPERTY(double parkOffset MEMBER m_parkOffset NOTIFY changed)    // 無効時に針を休ませる位置 (0点より手前へ何度)
    Q_PROPERTY(double overTravel MEMBER m_overTravel NOTIFY changed)    // 最大値を超えた時の振り切れ量 (sweep 比)

public:
    explicit GaugeSpec(QObject *parent = nullptr) : QObject(parent) {}

    Q_INVOKABLE double angleFor(double value) const;
    Q_INVOKABLE double valueForAngle(double angle) const;

    double minValue() const { return m_min; }
    double maxValue() const { return m_max; }
    double startAngle() const { return m_startAngle; }
    double sweepAngle() const { return m_sweepAngle; }
    double majorStep() const { return m_majorStep; }
    int minorDivisions() const { return m_minorDivisions; }
    double labelStep() const { return m_labelStep > 0.0 ? m_labelStep : m_majorStep; }
    const QVariantList &customLabels() const { return m_customLabels; }
    double parkAngle() const { return m_startAngle - m_parkOffset; }

    bool hasRedZone() const { return std::isfinite(m_redFrom) && std::isfinite(m_redTo) && m_redTo > m_redFrom; }
    bool hasCautionZone() const { return std::isfinite(m_cautionFrom) && std::isfinite(m_cautionTo) && m_cautionTo > m_cautionFrom; }
    bool inRedZone(double v) const { return hasRedZone() && v >= m_redFrom - 1e-9 && v <= m_redTo + 1e-9; }
    double redFrom() const { return m_redFrom; }
    double redTo() const { return m_redTo; }
    double cautionFrom() const { return m_cautionFrom; }
    double cautionTo() const { return m_cautionTo; }

    QString labelFor(double value) const;

signals:
    void changed();

private:
    static constexpr double kNaN = std::numeric_limits<double>::quiet_NaN();

    double m_min = 0.0;
    double m_max = 100.0;
    double m_startAngle = -120.0;
    double m_sweepAngle = 240.0;
    double m_majorStep = 10.0;
    int m_minorDivisions = 5;
    double m_labelStep = 0.0;
    double m_labelScale = 1.0;
    int m_labelDecimals = 0;
    double m_redFrom = kNaN;
    double m_redTo = kNaN;
    double m_cautionFrom = kNaN;
    double m_cautionTo = kNaN;
    QVariantList m_customLabels;
    double m_parkOffset = 5.0;
    double m_overTravel = 0.02;
};
