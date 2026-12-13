#include "ScaleRenderer.h"

#include "GaugeMath.h"

#include <QFontMetricsF>
#include <QPainter>
#include <QPainterPath>
#include <QVector>

using namespace GaugeMath;

ScaleRenderer::ScaleRenderer(QQuickItem *parent)
    : GaugeLayerItem(parent)
{
    connect(this, &ScaleRenderer::propertiesChanged, this, [this] { update(); });
}

void ScaleRenderer::paint(QPainter *p)
{
    if (!m_spec)
        return;
    const GaugeSpec &s = *m_spec;
    const double r = radius();
    if (r < 4.0 || s.majorStep() <= 0.0 || s.maxValue() <= s.minValue())
        return;

    const QPointF c = center();
    p->setRenderHint(QPainter::Antialiasing, true);
    p->setRenderHint(QPainter::TextAntialiasing, true);

    const double rOut = r * m_outerRadius;
    const double majorLen = r * m_majorLength;
    const double minorLen = r * m_minorLength;
    const double midLen = (majorLen + minorLen) * 0.5;
    const double majorW = std::max(1.5, r * m_majorWidth);
    const double minorW = std::max(1.0, r * m_minorWidth);
    const double glowExtra = std::max(1.5, r * 0.018);
    const double glowAlpha = 0.10 * m_diffusion;

    // ---- レッドゾーン / 注意帯 (印刷された帯) ----
    auto drawBand = [&](double from, double to, const QColor &col) {
        const double a0 = s.angleFor(from);
        const double a1 = s.angleFor(to);
        const double bw = r * m_bandWidth;
        const QRectF rect = circleRect(c, rOut - bw * 0.5);
        p->setBrush(Qt::NoBrush);
        if (glowAlpha > 0.0) {
            p->setPen(QPen(withAlpha(col, glowAlpha), bw + glowExtra, Qt::SolidLine, Qt::FlatCap));
            p->drawArc(rect, qtStart16(a0), qtSpan16(a0, a1));
        }
        p->setPen(QPen(col, bw, Qt::SolidLine, Qt::FlatCap));
        p->drawArc(rect, qtStart16(a0), qtSpan16(a0, a1));
    };
    if (m_showBands && s.hasCautionZone())
        drawBand(s.cautionFrom(), s.cautionTo(), m_cautionColor);
    if (m_showBands && s.hasRedZone())
        drawBand(s.redFrom(), s.redTo(), m_redColor);

    // ---- 目盛り線 (トラックの内側から) ----
    const double tOut = rOut - r * m_tickInset;
    QVector<QLineF> majorInk, majorRed, minorInk, minorRed;
    const double span = s.maxValue() - s.minValue();
    const int nMajor = qRound(span / s.majorStep());
    const int div = std::max(1, s.minorDivisions());
    for (int i = 0; i <= nMajor; ++i) {
        const double v = s.minValue() + i * s.majorStep();
        if (v > s.maxValue() + 1e-6)
            break;
        const double a = s.angleFor(v);
        const QLineF line(polar(c, tOut, a), polar(c, tOut - majorLen, a));
        (s.inRedZone(v) ? majorRed : majorInk).append(line);

        if (i == nMajor)
            continue;
        for (int k = 1; k < div; ++k) {
            const double vm = v + s.majorStep() * k / div;
            const double am = s.angleFor(vm);
            const double len = (div % 2 == 0 && k == div / 2) ? midLen : minorLen;
            const QLineF ml(polar(c, tOut, am), polar(c, tOut - len, am));
            (s.inRedZone(vm) ? minorRed : minorInk).append(ml);
        }
    }

    auto strokeLines = [&](const QVector<QLineF> &lines, const QColor &col, double w) {
        if (lines.isEmpty())
            return;
        if (glowAlpha > 0.0) {
            p->setPen(QPen(withAlpha(col, glowAlpha), w + glowExtra, Qt::SolidLine, Qt::RoundCap));
            p->drawLines(lines);
        }
        p->setPen(QPen(col, w, Qt::SolidLine, Qt::FlatCap));
        p->drawLines(lines);
    };
    strokeLines(minorInk, m_minorColor.isValid() ? m_minorColor : m_color, minorW);
    strokeLines(minorRed, m_redColor, minorW);
    strokeLines(majorInk, m_color, majorW);
    strokeLines(majorRed, m_redColor, majorW);

    if (!m_showNumbers)
        return;

    // ---- 数字 ----
    const QFont font = gaugeFont(m_fontFamily, r * m_numberSize, QFont::Weight(std::clamp(m_numberWeight, 100, 900)));
    const QFontMetricsF fm(font);
    const double labelR = rOut - r * m_labelInset;

    auto drawLabel = [&](double value, const QString &text) {
        const QPointF pos = polar(c, labelR, s.angleFor(value));
        QPainterPath path;
        path.addText(pos.x() - fm.horizontalAdvance(text) / 2.0, pos.y() + fm.capHeight() / 2.0, font, text);
        const QColor col = s.inRedZone(value) ? m_redColor : m_color;
        if (glowAlpha > 0.0)
            p->strokePath(path, QPen(withAlpha(col, glowAlpha), glowExtra, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p->fillPath(path, col);
    };

    if (!s.customLabels().isEmpty()) {
        for (const QVariant &item : s.customLabels()) {
            const QVariantMap m = item.toMap();
            drawLabel(m.value(QStringLiteral("value")).toDouble(), m.value(QStringLiteral("text")).toString());
        }
    } else {
        const double step = s.labelStep();
        const int n = qRound(span / step);
        for (int i = 0; i <= n; ++i) {
            const double v = s.minValue() + i * step;
            if (v > s.maxValue() + 1e-6)
                break;
            drawLabel(v, s.labelFor(v));
        }
    }
}
