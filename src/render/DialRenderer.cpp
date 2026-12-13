#include "DialRenderer.h"

#include "GaugeMath.h"

#include <QPainter>
#include <QRadialGradient>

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

    // 円盤: 中心がわずかに明るく、外周で背景に溶ける (縁を作らない)
    QRadialGradient face(c, r);
    face.setColorAt(0.00, m_faceColor);
    face.setColorAt(0.70, withAlpha(m_faceColor, m_faceColor.alphaF() * 0.75));
    face.setColorAt(1.00, withAlpha(m_faceColor, 0.0));
    p->setPen(Qt::NoPen);
    p->setBrush(face);
    p->drawEllipse(c, r, r);

    // 外周ヘアライン (上側をわずかに明るく = 上からの環境光)
    if (m_showRing) {
        QConicalGradient ring(c, 90.0);
        ring.setColorAt(0.0, scaled(m_ringColor, 1.6));
        ring.setColorAt(0.5, scaled(m_ringColor, 0.7));
        ring.setColorAt(1.0, scaled(m_ringColor, 1.6));
        p->setBrush(Qt::NoBrush);
        p->setPen(QPen(QBrush(ring), std::max(1.0, r * 0.005)));
        p->drawEllipse(c, r * 0.985, r * 0.985);
    }

    // 目盛りトラック
    if (m_spec) {
        const double w = r * m_trackWidth;
        const double a0 = m_spec->startAngle();
        const double a1 = a0 + m_spec->sweepAngle();
        p->setPen(QPen(m_trackColor, w, Qt::SolidLine, Qt::FlatCap));
        p->drawArc(circleRect(c, r * m_trackRadius - w * 0.5), qtStart16(a0), qtSpan16(a0, a1));
    }

    // 単位表記
    if (!m_legend.isEmpty()) {
        QFont f = gaugeFont(m_fontFamily, r * m_legendSize, QFont::Medium);
        f.setLetterSpacing(QFont::PercentageSpacing, 112);
        p->setFont(f);
        p->setPen(m_legendColor);
        const QPointF pos(c.x(), c.y() + r * m_legendY);
        p->drawText(QRectF(pos.x() - r, pos.y() - r * 0.1, 2.0 * r, r * 0.2), Qt::AlignCenter, m_legend);
    }
    if (!m_subLegend.isEmpty()) {
        p->setFont(gaugeFont(m_fontFamily, r * m_legendSize * 0.8, QFont::Normal));
        p->setPen(withAlpha(m_legendColor, 0.7));
        const QPointF pos(c.x(), c.y() + r * (m_legendY + m_legendSize * 1.3));
        p->drawText(QRectF(pos.x() - r, pos.y() - r * 0.08, 2.0 * r, r * 0.16), Qt::AlignCenter, m_subLegend);
    }
}
