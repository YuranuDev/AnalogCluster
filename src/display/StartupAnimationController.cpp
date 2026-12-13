#include "StartupAnimationController.h"

#include <QParallelAnimationGroup>
#include <QPauseAnimation>
#include <QPropertyAnimation>
#include <QSettings>

StartupAnimationController::StartupAnimationController(QObject *parent)
    : QObject(parent)
{
    m_enabled = QSettings().value(QStringLiteral("startup/enabled"), true).toBool();
    // コマンドライン --no-startup などで無効化できるよう、環境変数も見る
    if (qEnvironmentVariableIsSet("CLUSTER_NO_STARTUP"))
        m_enabled = false;
    build();
}

void StartupAnimationController::build()
{
    m_group = new QSequentialAnimationGroup(this);

    auto anim = [this](const char *prop, double from, double to, int ms, QEasingCurve::Type ease) {
        auto *a = new QPropertyAnimation(this, prop);
        a->setStartValue(from);
        a->setEndValue(to);
        a->setDuration(ms);
        a->setEasingCurve(ease);
        return a;
    };

    // 1) ロゴ
    m_group->addAnimation(anim("logoOpacity", 0.0, 1.0, 450, QEasingCurve::OutQuad));
    m_group->addPause(900);
    m_group->addAnimation(anim("logoOpacity", 1.0, 0.0, 350, QEasingCurve::InQuad));
    m_group->addPause(150);
    // 2) 針のスイープ (針自体の慣性は NeedleRenderer の動特性で付く)
    m_group->addAnimation(anim("sweep", 0.0, 1.0, 650, QEasingCurve::OutCubic));
    m_group->addPause(220);
    m_group->addAnimation(anim("sweep", 1.0, 0.0, 750, QEasingCurve::InOutCubic));
    m_group->addPause(120);

    connect(m_group, &QAbstractAnimation::finished, this, [this] {
        setActive(false);
        emit finished();
    });
}

void StartupAnimationController::setEnabled(bool e)
{
    if (m_enabled == e)
        return;
    m_enabled = e;
    QSettings().setValue(QStringLiteral("startup/enabled"), e);
    emit enabledChanged();
}

void StartupAnimationController::setLogoOpacity(double v)
{
    if (qFuzzyCompare(1.0 + m_logoOpacity, 1.0 + v))
        return;
    m_logoOpacity = v;
    emit logoOpacityChanged();
}

void StartupAnimationController::setSweep(double v)
{
    if (qFuzzyCompare(1.0 + m_sweep, 1.0 + v))
        return;
    m_sweep = v;
    emit sweepChanged();
}

void StartupAnimationController::setActive(bool a)
{
    if (m_active == a)
        return;
    m_active = a;
    emit activeChanged();
}

void StartupAnimationController::start()
{
    if (!m_enabled) {
        emit finished();
        return;
    }
    replay();
}

void StartupAnimationController::replay()
{
    m_group->stop();
    setSweep(0.0);
    setLogoOpacity(0.0);
    setActive(true);
    m_group->start();
}

void StartupAnimationController::skip()
{
    if (!m_active)
        return;
    m_group->stop();
    setLogoOpacity(0.0);
    setSweep(0.0);
    setActive(false);
    emit finished();
}
