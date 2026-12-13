#pragma once

#include "SignalId.h"
#include "VehicleSignal.h"

#include <QObject>
#include <QTimer>
#include <QVector>
#include <QtQml/qqmlregistration.h>

// UI から見える車両データの唯一の窓口。
// 通信モジュール(VehicleDataSource)からは signal/slot 経由でのみ値を受け取り、
// UI からは通信処理を一切呼ばない。
class VehicleData : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("VehicleData is provided by Cluster")

    Q_PROPERTY(VehicleSignal *speed READ speed CONSTANT)
    Q_PROPERTY(VehicleSignal *rpm READ rpm CONSTANT)
    Q_PROPERTY(VehicleSignal *coolantTemperature READ coolantTemperature CONSTANT)
    Q_PROPERTY(VehicleSignal *intakePressure READ intakePressure CONSTANT)
    Q_PROPERTY(VehicleSignal *intakeAirTemperature READ intakeAirTemperature CONSTANT)
    Q_PROPERTY(VehicleSignal *fuelLevel READ fuelLevel CONSTANT)
    Q_PROPERTY(VehicleSignal *gearPosition READ gearPosition CONSTANT)
    Q_PROPERTY(VehicleSignal *headlight READ headlight CONSTANT)
    Q_PROPERTY(QString gearText READ gearText NOTIFY gearTextChanged)
    Q_PROPERTY(bool linkUp READ linkUp NOTIFY linkUpChanged)
    Q_PROPERTY(double odometerKm READ odometerKm NOTIFY tripChanged)
    Q_PROPERTY(double tripAKm READ tripAKm NOTIFY tripChanged)
    Q_PROPERTY(double tripBKm READ tripBKm NOTIFY tripChanged)
    Q_PROPERTY(QString sourceState READ sourceState NOTIFY sourceInfoChanged)
    Q_PROPERTY(bool sourceLive READ sourceLive NOTIFY sourceInfoChanged)
    Q_PROPERTY(QString vehicleName READ vehicleName NOTIFY sourceInfoChanged)
    Q_PROPERTY(QString sourcePeer READ sourcePeer NOTIFY sourceInfoChanged)
    Q_PROPERTY(QString sourceError READ sourceError NOTIFY sourceInfoChanged)

public:
    explicit VehicleData(QObject *parent = nullptr);
    ~VehicleData() override;

    VehicleSignal *signal(Vehicle::SignalId id) const;
    const QVector<VehicleSignal *> &signalList() const { return m_signals; }
    int idForKey(const QString &key) const;
    // QML 用: キー (docs/telemetry-protocol.md) から信号を取得
    Q_INVOKABLE VehicleSignal *signalByKey(const QString &key) const;

    VehicleSignal *speed() const { return signal(Vehicle::SignalId::Speed); }
    VehicleSignal *rpm() const { return signal(Vehicle::SignalId::Rpm); }
    VehicleSignal *coolantTemperature() const { return signal(Vehicle::SignalId::CoolantTemp); }
    VehicleSignal *intakePressure() const { return signal(Vehicle::SignalId::IntakePressure); }
    VehicleSignal *intakeAirTemperature() const { return signal(Vehicle::SignalId::IntakeAirTemp); }
    VehicleSignal *fuelLevel() const { return signal(Vehicle::SignalId::FuelLevel); }
    VehicleSignal *gearPosition() const { return signal(Vehicle::SignalId::Gear); }
    VehicleSignal *headlight() const { return signal(Vehicle::SignalId::Headlight); }

    QString gearText() const;
    bool linkUp() const { return m_linkUp; }
    double odometerKm() const { return m_odoKm; }
    double tripAKm() const { return m_tripAKm; }
    double tripBKm() const { return m_tripBKm; }
    QString sourceState() const { return m_sourceState; }
    // state が空 (未申告) または "live" のときだけ値を流している
    bool sourceLive() const { return m_sourceState.isEmpty() || m_sourceState == QLatin1String("live"); }
    QString vehicleName() const { return m_vehicleName; }
    QString sourcePeer() const { return m_sourcePeer; }
    QString sourceError() const { return m_sourceError; }

    // データソース切替時に全信号を初期状態へ戻す
    void resetForNewSource();

    Q_INVOKABLE void resetTripA();
    Q_INVOKABLE void resetTripB();

public slots:
    // 通信モジュールから(キュー接続で)呼ばれる
    void onSample(Vehicle::SignalId id, double value, qint64 monoMs);
    void onSensorFault(Vehicle::SignalId id, const QString &reason, qint64 monoMs);
    void onLinkStateChanged(bool up);
    void onCapabilitiesChanged(const QList<int> &supportedIds);
    void onSourceInfoChanged(const QVariantMap &info);

signals:
    void gearTextChanged();
    void linkUpChanged();
    void tripChanged();
    void sourceInfoChanged();
    void sourceMetaReceived(const QVariantMap &info);

private:
    void integrateDistance(double kmh, qint64 monoMs);
    void saveOdometer();

    QVector<VehicleSignal *> m_signals;
    QTimer m_tick;
    QTimer m_saveTimer;
    bool m_linkUp = false;
    double m_odoKm = 0.0;
    double m_tripAKm = 0.0;
    double m_tripBKm = 0.0;
    qint64 m_lastSpeedMono = -1;
    double m_lastSpeedKmh = 0.0;
    qint64 m_lastTripEmitKey = -1;
    QString m_sourceState;
    QString m_vehicleName;
    QString m_sourcePeer;
    QString m_sourceError;
};
