#pragma once

#include <QObject>
#include <QSequentialAnimationGroup>
#include <QtQml/qqmlregistration.h>

// 起動演出: ロゴ表示 → 針のフルスイープ → 休止位置へ戻る。
// active の間、各メーターは実データではなく sweep (0..1) を表示する。
class StartupAnimationController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("StartupAnimationController is provided by Cluster")

    Q_PROPERTY(bool enabled READ enabled WRITE setEnabled NOTIFY enabledChanged)
    Q_PROPERTY(bool active READ active NOTIFY activeChanged)
    Q_PROPERTY(double logoOpacity READ logoOpacity WRITE setLogoOpacity NOTIFY logoOpacityChanged)
    Q_PROPERTY(double sweep READ sweep WRITE setSweep NOTIFY sweepChanged)

public:
    explicit StartupAnimationController(QObject *parent = nullptr);

    bool enabled() const { return m_enabled; }
    void setEnabled(bool e);
    bool active() const { return m_active; }
    double logoOpacity() const { return m_logoOpacity; }
    void setLogoOpacity(double v);
    double sweep() const { return m_sweep; }
    void setSweep(double v);

    Q_INVOKABLE void start();   // 有効な場合のみ再生
    Q_INVOKABLE void replay();  // 設定に関わらず再生
    Q_INVOKABLE void skip();

signals:
    void enabledChanged();
    void activeChanged();
    void logoOpacityChanged();
    void sweepChanged();
    void finished();

private:
    void setActive(bool a);
    void build();

    bool m_enabled = true;
    bool m_active = false;
    double m_logoOpacity = 0.0;
    double m_sweep = 0.0;
    QSequentialAnimationGroup *m_group = nullptr;
};
