#include "GaugeLayerItem.h"

GaugeLayerItem::GaugeLayerItem(QQuickItem *parent)
    : QQuickPaintedItem(parent)
{
    setAntialiasing(true);
    setOpaquePainting(false);
}

void GaugeLayerItem::setSpec(GaugeSpec *spec)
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

void GaugeLayerItem::setFontFamily(const QString &family)
{
    if (m_fontFamily == family)
        return;
    m_fontFamily = family;
    emit fontFamilyChanged();
    update();
}
