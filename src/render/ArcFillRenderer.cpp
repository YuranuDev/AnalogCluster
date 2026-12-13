#include "ArcFillRenderer.h"

#include "GaugeMath.h"

#include <QSGGeometryNode>
#include <QSGVertexColorMaterial>
#include <algorithm>
#include <cmath>

namespace {

void setVertex(QSGGeometry::ColoredPoint2D &v, const QPointF &p, const QColor &c, double alpha)
{
    const double a = std::clamp(c.alphaF() * alpha, 0.0, 1.0);
    v.set(float(p.x()), float(p.y()),
          uchar(std::lround(c.redF() * a * 255.0)),
          uchar(std::lround(c.greenF() * a * 255.0)),
          uchar(std::lround(c.blueF() * a * 255.0)),
          uchar(std::lround(a * 255.0)));
}

} // namespace

ArcFillRenderer::ArcFillRenderer(QQuickItem *parent)
    : QQuickItem(parent)
{
    setFlag(ItemHasContents, true);
    connect(this, &ArcFillRenderer::appearanceChanged, this, [this] { update(); });
}

void ArcFillRenderer::setSpec(GaugeSpec *spec)
{
    if (m_spec == spec)
        return;
    if (m_specConnection)
        disconnect(m_specConnection);
    m_spec = spec;
    if (spec)
        m_specConnection = connect(spec, &GaugeSpec::changed, this, [this] { update(); });
    emit specChanged();
    update();
}

void ArcFillRenderer::setValue(double v)
{
    if (v == m_value || (std::isnan(v) && std::isnan(m_value)))
        return;
    m_value = v;
    emit valueChanged();
    update();
}

QSGNode *ArcFillRenderer::updatePaintNode(QSGNode *oldNode, UpdatePaintNodeData *)
{
    auto *node = static_cast<QSGGeometryNode *>(oldNode);
    if (!node) {
        node = new QSGGeometryNode;
        auto *geom = new QSGGeometry(QSGGeometry::defaultAttributes_ColoredPoint2D(), 0, 0, QSGGeometry::UnsignedShortType);
        geom->setDrawingMode(QSGGeometry::DrawTriangles);
        node->setGeometry(geom);
        node->setMaterial(new QSGVertexColorMaterial);
        node->setFlags(QSGNode::OwnsGeometry | QSGNode::OwnsMaterial);
    }
    QSGGeometry *g = node->geometry();

    const double r = std::min(width(), height()) / 2.0;
    if (!m_spec || r < 4.0 || !std::isfinite(m_value)) {
        g->allocate(0, 0);
        node->markDirty(QSGNode::DirtyGeometry);
        return node;
    }

    const GaugeSpec &s = *m_spec;
    const double a0 = s.startAngle();
    const double a1 = s.angleFor(std::max(m_value, s.minValue()));
    const double sweep = a1 - a0;
    if (std::abs(sweep) < 0.05) {
        g->allocate(0, 0);
        node->markDirty(QSGNode::DirtyGeometry);
        return node;
    }

    const QPointF c(width() / 2.0, height() / 2.0);
    const double outer = r * m_radiusRatio;
    const double inner = outer - r * m_widthRatio;
    const double feather = 1.0;
    const double redAngle = s.hasRedZone() ? s.angleFor(s.redFrom()) : 1e9;

    // 1.2 度ごとに分割 (先端の滑らかさと頂点数のバランス)
    const int segs = std::max(2, int(std::ceil(std::abs(sweep) / 1.2)));
    const int rows = segs + 1;
    g->allocate(rows * 4, segs * 3 * 6);
    auto *v = g->vertexDataAsColoredPoint2D();

    for (int i = 0; i < rows; ++i) {
        const double t = double(i) / segs;
        const double a = a0 + sweep * t;
        // 先端に向かって明るくなるグラデーション
        double k = t;
        if (m_tailLength > 0.0)
            k = std::clamp(1.0 - (std::abs(a1 - a) / m_tailLength), 0.0, 1.0);
        k = k * k * (3.0 - 2.0 * k); // smoothstep
        QColor col = GaugeMath::mix(m_startColor, m_endColor, k);
        if (a >= redAngle - 1e-6) {
            QColor red = m_redColor;
            red.setAlphaF(float(std::max(col.alphaF(), 0.55f)));
            col = red;
        }
        setVertex(v[i * 4 + 0], GaugeMath::polar(c, outer + feather, a), col, 0.0);
        setVertex(v[i * 4 + 1], GaugeMath::polar(c, outer, a), col, 1.0);
        setVertex(v[i * 4 + 2], GaugeMath::polar(c, inner, a), col, 1.0);
        setVertex(v[i * 4 + 3], GaugeMath::polar(c, inner - feather, a), col, 0.0);
    }

    quint16 *idx = g->indexDataAsUShort();
    int n = 0;
    for (int i = 0; i < segs; ++i) {
        for (int j = 0; j < 3; ++j) {
            const quint16 p0 = quint16(i * 4 + j), p1 = quint16(i * 4 + j + 1);
            const quint16 q0 = quint16((i + 1) * 4 + j), q1 = quint16((i + 1) * 4 + j + 1);
            idx[n++] = p0; idx[n++] = p1; idx[n++] = q0;
            idx[n++] = p1; idx[n++] = q1; idx[n++] = q0;
        }
    }
    node->markDirty(QSGNode::DirtyGeometry);
    return node;
}
