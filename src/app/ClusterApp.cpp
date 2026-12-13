#include "ClusterApp.h"

#include "AcUdpDataSource.h"
#include "NetworkDataSource.h"
#include "SimulationDataSource.h"

#include <QJSEngine>
#include <QMetaObject>
#include <QSettings>
#include <algorithm>
#include <cmath>

ClusterApp::ClusterApp(QObject *parent)
    : QObject(parent)
{
    m_vehicle = new VehicleData(this);
    m_peakHold = new PeakHold(m_vehicle, this);
    m_warningMemory = new WarningMemory(this);
    m_warnings = new AdaptiveWarning(m_vehicle, m_warningMemory, this);
    m_shiftAssist = new ShiftAssist(m_vehicle, this);
    m_diagnostics = new SensorDiagnostics(m_vehicle, this);
    m_dayNight = new DayNightController(this);
    m_brightness = new BrightnessController(m_dayNight, this);
    m_startup = new StartupAnimationController(this);

    // 車両ライト信号 → 昼夜 (Auto 時)。無効・非対応の間は直前の状態を保持する。
    VehicleSignal *light = m_vehicle->headlight();
    connect(light, &VehicleSignal::valueChanged, this, [this, light] {
        if (light->isValid())
            m_dayNight->setHeadlightOn(light->value() > 0.5);
    });

    // データソースが申告した最高回転からレッドゾーンを自動設定
    connect(m_vehicle, &VehicleData::sourceMetaReceived, this, &ClusterApp::onSourceMeta);

    QSettings s;
    m_sourceType = static_cast<SourceType>(std::clamp(s.value(QStringLiteral("source/type"), int(Simulation)).toInt(), 0, 2));
    m_networkPort = s.value(QStringLiteral("source/networkPort"), int(NetworkDataSource::kDefaultPort)).toInt();
    m_acHost = s.value(QStringLiteral("source/acHost"), QString()).toString();
    m_acPort = s.value(QStringLiteral("source/acPort"), int(AcUdpDataSource::kDefaultPort)).toInt();

    m_sourceThread.setObjectName(QStringLiteral("VehicleDataSource"));
}

ClusterApp::~ClusterApp()
{
    stopSource();
    m_sourceThread.quit();
    m_sourceThread.wait(); // 終了時に deleteLater 済みのソースも破棄される
    if (s_instance == this)
        s_instance = nullptr;
}

ClusterApp *ClusterApp::create(QQmlEngine *, QJSEngine *jsEngine)
{
    Q_ASSERT(s_instance);
    Q_ASSERT(jsEngine->thread() == s_instance->thread());
    if (s_engine)
        Q_ASSERT(jsEngine == s_engine);
    else
        s_engine = jsEngine;
    QJSEngine::setObjectOwnership(s_instance, QJSEngine::CppOwnership);
    return s_instance;
}

void ClusterApp::setInstance(ClusterApp *instance)
{
    s_instance = instance;
}

void ClusterApp::overrideSource(SourceType type, int networkPort, const QString &acHost, int acPort)
{
    m_sourceType = type;
    if (networkPort > 0)
        m_networkPort = networkPort;
    if (!acHost.isEmpty())
        m_acHost = acHost;
    if (acPort > 0)
        m_acPort = acPort;
}

void ClusterApp::startDataSource()
{
    if (!m_sourceThread.isRunning())
        m_sourceThread.start();
    if (!m_source)
        createSource();
}

void ClusterApp::createSource()
{
    VehicleDataSource *src = nullptr;
    switch (m_sourceType) {
    case Simulation:
        m_sim = new SimulationDataSource;
        src = m_sim;
        break;
    case Network:
        src = new NetworkDataSource(quint16(m_networkPort));
        break;
    case AcUdp:
        src = new AcUdpDataSource(m_acHost, quint16(m_acPort));
        break;
    }
    m_sourceName = src->name();
    m_source = src;
    src->moveToThread(&m_sourceThread);

    connect(src, &VehicleDataSource::sampleReady, m_vehicle, &VehicleData::onSample);
    connect(src, &VehicleDataSource::sensorFaultReported, m_vehicle, &VehicleData::onSensorFault);
    connect(src, &VehicleDataSource::linkStateChanged, m_vehicle, &VehicleData::onLinkStateChanged);
    connect(src, &VehicleDataSource::capabilitiesChanged, m_vehicle, &VehicleData::onCapabilitiesChanged);
    connect(src, &VehicleDataSource::sourceInfoChanged, m_vehicle, &VehicleData::onSourceInfoChanged);
    if (m_sim) {
        connect(m_sim, &SimulationDataSource::injectionStateChanged, this, [this](const QString &s) {
            m_injectionState = s;
            emit injectionStateChanged();
        });
    }

    QMetaObject::invokeMethod(src, &VehicleDataSource::start, Qt::QueuedConnection);
    emit sourceChanged();
}

