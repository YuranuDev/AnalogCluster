#include "WarningRenderer.h"

#include "GaugeMath.h"

#include <QFontMetricsF>
#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>

using namespace GaugeMath;

WarningRenderer::WarningRenderer(QQuickItem *parent)
    : GaugeLayerItem(parent)
{
    connect(this, &WarningRenderer::propertiesChanged, this, [this] { update(); });
}

void WarningRenderer::paint(QPainter *p)
{
    p->setRenderHint(QPainter::Antialiasing, true);
    p->setRenderHint(QPainter::TextAntialiasing, true);
    if (m_mode == Lamp)
        paintLamp(p);
    else
        paintArc(p);
}

void WarningRenderer::paintLamp(QPainter *p)
{
    const QRectF rect = QRectF(0, 0, width(), height()).adjusted(1.0, 1.0, -1.0, -1.0);
    if (rect.width() < 4.0 || rect.height() < 4.0)
        return;
    const double h = rect.height();
    const double radius = h * 0.16;

    QFont font = gaugeFont(m_fontFamily, h * 0.50, QFont::Bold);
    font.setLetterSpacing(QFont::PercentageSpacing, 108);
    const QFontMetricsF fm(font);
    QPainterPath textPath;
    textPath.addText(rect.center().x() - fm.horizontalAdvance(m_text) / 2.0,
                     rect.center().y() + fm.capHeight() / 2.0, font, m_text);

    if (!m_active) {
        // 消灯: スモークの窓に印刷文字がうっすら見える
        p->setPen(QPen(QColor(34, 34, 36), 1.0));
        p->setBrush(QColor(10, 10, 11));
        p->drawRoundedRect(rect, radius, radius);
        p->fillPath(textPath, QColor(44, 44, 46));
        return;
    }

    // 点灯: 拡散板越しの光と、抜き文字の発光
    QLinearGradient fill(rect.topLeft(), rect.bottomLeft());
    fill.setColorAt(0.0, withAlpha(m_color, 0.30));
    fill.setColorAt(1.0, withAlpha(m_color, 0.16));
    p->setPen(QPen(withAlpha(m_color, 0.65), 1.0));
    p->setBrush(fill);
    p->drawRoundedRect(rect, radius, radius);

    const QColor textColor = mix(m_color, QColor(255, 255, 240), 0.35);
    p->strokePath(textPath, QPen(withAlpha(m_color, 0.35), std::max(1.5, h * 0.08), Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p->fillPath(textPath, textColor);
}

void WarningRenderer::paintArc(QPainter *p)
{
    if (!m_spec || !m_active)
        return;
    const double r = radius();
    if (r < 4.0)
        return;
    const QPointF c = center();
    const double a0 = m_spec->angleFor(m_fromValue);
    const double a1 = m_spec->angleFor(m_toValue);
    if (std::abs(a1 - a0) < 0.1)
        return;
    const double t = r * m_thicknessRatio;
    const QRectF rect = circleRect(c, r * m_radiusRatio);

    p->setBrush(Qt::NoBrush);
    p->setPen(QPen(withAlpha(m_color, 0.22), t + std::max(2.0, r * 0.03), Qt::SolidLine, Qt::FlatCap));
    p->drawArc(rect, qtStart16(a0), qtSpan16(a0, a1));
    p->setPen(QPen(withAlpha(m_color, 0.92), t, Qt::SolidLine, Qt::FlatCap));
    p->drawArc(rect, qtStart16(a0), qtSpan16(a0, a1));
}
