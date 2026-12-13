#pragma once

#include "VehicleDataSource.h"

#include <QRandomGenerator>
#include <QSet>
#include <QTimer>

// 車両通信なしで全機能を動作させるためのシミュレーター。
// 簡易的な車両・エンジンモデルで「発進→加速(シフト)→巡航→減速→停止」を繰り返す。
// 異常注入 (通信断・センサー異常・異常値・途絶・オーバーヒート・オーバーブースト) にも対応。
class SimulationDataSource : public VehicleDataSource
{
    Q_OBJECT
public:
    enum Scenario { Normal = 0, Overheat = 1, Overboost = 2 };

    explicit SimulationDataSource(QObject *parent = nullptr);

    QString name() const override { return QStringLiteral("Simulation"); }

public slots:
    void start() override;
    void stop() override;

    void toggleLinkLoss();
    void toggleSensorFault(int signalId);
    void toggleImplausible(int signalId);
    void toggleDropout(int signalId);
    void setScenario(int scenario);
    void toggleHeadlight();
    void toggleForcedLamp(int signalId); // 警告灯を強制点灯 (バッテリーは低電圧を注入)
    void clearInjections();

signals:
    void injectionStateChanged(const QString &summary);

private:
    enum class Phase { Idle, Accelerate, Shifting, Cruise, Decelerate };

    void onTimer();
    void step(double dt);
    void publish(qint64 monoMs);
    void emitValue(Vehicle::SignalId id, double value, qint64 monoMs);
    void enterPhase(Phase p, double duration = 0.0);
    double wheelRpm(int gear) const;
    double uniform(double lo, double hi);
    double noise(double amplitude);
    void emitInjectionState();

    QTimer *m_timer = nullptr;
    QRandomGenerator m_rng;
    qint64 m_lastMono = -1;
    quint64 m_tickCount = 0;

    // 走行状態
    Phase m_phase = Phase::Idle;
    double m_phaseTime = 0.0;
    double m_phaseDuration = 3.0;
    int m_gear = 0;
    double m_speed = 0.0;      // m/s
    double m_rpm = 800.0;
    double m_throttle = 0.0;
    double m_brake = 0.0;      // m/s^2
    double m_targetThrottle = 0.7;
    double m_shiftRpm = 6000.0;
    double m_targetSpeedKmh = 100.0;

    // 補機状態
    double m_boost = -60.0;    // kPa
    double m_coolant = 28.0;   // °C
    double m_iat = 24.0;       // °C
    double m_fuel = 72.0;      // %
    bool m_headlight = false;

    // 表示灯
    double m_runTime = 0.0;      // 起動からの経過 (シートベルト警告用)
    double m_turnTimer = 0.0;    // >0 の間ウインカー点灯
    int m_turnSide = 0;          // -1 左 / 1 右
    bool m_doorOpen = false;
    bool m_traction = false;

    // 異常注入
    int m_scenario = Normal;
    bool m_linkLost = false;
    QSet<int> m_sensorFault;
    QSet<int> m_implausible;
    QSet<int> m_dropout;
    QSet<int> m_forcedLamp;
};
