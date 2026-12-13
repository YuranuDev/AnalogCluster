#pragma once

#include "VehicleDataSource.h"

#include <QHostAddress>
#include <QList>
#include <QVariantMap>

class QJsonObject;
class QTimer;
class QUdpSocket;

// 別PCのブリッジ (Assetto Corsa / OBD / CAN ゲートウェイなど) から
// UDP で JSON テレメトリーを受信する。仕様は docs/telemetry-protocol.md。
//
// - 最初に受信した送信元にロックし、その送信元が途絶するまで他は無視する (複数ブリッジの混線防止)
// - seq が戻ったパケットは捨てる (UDP の順序入れ替わり対策)
// - state が "live" 以外のときは値を流さない (ゲームのポーズ中の値を正常値として表示しない)
// - 一定時間受信がなければ通信路断として扱う
// - 自動探索: 送信側のブロードキャスト "acl-discover" probe に announce を返し、IP 設定なしで接続させる
class NetworkDataSource : public VehicleDataSource
{
    Q_OBJECT
public:
    static constexpr quint16 kDefaultPort = 47610;

    explicit NetworkDataSource(quint16 port, QObject *parent = nullptr);

    QString name() const override;

public slots:
    void start() override;
    void stop() override;

private:
    void onReadyRead();
    void onWatchdog();
    void handleDatagram(const QByteArray &data, const QHostAddress &sender, quint16 senderPort);
    void handleDiscovery(const QJsonObject &o, const QHostAddress &sender, quint16 senderPort);
    void setLink(bool up);
    void publishInfo();

    const quint16 m_port;
    QUdpSocket *m_socket = nullptr;
    QTimer *m_watchdog = nullptr;

    bool m_link = false;
    qint64 m_lastRx = -1;
    QHostAddress m_peer;
    quint16 m_peerPort = 0;
    qint64 m_lastSeq = -1;
    QString m_state;
    QString m_srcName;
    QString m_error;
    QVariantMap m_meta;
    QList<int> m_caps;
    bool m_capsKnown = false;
    int m_linkTimeoutMs = 1000;
};
