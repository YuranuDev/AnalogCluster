#include "AcUdpDataSource.h"

#include "Clock.h"

#include <QHostInfo>
#include <QNetworkDatagram>
#include <QTimer>
#include <QUdpSocket>
#include <QtEndian>
#include <cstring>

using Vehicle::SignalId;

namespace {

// AC リモートテレメトリーのパケット
//  ハンドシェイク応答: wchar_t carName[50], driverName[50], int identifier, int version,
//                      wchar_t trackName[50], trackConfig[50]  (wchar_t は Windows の 2 バイト) = 408 バイト
//  RTCarInfo:          char identifier ('a'); int size; float speed_Kmh @8; ... float engineRPM @68; ...
//                      int gear @76 (0=R, 1=N, 2=1速)
constexpr int kHandshakeResponseSize = 408;
constexpr int kCarInfoMinSize = 80;
constexpr int kOffsetSpeedKmh = 8;
constexpr int kOffsetTcInAction = 22;  // bool isTcInAction
constexpr int kOffsetEngineRpm = 68;
constexpr int kOffsetGear = 76;
constexpr qint64 kRxTimeoutMs = 1500;

float readFloat(const char *p)
{
    const quint32 u = qFromLittleEndian<quint32>(p);
    float f;
    std::memcpy(&f, &u, sizeof f);
    return f;
}

qint32 readInt(const char *p)
{
    return qFromLittleEndian<qint32>(p);
}

QString readWString(const char *p, int chars)
{
    QString s;
    for (int i = 0; i < chars; ++i) {
        const char16_t c = qFromLittleEndian<quint16>(p + i * 2);
        if (c == 0)
            break;
        s.append(QChar(c));
    }
    return s;
}

} // namespace

AcUdpDataSource::AcUdpDataSource(const QString &host, quint16 port, QObject *parent)
    : VehicleDataSource(parent)
    , m_hostName(host)
    , m_port(port)
{
}

QString AcUdpDataSource::name() const
{
    return QStringLiteral("Assetto Corsa UDP %1:%2").arg(m_hostName).arg(m_port);
}

void AcUdpDataSource::start()
{
    // このソースが提供できるのは 3 信号だけ。それ以外は「非対応」になる。
    emit capabilitiesChanged({int(SignalId::Speed), int(SignalId::Rpm), int(SignalId::Gear), int(SignalId::Traction)});
    emit linkStateChanged(false);

    m_host = QHostAddress(m_hostName);
    if (m_host.isNull() && !m_hostName.isEmpty()) {
        // ホスト名の解決 (この処理はデータソース用スレッドで行うので UI は止まらない)
        const QHostInfo info = QHostInfo::fromName(m_hostName);
        for (const QHostAddress &a : info.addresses()) {
            if (a.protocol() == QAbstractSocket::IPv4Protocol) {
                m_host = a;
                break;
            }
        }
    }
    if (m_host.isNull()) {
        publishInfo(QStringLiteral("error"), QStringLiteral("ゲームPCのアドレスが未設定または不正です: \"%1\"").arg(m_hostName));
        return;
    }

    if (!m_socket) {
        m_socket = new QUdpSocket(this);
        connect(m_socket, &QUdpSocket::readyRead, this, &AcUdpDataSource::onReadyRead);
        m_timer = new QTimer(this);
        m_timer->setInterval(500);
        connect(m_timer, &QTimer::timeout, this, &AcUdpDataSource::onTick);
    }
    if (!m_socket->bind(QHostAddress::AnyIPv4, 0)) {
        publishInfo(QStringLiteral("error"), m_socket->errorString());
        return;
    }
    publishInfo(QStringLiteral("waiting"));
    sendOperation(Handshake);
    m_timer->start();
}

void AcUdpDataSource::stop()
{
    if (m_timer)
        m_timer->stop();
    if (m_socket && m_subscribed)
        sendOperation(Dismiss);
    m_subscribed = false;
    if (m_socket)
        m_socket->close();
    setLink(false);
}

void AcUdpDataSource::sendOperation(Operation op)
{
    QByteArray pkt(12, '\0');
    qToLittleEndian<qint32>(1, pkt.data());      // identifier (任意)
    qToLittleEndian<qint32>(1, pkt.data() + 4);  // version
    qToLittleEndian<qint32>(op, pkt.data() + 8); // operationId
    m_socket->writeDatagram(pkt, m_host, m_port);
}

void AcUdpDataSource::onTick()
{
    const qint64 now = Clock::monoMs();
    if (m_lastRx < 0 || now - m_lastRx > kRxTimeoutMs) {
        // 応答がない: ゲームが起動していない / セッション外 / 再起動された → ハンドシェイクからやり直す
        if (m_link) {
            setLink(false);
            publishInfo(QStringLiteral("waiting"));
        }
        m_subscribed = false;
        sendOperation(Handshake);
    }
}

void AcUdpDataSource::onReadyRead()
{
    while (m_socket->hasPendingDatagrams()) {
        const QNetworkDatagram dg = m_socket->receiveDatagram(4096);
        if (!dg.isValid())
            continue;
        if (!dg.senderAddress().isEqual(m_host, QHostAddress::TolerantConversion))
            continue;
        const QByteArray data = dg.data();
        if (data.size() == kHandshakeResponseSize)
            handleHandshake(data);
        else if (data.size() >= kCarInfoMinSize && data.at(0) == 'a')
            handleCarInfo(data);
    }
}

void AcUdpDataSource::handleHandshake(const QByteArray &data)
{
    m_vehicle = readWString(data.constData(), 50);
    m_lastRx = Clock::monoMs();
    sendOperation(SubscribeUpdate);
    m_subscribed = true;
    publishInfo(QStringLiteral("live"));
}

void AcUdpDataSource::handleCarInfo(const QByteArray &data)
{
    const qint64 now = Clock::monoMs();
    m_lastRx = now;
    setLink(true);

    const char *p = data.constData();
    const float speed = readFloat(p + kOffsetSpeedKmh);
    const float rpm = readFloat(p + kOffsetEngineRpm);
    const qint32 gear = readInt(p + kOffsetGear);

    emit sampleReady(SignalId::Speed, speed, now);
    emit sampleReady(SignalId::Rpm, rpm, now);
    emit sampleReady(SignalId::Gear, double(gear - 1), now); // 0=R,1=N,2=1速 → -1,0,1
    emit sampleReady(SignalId::Traction, p[kOffsetTcInAction] ? 1.0 : 0.0, now);
}

void AcUdpDataSource::setLink(bool up)
{
    if (m_link == up)
        return;
    m_link = up;
    emit linkStateChanged(up);
}

void AcUdpDataSource::publishInfo(const QString &state, const QString &error)
{
    QVariantMap info;
    info.insert(QStringLiteral("state"), state);
    info.insert(QStringLiteral("error"), error);
    info.insert(QStringLiteral("vehicle"), m_vehicle);
    info.insert(QStringLiteral("peer"), QStringLiteral("%1:%2").arg(m_host.toString()).arg(m_port));
    info.insert(QStringLiteral("src"), QStringLiteral("ac-udp"));
    emit sourceInfoChanged(info);
}
