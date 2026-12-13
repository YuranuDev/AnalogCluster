#pragma once

#include <QDateTime>
#include <QObject>
#include <QtQml/qqmlregistration.h>

class VehicleData;

// 最高回転数・最高速度・最大ブースト圧の記録。
// 有効 (status == Ok) なデータだけを記録対象にし、異常値でピークが汚れないようにする。
class PeakHold : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("PeakHold is provided by Cluster")

    Q_PROPERTY(double maxRpm READ maxRpm NOTIFY changed)
    Q_PROPERTY(double maxSpeed READ maxSpeed NOTIFY changed)
    Q_PROPERTY(double maxBoost READ maxBoost NOTIFY changed)          // kPa
    Q_PROPERTY(bool hasRpm READ hasRpm NOTIFY changed)
    Q_PROPERTY(bool hasSpeed READ hasSpeed NOTIFY changed)
    Q_PROPERTY(bool hasBoost READ hasBoost NOTIFY changed)
    Q_PROPERTY(QDateTime maxRpmTime READ maxRpmTime NOTIFY changed)
    Q_PROPERTY(QDateTime maxSpeedTime READ maxSpeedTime NOTIFY changed)
    Q_PROPERTY(QDateTime maxBoostTime READ maxBoostTime NOTIFY changed)
    Q_PROPERTY(bool showMarkers READ showMarkers WRITE setShowMarkers NOTIFY showMarkersChanged)

public:
    explicit PeakHold(VehicleData *vehicle, QObject *parent = nullptr);

    double maxRpm() const { return m_maxRpm; }
    double maxSpeed() const { return m_maxSpeed; }
    double maxBoost() const { return m_maxBoost; }
    bool hasRpm() const { return m_hasRpm; }
    bool hasSpeed() const { return m_hasSpeed; }
    bool hasBoost() const { return m_hasBoost; }
    QDateTime maxRpmTime() const { return m_rpmTime; }
    QDateTime maxSpeedTime() const { return m_speedTime; }
    QDateTime maxBoostTime() const { return m_boostTime; }
    bool showMarkers() const { return m_showMarkers; }
    void setShowMarkers(bool show);

    Q_INVOKABLE void resetAll();
    Q_INVOKABLE void resetRpm();
    Q_INVOKABLE void resetSpeed();
    Q_INVOKABLE void resetBoost();

signals:
    void changed();
    void showMarkersChanged();

private:
    static void track(double v, double &maxV, bool &has, QDateTime &when, bool &dirty);

    double m_maxRpm = 0.0;
    double m_maxSpeed = 0.0;
    double m_maxBoost = 0.0;
    bool m_hasRpm = false;
    bool m_hasSpeed = false;
    bool m_hasBoost = false;
    QDateTime m_rpmTime;
    QDateTime m_speedTime;
    QDateTime m_boostTime;
    bool m_showMarkers = true;
};
