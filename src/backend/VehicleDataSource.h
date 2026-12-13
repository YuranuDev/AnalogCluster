#pragma once

#include "SignalId.h"

#include <QList>
#include <QObject>
#include <QString>
#include <QVariantMap>

// 通信モジュールの抽象インターフェース。
// シミュレーション / ネットワーク (Assetto Corsa ブリッジ・OBD ブリッジ) / AC UDP などの実装はこれを継承し、
// 専用スレッドで動作する。UI は具体的な通信実装を知らない。
class VehicleDataSource : public QObject
{
    Q_OBJECT
public:
    using QObject::QObject;
    ~VehicleDataSource() override = default;

    virtual QString name() const = 0;

public slots:
    virtual void start() = 0;
    virtual void stop() = 0;

signals:
    // monoMs は Clock::monoMs() 基準の受信時刻
    void sampleReady(Vehicle::SignalId id, double value, qint64 monoMs);
    // センサー自身が異常を報告した場合 (断線・短絡・自己診断NGなど)
    void sensorFaultReported(Vehicle::SignalId id, const QString &reason, qint64 monoMs);
    // 通信路全体の状態
    void linkStateChanged(bool up);
    // このソースが提供できる信号 (SignalId の int 値)。含まれない信号は「非対応」として扱う
    void capabilitiesChanged(const QList<int> &supportedIds);
    // ソースの付加情報。キー:
    //   state ("live" / "paused" / "menu" / "replay" / "offline" / "error"), vehicle, peer, error,
    //   maxRpm, redlineRpm, timeouts ({key: ms})
    void sourceInfoChanged(const QVariantMap &info);
};
