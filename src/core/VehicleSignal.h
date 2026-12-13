#pragma once

#include <QObject>
#include <QString>
#include <QtQml/qqmlregistration.h>

// 1つの車両データ項目。
// 値・単位・更新時刻・有効性・通信状態を持つ。
//
// 重要: status が Ok 以外のとき value は NaN を返す。
// UI 側が誤って古い値を「正常値」として表示し続けることを型レベルで防ぐ。
// 診断表示には lastValue (最後に受信した生値) を使う。
class VehicleSignal : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("VehicleSignal is owned by VehicleData")

    Q_PROPERTY(QString key READ key CONSTANT)
    Q_PROPERTY(QString displayName READ displayName CONSTANT)
    Q_PROPERTY(QString unit READ unit CONSTANT)
    Q_PROPERTY(double value READ value NOTIFY valueChanged)
    Q_PROPERTY(double lastValue READ lastValue NOTIFY valueChanged)
    Q_PROPERTY(bool valid READ isValid NOTIFY statusChanged)
    Q_PROPERTY(Status status READ status NOTIFY statusChanged)
    Q_PROPERTY(QString statusText READ statusText NOTIFY statusChanged)
    Q_PROPERTY(QString faultReason READ faultReason NOTIFY statusChanged)
    Q_PROPERTY(bool commFault READ isCommFault NOTIFY statusChanged)
    Q_PROPERTY(bool sensorFault READ isSensorFault NOTIFY statusChanged)
    Q_PROPERTY(qint64 lastUpdateEpochMs READ lastUpdateEpochMs NOTIFY valueChanged)
    Q_PROPERTY(qint64 ageMs READ ageMs NOTIFY ageChanged)
    Q_PROPERTY(double updateRateHz READ updateRateHz NOTIFY ageChanged)
    Q_PROPERTY(int updateCount READ updateCount NOTIFY valueChanged)
    Q_PROPERTY(int faultCount READ faultCount NOTIFY statusChanged)
    Q_PROPERTY(int timeoutMs READ timeoutMs NOTIFY timeoutChanged)
    Q_PROPERTY(bool supported READ isSupported NOTIFY statusChanged)
    Q_PROPERTY(double minPlausible READ minPlausible CONSTANT)
    Q_PROPERTY(double maxPlausible READ maxPlausible CONSTANT)

public:
    // 通信異常 (Stale / LinkDown) とセンサー異常 (SensorFault / OutOfRange) を区別する
    enum Status {
        NoData,      // 起動後まだ受信していない / 再接続待ち
        Ok,          // 正常
        Stale,       // この信号だけ更新が途絶 (通信異常)
        LinkDown,    // 通信路全体の切断 (通信異常)
        SensorFault, // センサー側が異常を報告 (センサー異常)
        OutOfRange,  // 物理的にあり得ない値を受信 (センサー異常)
        Unsupported  // 現在のデータソースはこの信号を提供しない (異常ではない)
    };
    Q_ENUM(Status)

    VehicleSignal(const QString &key, const QString &displayName, const QString &unit,
                  double minPlausible, double maxPlausible, int timeoutMs,
                  QObject *parent = nullptr);

    QString key() const { return m_key; }
    QString displayName() const { return m_displayName; }
    QString unit() const { return m_unit; }
    double value() const;
    double lastValue() const { return m_raw; }
    bool isValid() const { return m_status == Ok; }
    Status status() const { return m_status; }
    QString statusText() const;
    QString faultReason() const { return m_reason; }
    bool isCommFault() const { return m_status == Stale || m_status == LinkDown; }
    bool isSensorFault() const { return m_status == SensorFault || m_status == OutOfRange; }
    qint64 lastUpdateEpochMs() const { return m_lastEpochMs; }
    qint64 ageMs() const { return m_ageMs; }
    double updateRateHz() const { return m_rateHz; }
    int updateCount() const { return m_updateCount; }
    int faultCount() const { return m_faultCount; }
    int timeoutMs() const { return m_timeoutMs; }
    bool isSupported() const { return m_supported; }
    double minPlausible() const { return m_min; }
    double maxPlausible() const { return m_max; }

    // 以下は VehicleData (GUI スレッド) からのみ呼ぶ
    void ingest(double value, qint64 monoMs);
    void reportSensorFault(const QString &reason, qint64 monoMs);
    void setLinkUp(bool up);
    void tick(qint64 monoMs);
    void setSupported(bool supported);
    void setTimeoutMs(int ms);       // データソースの更新周期に合わせて変更する
    void resetState();               // データソース切替時に初期状態へ

signals:
    void valueChanged();
    void statusChanged();
    void ageChanged();
    void timeoutChanged();
    void sampleAccepted(double value, qint64 monoMs);

private:
    void setStatus(Status s, const QString &reason = {});

    const QString m_key;
    const QString m_displayName;
    const QString m_unit;
    const double m_min;
    const double m_max;
    const int m_defaultTimeoutMs;
    int m_timeoutMs;
    bool m_supported = true;

    double m_value = 0.0;
    double m_raw = 0.0;
    Status m_status = NoData;
    QString m_reason;
    qint64 m_lastSampleMono = -1;   // 最後に受信した有効/無効サンプルの時刻
    qint64 m_lastMessageMono = -1;  // サンプルまたは異常報告の最終受信時刻
    qint64 m_lastEpochMs = 0;
    qint64 m_ageMs = -1;
    double m_rateHz = 0.0;
    int m_updateCount = 0;
    int m_faultCount = 0;
};
