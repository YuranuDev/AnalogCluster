#include "IlluminationRenderer.h"

#include "GaugeMath.h"

#include <QPainter>
#include <QPainterPath>
#include <QRadialGradient>

using namespace GaugeMath;

IlluminationRenderer::IlluminationRenderer(QQuickItem *parent)
    : GaugeLayerItem(parent)
{
    connect(this, &IlluminationRenderer::propertiesChanged, this, [this] { update(); });
}

void IlluminationRenderer::paint(QPainter *p)
{
    const double r = radius();
    if (r < 4.0 || m_intensity <= 0.0)
        return;
    const QPointF c = center();
    const double rf = r * m_faceRadius;

    p->setRenderHint(QPainter::Antialiasing, true);
    QPainterPath clip;
    clip.addEllipse(c, rf, rf);
    p->setClipPath(clip);
    p->setPen(Qt::NoPen);
    p->setCompositionMode(QPainter::CompositionMode_Plus);

    // 外周に沿った均一な弱い光 (導光の回り込み)
    QRadialGradient ring(c, rf);
    ring.setColorAt(0.55, withAlpha(m_color, 0.0));
    ring.setColorAt(0.86, withAlpha(m_color, 0.045 * m_intensity));
    ring.setColorAt(1.00, withAlpha(m_color, 0.0));
    p->setBrush(ring);
    p->drawEllipse(c, rf, rf);

    // 電球位置の明るいムラ (物理照明の不均一さ)
    for (const QVariant &v : std::as_const(m_lampAngles)) {
        const QPointF lp = polar(c, rf * 0.98, v.toDouble());
        QRadialGradient g(lp, rf * 0.75);
        g.setColorAt(0.0, withAlpha(m_color, 0.11 * m_intensity));
        g.setColorAt(0.4, withAlpha(m_color, 0.035 * m_intensity));
        g.setColorAt(1.0, withAlpha(m_color, 0.0));
        p->setBrush(g);
        p->drawEllipse(lp, rf * 0.75, rf * 0.75);
    }
}