void ClusterApp::stopSource()
{
    if (!m_source)
        return;
    VehicleDataSource *src = m_source;
    m_source = nullptr;
    m_sim = nullptr;
    // 以降に届く古いソースのデータを受け取らない
    disconnect(src, nullptr, m_vehicle, nullptr);
    disconnect(src, nullptr, this, nullptr);
    if (m_sourceThread.isRunning())
        QMetaObject::invokeMethod(src, &VehicleDataSource::stop, Qt::BlockingQueuedConnection);
    src->deleteLater();
    m_injectionState.clear();
    emit injectionStateChanged();
}

void ClusterApp::switchSource(int type)
{
    stopSource();
    m_sourceType = static_cast<SourceType>(std::clamp(type, 0, 2));
    saveSourceSettings();

    m_vehicle->resetForNewSource();
    m_warnings->restartGrace();
    m_shiftAssist->clearAutoLimits();
    m_lastAutoKey.clear();

    if (!m_sourceThread.isRunning())
        m_sourceThread.start();
    createSource();
}

void ClusterApp::saveSourceSettings()
{
    QSettings s;
    s.setValue(QStringLiteral("source/type"), int(m_sourceType));
    s.setValue(QStringLiteral("source/networkPort"), m_networkPort);
    s.setValue(QStringLiteral("source/acHost"), m_acHost);
    s.setValue(QStringLiteral("source/acPort"), m_acPort);
}

void ClusterApp::setNetworkPort(int port)
{
    port = std::clamp(port, 1, 65535);
    if (port == m_networkPort)
        return;
    m_networkPort = port;
    saveSourceSettings();
    emit sourceSettingsChanged();
}

void ClusterApp::setAcHost(const QString &host)
{
    const QString h = host.trimmed();
    if (h == m_acHost)
        return;
    m_acHost = h;
    saveSourceSettings();
    emit sourceSettingsChanged();
}

void ClusterApp::setAcPort(int port)
{
    port = std::clamp(port, 1, 65535);
    if (port == m_acPort)
        return;
    m_acPort = port;
    saveSourceSettings();
    emit sourceSettingsChanged();
}

void ClusterApp::onSourceMeta(const QVariantMap &info)
{
    // redlineRpm があればそれを、なければ maxRpm (リミッター) の 94% をレッドゾーン開始とする
    double redline = info.value(QStringLiteral("redlineRpm")).toDouble();
    const double maxRpm = info.value(QStringLiteral("maxRpm")).toDouble();
    if (redline <= 0.0 && maxRpm > 0.0)
        redline = maxRpm * 0.94;
    if (redline <= 0.0)
        return;
    const QString key = info.value(QStringLiteral("vehicle")).toString() + QLatin1Char('/') + QString::number(qRound(redline));
    if (key == m_lastAutoKey)
        return;
    m_lastAutoKey = key;
    m_shiftAssist->applyAutoLimits(redline);
}

template <typename F>
void ClusterApp::invokeOnSim(F &&fn)
{
    if (!m_sim)
        return;
    QMetaObject::invokeMethod(m_sim, std::forward<F>(fn), Qt::QueuedConnection);
}

void ClusterApp::simToggleLinkLoss()
{
    invokeOnSim([sim = m_sim] { sim->toggleLinkLoss(); });
}

void ClusterApp::simToggleSensorFault(const QString &key)
{
    const int id = m_vehicle->idForKey(key);
    if (id >= 0)
        invokeOnSim([sim = m_sim, id] { sim->toggleSensorFault(id); });
}

void ClusterApp::simToggleImplausible(const QString &key)
{
    const int id = m_vehicle->idForKey(key);
    if (id >= 0)
        invokeOnSim([sim = m_sim, id] { sim->toggleImplausible(id); });
}

void ClusterApp::simToggleDropout(const QString &key)
{
    const int id = m_vehicle->idForKey(key);
    if (id >= 0)
        invokeOnSim([sim = m_sim, id] { sim->toggleDropout(id); });
}

void ClusterApp::simSetScenario(int scenario)
{
    invokeOnSim([sim = m_sim, scenario] { sim->setScenario(scenario); });
}

void ClusterApp::simToggleHeadlight()
{
    invokeOnSim([sim = m_sim] { sim->toggleHeadlight(); });
}

void ClusterApp::simToggleLamp(const QString &key)
{
    const int id = m_vehicle->idForKey(key);
    if (id >= 0)
        invokeOnSim([sim = m_sim, id] { sim->toggleForcedLamp(id); });
}

void ClusterApp::simClearInjections()
{
    invokeOnSim([sim = m_sim] { sim->clearInjections(); });
}
