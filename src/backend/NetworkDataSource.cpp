#include "NetworkDataSource.h"

#include "Clock.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkDatagram>
#include <QSysInfo>
#include <QTimer>
#include <QUdpSocket>
#include <algorithm>

using Vehicle::SignalId;

namespace {
constexpr int kMaxDatagram = 16 * 1024;
const QString kProto = QStringLiteral("acl-telemetry");
const QString kDiscoverProto = QStringLiteral("acl-discover");
}

NetworkDataSource::NetworkDataSource(quint16 port, QObject *parent)
    : VehicleDataSource(parent)
    , m_port(port)
{
}

QString NetworkDataSource::name() const
{
    return QStringLiteral("Network UDP :%1").arg(m_port);
}

void NetworkDataSource::start()
{
    if (!m_socket) {
        m_socket = new QUdpSocket(this);
        connect(m_socket, &QUdpSocket::readyRead, this, &NetworkDataSource::onReadyRead);
        m_watchdog = new QTimer(this);
        m_watchdog->setInterval(100);
        connect(m_watchdog, &QTimer::timeout, this, &NetworkDataSource::onWatchdog);
    }

    m_error.clear();
    if (!m_socket->bind(QHostAddress::AnyIPv4, m_port, QUdpSocket::ShareAddress | QUdpSocket::ReuseAddressHint)) {
        m_error = QStringLiteral("UDP %1 を開けません: %2").arg(m_port).arg(m_socket->errorString());
        m_state = QStringLiteral("error");
    } else {
        m_state = QStringLiteral("waiting");
    }
    emit linkStateChanged(false);
    publishInfo();
    m_watchdog->start();
}

void NetworkDataSource::stop()
{
    if (m_watchdog)
        m_watchdog->stop();
    if (m_socket)
        m_socket->close();
    setLink(false);
}

void NetworkDataSource::onReadyRead()
{
    while (m_socket->hasPendingDatagrams()) {
        const QNetworkDatagram dg = m_socket->receiveDatagram(kMaxDatagram);
        if (dg.isValid())
            handleDatagram(dg.data(), dg.senderAddress(), quint16(dg.senderPort()));
    }
}

