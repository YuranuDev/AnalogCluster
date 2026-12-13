#pragma once

#include <QObject>
#include <QThread>
#include <QtQml/qqmlregistration.h>

// Q_PROPERTY のポインタ型は moc に完全型が必要なためヘッダーを直接含める
#include "AdaptiveWarning.h"
#include "BrightnessController.h"
#include "DayNightController.h"
#include "PeakHold.h"
#include "SensorDiagnostics.h"
#include "ShiftAssist.h"
#include "StartupAnimationController.h"
#include "VehicleData.h"
#include "WarningMemory.h"

class QJSEngine;
class QQmlEngine;
class SimulationDataSource;
class VehicleDataSource;

// QML から見えるアプリ全体の窓口 (シングルトン "Cluster")。
// 各モジュールの生成と接続、通信スレッドとデータソースの切替を管理する。
class ClusterApp : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(Cluster)
    QML_SINGLETON

    Q_PROPERTY(VehicleData *vehicle READ vehicle CONSTANT)
    Q_PROPERTY(PeakHold *peakHold READ peakHold CONSTANT)
    Q_PROPERTY(WarningMemory *warningMemory READ warningMemory CONSTANT)
    Q_PROPERTY(AdaptiveWarning *warnings READ warnings CONSTANT)
    Q_PROPERTY(ShiftAssist *shiftAssist READ shiftAssist CONSTANT)
    Q_PROPERTY(SensorDiagnostics *diagnostics READ diagnostics CONSTANT)
    Q_PROPERTY(DayNightController *dayNight READ dayNight CONSTANT)
    Q_PROPERTY(BrightnessController *brightness READ brightness CONSTANT)
    Q_PROPERTY(StartupAnimationController *startup READ startup CONSTANT)

    Q_PROPERTY(SourceType sourceType READ sourceType NOTIFY sourceChanged)
    Q_PROPERTY(QString sourceName READ sourceName NOTIFY sourceChanged)
    Q_PROPERTY(bool simulation READ simulation NOTIFY sourceChanged)
    Q_PROPERTY(int networkPort READ networkPort WRITE setNetworkPort NOTIFY sourceSettingsChanged)
    Q_PROPERTY(QString acHost READ acHost WRITE setAcHost NOTIFY sourceSettingsChanged)
    Q_PROPERTY(int acPort READ acPort WRITE setAcPort NOTIFY sourceSettingsChanged)
    Q_PROPERTY(QString injectionState READ injectionState NOTIFY injectionStateChanged)

public:
    enum SourceType {
        Simulation = 0, // 内蔵シミュレーター
        Network = 1,    // UDP/JSON (AC ブリッジ・OBD ブリッジなど)
        AcUdp = 2       // Assetto Corsa 標準 UDP に直接接続 (速度・回転・ギアのみ)
    };
    Q_ENUM(SourceType)

    // 既定引数を付けないこと: 既定コンストラクタがあると QML が create() を使わず別インスタンスを作ってしまう
    explicit ClusterApp(QObject *parent);
    ~ClusterApp() override;

    static ClusterApp *create(QQmlEngine *qmlEngine, QJSEngine *jsEngine);
    static void setInstance(ClusterApp *instance);

    // 起動時のコマンドライン指定 (保存はしない)
    void overrideSource(SourceType type, int networkPort, const QString &acHost, int acPort);
    void startDataSource();

    VehicleData *vehicle() const { return m_vehicle; }
    PeakHold *peakHold() const { return m_peakHold; }
    WarningMemory *warningMemory() const { return m_warningMemory; }
    AdaptiveWarning *warnings() const { return m_warnings; }
    ShiftAssist *shiftAssist() const { return m_shiftAssist; }
    SensorDiagnostics *diagnostics() const { return m_diagnostics; }
    DayNightController *dayNight() const { return m_dayNight; }
    BrightnessController *brightness() const { return m_brightness; }
    StartupAnimationController *startup() const { return m_startup; }

    SourceType sourceType() const { return m_sourceType; }
    QString sourceName() const { return m_sourceName; }
    bool simulation() const { return m_sim != nullptr; }
    int networkPort() const { return m_networkPort; }
    void setNetworkPort(int port);
    QString acHost() const { return m_acHost; }
    void setAcHost(const QString &host);
    int acPort() const { return m_acPort; }
    void setAcPort(int port);
    QString injectionState() const { return m_injectionState; }

    // データソースを切り替える (同じ種類を指定すると現在の設定で再接続)
    Q_INVOKABLE void switchSource(int type);

    // ---- シミュレーター操作 (シミュレーション時のみ有効) ----
    Q_INVOKABLE void simToggleLinkLoss();
    Q_INVOKABLE void simToggleSensorFault(const QString &key);
    Q_INVOKABLE void simToggleImplausible(const QString &key);
    Q_INVOKABLE void simToggleDropout(const QString &key);
    Q_INVOKABLE void simSetScenario(int scenario); // 1: オーバーヒート / 2: オーバーブースト (同じ値で解除)
    Q_INVOKABLE void simToggleHeadlight();
    Q_INVOKABLE void simToggleLamp(const QString &key);
    Q_INVOKABLE void simClearInjections();

signals:
    void sourceChanged();
    void sourceSettingsChanged();
    void injectionStateChanged();

private:
    template <typename F>
    void invokeOnSim(F &&fn);
    void createSource();
    void stopSource();
    void saveSourceSettings();
    void onSourceMeta(const QVariantMap &info);

    static inline ClusterApp *s_instance = nullptr;
    static inline QJSEngine *s_engine = nullptr;

    VehicleData *m_vehicle = nullptr;
    PeakHold *m_peakHold = nullptr;
    WarningMemory *m_warningMemory = nullptr;
    AdaptiveWarning *m_warnings = nullptr;
    ShiftAssist *m_shiftAssist = nullptr;
    SensorDiagnostics *m_diagnostics = nullptr;
    DayNightController *m_dayNight = nullptr;
    BrightnessController *m_brightness = nullptr;
    StartupAnimationController *m_startup = nullptr;

    QThread m_sourceThread;
    VehicleDataSource *m_source = nullptr;   // m_sourceThread 上で動作
    SimulationDataSource *m_sim = nullptr;   // m_source がシミュレーターの場合
    SourceType m_sourceType = Simulation;
    QString m_sourceName;
    int m_networkPort = 47610;
    QString m_acHost;
    int m_acPort = 9996;
    QString m_injectionState;
    QString m_lastAutoKey; // 同じ車両で自動レッドゾーンを何度も上書きしないため
};
