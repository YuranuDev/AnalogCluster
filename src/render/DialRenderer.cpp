#include "DialRenderer.h"

#include "GaugeMath.h"

#include <QPainter>
#include <QRadialGradient>
#include <QLinearGradient>

using namespace GaugeMath;

DialRenderer::DialRenderer(QQuickItem *parent)
    : GaugeLayerItem(parent)
{
    connect(this, &DialRenderer::propertiesChanged, this, [this] { update(); });
}

void DialRenderer::paint(QPainter *p)
{
    const double r = radius();
    if (r < 4.0)
        return;
    const QPointF c = center();
    p->setRenderHint(QPainter::Antialiasing, true);
    p->setRenderHint(QPainter::TextAntialiasing, true);
    p->setPen(Qt::NoPen);

    if (m_bezel) {
        // 外周ベゼル: 樹脂成形の梨地ブラック。上から光が当たる想定で上側をわずかに明るく。
        QLinearGradient bezel(c.x(), c.y() - r, c.x(), c.y() + r);
        bezel.setColorAt(0.00, QColor(62, 62, 64));
        bezel.setColorAt(0.10, QColor(36, 36, 38));
        bezel.setColorAt(0.50, QColor(18, 18, 19));
        bezel.setColorAt(1.00, QColor(9, 9, 9));
        p->setBrush(bezel);
        p->drawEllipse(c, r, r);

        // ベゼル内側の段差 (下側が光を受ける逆勾配)
        const double rStep = r * (m_faceRadius + 0.025);
        QLinearGradient step(c.x(), c.y() - rStep, c.x(), c.y() + rStep);
        step.setColorAt(0.0, QColor(6, 6, 6));
        step.setColorAt(1.0, QColor(30, 30, 31));
        p->setBrush(step);
        p->drawEllipse(c, rStep, rStep);

        // 上側エッジのごく細いハイライト
        p->setBrush(Qt::NoBrush);
        p->setPen(QPen(QColor(255, 255, 255, 26), std::max(1.0, r * 0.006), Qt::SolidLine, Qt::RoundCap));
        p->drawArc(circleRect(c, r * 0.988), qtStart16(-55.0), qtSpan16(-55.0, 55.0));
        p->setPen(Qt::NoPen);
    }

    // 文字盤面: 黒基調。中央をわずかに持ち上げて奥行きを出す。
    const double rf = r * m_faceRadius;
    QRadialGradient face(QPointF(c.x(), c.y() - rf * 0.15), rf * 1.1);
    face.setColorAt(0.00, QColor(23, 23, 24));
    face.setColorAt(0.55, QColor(14, 14, 15));
    face.setColorAt(1.00, QColor(6, 6, 6));
    p->setBrush(face);
    p->drawEllipse(c, rf, rf);

    // メーターフード/ベゼルが落とす影 (上側ほど濃い)
    QRadialGradient shade(QPointF(c.x(), c.y() + rf * 0.10), rf * 1.10);
    shade.setColorAt(0.00, QColor(0, 0, 0, 0));
    shade.setColorAt(0.78, QColor(0, 0, 0, 0));
    shade.setColorAt(0.92, QColor(0, 0, 0, 110));
    shade.setColorAt(1.00, QColor(0, 0, 0, 225));
    p->setBrush(shade);
    p->drawEllipse(c, rf, rf);

    // 文字盤の見切り線
    p->setBrush(Qt::NoBrush);
    p->setPen(QPen(QColor(38, 38, 40), std::max(1.0, r * 0.004)));
    p->drawEllipse(c, rf, rf);

    // 単位表記 (印刷文字)
    p->setPen(m_legendColor);
    if (!m_legend.isEmpty()) {
        p->setFont(gaugeFont(m_fontFamily, r * m_legendSize, QFont::Medium));
        const QPointF pos(c.x(), c.y() + r * m_legendY);
        p->drawText(QRectF(pos.x() - r, pos.y() - r * 0.1, 2.0 * r, r * 0.2), Qt::AlignCenter, m_legend);
    }
    if (!m_subLegend.isEmpty()) {
        p->setPen(withAlpha(m_legendColor, 0.75));
        p->setFont(gaugeFont(m_fontFamily, r * m_legendSize * 0.72, QFont::Normal));
        const QPointF pos(c.x(), c.y() + r * (m_legendY + m_legendSize * 1.25));
        p->drawText(QRectF(pos.x() - r, pos.y() - r * 0.08, 2.0 * r, r * 0.16), Qt::AlignCenter, m_subLegend);
    }
}
