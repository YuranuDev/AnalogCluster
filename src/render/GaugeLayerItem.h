#pragma once

#include "GaugeSpec.h"

#include <QPointer>
#include <QQuickPaintedItem>
#include <QtQml/qqmlregistration.h>

// 静的なメーター層 (文字盤・目盛り・照明・警告表示) の共通基底。
// QQuickPaintedItem はテクスチャにキャッシュされるため、内容が変わらない限り再描画されない。
// 調光は QML 側の opacity で行い、再描画を発生させない。
class GaugeLayerItem : public QQuickPaintedItem
{
    Q_OBJECT
    QML_ANONYMOUS
    Q_PROPERTY(GaugeSpec *spec READ spec WRITE setSpec NOTIFY specChanged)
    Q_PROPERTY(QString fontFamily READ fontFamily WRITE setFontFamily NOTIFY fontFamilyChanged)

public:
    explicit GaugeLayerItem(QQuickItem *parent = nullptr);

    GaugeSpec *spec() const { return m_spec; }
    void setSpec(GaugeSpec *spec);
    QString fontFamily() const { return m_fontFamily; }
    void setFontFamily(const QString &family);

signals:
    void specChanged();
    void fontFamilyChanged();

protected:
    double radius() const { return std::min(width(), height()) / 2.0; }
    QPointF center() const { return {width() / 2.0, height() / 2.0}; }

    QPointer<GaugeSpec> m_spec;
    QMetaObject::Connection m_specConnection;
    QString m_fontFamily;
};