void NetworkDataSource::handleDatagram(const QByteArray &data, const QHostAddress &sender, quint16 senderPort)
{
    QJsonParseError err;
    const QJsonDocument doc = QJsonDocument::fromJson(data, &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject())
        return;
    const QJsonObject o = doc.object();
    const QString proto = o.value(QStringLiteral("proto")).toString();
    if (proto == kDiscoverProto) {
        handleDiscovery(o, sender, senderPort);
        return;
    }
    if (proto != kProto || o.value(QStringLiteral("v")).toInt() != 1)
        return;

    const qint64 now = Clock::monoMs();
    bool infoDirty = false;

    // ---- 送信元ロック ----
    const bool samePeer = (sender.isEqual(m_peer, QHostAddress::TolerantConversion) && senderPort == m_peerPort);
    if (!samePeer) {
        if (m_link)
            return; // 別の送信元が生きている間は無視
        m_peer = sender;
        m_peerPort = senderPort;
        m_lastSeq = -1;
        infoDirty = true;
    }

    // ---- 順序チェック ----
    if (o.contains(QStringLiteral("seq"))) {
        const qint64 seq = o.value(QStringLiteral("seq")).toInteger(-1);
        // 大きく戻った場合はブリッジの再起動とみなして受け入れる
        if (m_lastSeq >= 0 && seq <= m_lastSeq && m_lastSeq - seq < 1000)
            return;
        m_lastSeq = seq;
    }

    const QString state = o.value(QStringLiteral("state")).toString(QStringLiteral("live"));
    if (state == QLatin1String("offline")) {
        // 送信元が終了を通知: すぐに待機状態へ戻し、ロックも外す
        setLink(false);
        m_peer = QHostAddress();
        m_peerPort = 0;
        m_state = QStringLiteral("waiting");
        publishInfo();
        return;
    }

    m_lastRx = now;
    setLink(true);

    if (state != m_state) {
        m_state = state;
        infoDirty = true;
    }
    const QString src = o.value(QStringLiteral("src")).toString();
    if (src != m_srcName) {
        m_srcName = src;
        infoDirty = true;
    }
    if (!m_error.isEmpty()) {
        m_error.clear();
        infoDirty = true;
    }

    // ---- 対応信号 ----
    if (o.contains(QStringLiteral("caps"))) {
        QList<int> caps;
        const QJsonArray arr = o.value(QStringLiteral("caps")).toArray();
        for (const QJsonValue &v : arr) {
            const int id = Vehicle::idForKey(v.toString());
            if (id >= 0 && !caps.contains(id))
                caps.append(id);
        }
        std::sort(caps.begin(), caps.end());
        if (!m_capsKnown || caps != m_caps) {
            m_caps = caps;
            m_capsKnown = true;
            emit capabilitiesChanged(caps);
        }
    }

    // ---- メタ情報 (車名・最高回転・タイムアウト) ----
    if (o.contains(QStringLiteral("meta"))) {
        const QVariantMap meta = o.value(QStringLiteral("meta")).toObject().toVariantMap();
        if (meta != m_meta) {
            m_meta = meta;
            infoDirty = true;
        }
    }

    if (infoDirty)
        publishInfo();

    if (state != QLatin1String("live"))
        return;

    // ---- 値 ----
    const QJsonObject d = o.value(QStringLiteral("d")).toObject();
    for (auto it = d.constBegin(); it != d.constEnd(); ++it) {
        const int id = Vehicle::idForKey(it.key());
        if (id < 0)
            continue;
        const QJsonValue v = it.value();
        if (v.isDouble())
            emit sampleReady(static_cast<SignalId>(id), v.toDouble(), now);
        else if (v.isBool())
            emit sampleReady(static_cast<SignalId>(id), v.toBool() ? 1.0 : 0.0, now);
        // null や文字列は「今回は値なし」として何もしない (タイムアウトで途絶扱いになる)
    }

    // ---- センサー異常 ----
    const QJsonObject f = o.value(QStringLiteral("f")).toObject();
    for (auto it = f.constBegin(); it != f.constEnd(); ++it) {
        const int id = Vehicle::idForKey(it.key());
        if (id >= 0)
            emit sensorFaultReported(static_cast<SignalId>(id), it.value().toString(QStringLiteral("センサー異常")), now);
    }
}

void NetworkDataSource::handleDiscovery(const QJsonObject &o, const QHostAddress &sender, quint16 senderPort)
{
    // 送信側からの「クラスターはいますか」に、自分の受信ポートを返す (ユニキャスト)。
    // 送信側はこの返事の送信元アドレスを宛先として使う。
    if (o.value(QStringLiteral("type")).toString() != QLatin1String("probe"))
        return;
    const bool busy = m_link && !(sender.isEqual(m_peer, QHostAddress::TolerantConversion) && senderPort == m_peerPort);
    QJsonObject reply{
        {QStringLiteral("proto"), kDiscoverProto},
        {QStringLiteral("v"), 1},
        {QStringLiteral("type"), QStringLiteral("announce")},
        {QStringLiteral("port"), int(m_port)},
        {QStringLiteral("name"), QSysInfo::machineHostName()},
        {QStringLiteral("busy"), busy}, // 別の送信元から受信中
    };
    m_socket->writeDatagram(QJsonDocument(reply).toJson(QJsonDocument::Compact), sender, senderPort);
}

void NetworkDataSource::onWatchdog()
{
    if (!m_link)
        return;
    if (Clock::monoMs() - m_lastRx > m_linkTimeoutMs) {
        setLink(false);
        m_peer = QHostAddress();
        m_peerPort = 0;
        m_state = QStringLiteral("waiting");
        publishInfo();
    }
}

void NetworkDataSource::setLink(bool up)
{
    if (m_link == up)
        return;
    m_link = up;
    emit linkStateChanged(up);
}

void NetworkDataSource::publishInfo()
{
    QVariantMap info = m_meta;
    info.insert(QStringLiteral("state"), m_state);
    info.insert(QStringLiteral("error"), m_error);
    info.insert(QStringLiteral("src"), m_srcName);
    info.insert(QStringLiteral("peer"), m_peer.isNull() ? QString()
                                                        : QStringLiteral("%1:%2").arg(m_peer.toString()).arg(m_peerPort));
    emit sourceInfoChanged(info);
}
