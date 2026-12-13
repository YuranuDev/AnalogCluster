#pragma once

#include <QColor>
#include <QFont>
#include <QPointF>
#include <QRectF>
#include <QStringList>
#include <QtMath>
#include <algorithm>
#include <cmath>

// メーター描画用の小さなヘルパー群
namespace GaugeMath {

// 中心 c から半径 r、角度 deg (真上=0, 時計回り) の点
inline QPointF polar(const QPointF &c, double r, double deg)
{
    const double a = qDegreesToRadians(deg);
    return {c.x() + r * std::sin(a), c.y() - r * std::cos(a)};
}

// QPainter::drawArc 用の角度 (1/16 度, 3時方向=0, 反時計回り) に変換
inline int qtStart16(double deg) { return qRound((90.0 - deg) * 16.0); }
inline int qtSpan16(double fromDeg, double toDeg) { return qRound(-(toDeg - fromDeg) * 16.0); }

inline QRectF circleRect(const QPointF &c, double r) { return {c.x() - r, c.y() - r, 2.0 * r, 2.0 * r}; }

inline double lerp(double a, double b, double t) { return a + (b - a) * t; }

inline QColor mix(const QColor &a, const QColor &b, double t)
{
    t = std::clamp(t, 0.0, 1.0);
    return QColor::fromRgbF(float(lerp(a.redF(), b.redF(), t)), float(lerp(a.greenF(), b.greenF(), t)),
                            float(lerp(a.blueF(), b.blueF(), t)), float(lerp(a.alphaF(), b.alphaF(), t)));
}

inline QColor withAlpha(QColor c, double a)
{
    c.setAlphaF(float(std::clamp(a, 0.0, 1.0)));
    return c;
}

inline QColor scaled(const QColor &c, double f)
{
    return QColor::fromRgbF(float(std::clamp(c.redF() * f, 0.0, 1.0)), float(std::clamp(c.greenF() * f, 0.0, 1.0)),
                            float(std::clamp(c.blueF() * f, 0.0, 1.0)), c.alphaF());
}

// 文字盤用フォント。指定フォントが無い環境でも細めのサンセリフへフォールバックする。
inline QFont gaugeFont(const QString &family, double pixelSize, QFont::Weight weight)
{
    QFont f;
    QStringList families;
    if (!family.isEmpty())
        families << family;
    families << QStringLiteral("Barlow Semi Condensed") << QStringLiteral("DejaVu Sans Condensed")
             << QStringLiteral("Liberation Sans Narrow") << QStringLiteral("Sans Serif");
    f.setFamilies(families);
    f.setPixelSize(std::max(1, qRound(pixelSize)));
    f.setWeight(weight);
    f.setHintingPreference(QFont::PreferNoHinting);
    f.setStyleStrategy(QFont::PreferAntialias);
    return f;
}

} // namespace GaugeMath
