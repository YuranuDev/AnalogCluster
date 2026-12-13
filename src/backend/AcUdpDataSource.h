#pragma once

#include "VehicleDataSource.h"

#include <QHostAddress>

class QTimer;
class QUdpSocket;

// Assetto Corsa 標準の UDP リモートテレメトリー (ゲーム側ポート 9996) に直接接続する。
// ゲームPCにブリッジを入れずに試せるが、取得できるのは 車速 / 回転数 / ギア / トラクション制御作動 だけ。
// ブースト・燃料・最高回転などが必要な場合は tools/ac_bridge を使う。
class AcUdpDataSource : public VehicleDataSource
{
    Q_OBJECT
public:
    static constexpr quint16 kDefaultPort = 9996;

    AcUdpDataSource(const QString &host, quint16 port, QObject *parent = nullptr);

    QString name() const override;

public slots:
    void start() override;
    void stop() override;

private:
    enum Operation : qint32 { Handshake = 0, SubscribeUpdate = 1, SubscribeSpot = 2, Dismiss = 3 };

    void onReadyRead();
    void onTick();
    void sendOperation(Operation op);
    void handleHandshake(const QByteArray &data);
    void handleCarInfo(const QByteArray &data);
    void setLink(bool up);
    void publishInfo(const QString &state, const QString &error = {});

    const QString m_hostName;
    const quint16 m_port;
    QHostAddress m_host;
    QUdpSocket *m_socket = nullptr;
    QTimer *m_timer = nullptr;
    bool m_link = false;
    bool m_subscribed = false;
    qint64 m_lastRx = -1;
    QString m_vehicle;
};
