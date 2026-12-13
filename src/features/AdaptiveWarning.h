#pragma once

#include <QObject>
#include <QTimer>
#include <QVector>
#include <QtQml/qqmlregistration.h>
#include <functional>

class VehicleData;
class VehicleSignal;
class WarningMemory;

// 状況に応じて警告レベルを判定する。
//  - ヒステリシス付きの2段階しきい値 (注意 / 警告)
//  - 立ち上がり側のみデバウンス (瞬間的なノイズで点灯させない)
//  - 注意状態が長く続いたら警告へ格上げ
//  - 水温は上昇速度から早期に注意を出す (予測)
//  - センサー異常と通信異常を別カテゴリで扱い、通信路全体の断では個別警告をまとめる
// 判定結果は WarningMemory に記録する。
class AdaptiveWarning : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("AdaptiveWarning is provided by Cluster")

    Q_PROPERTY(int coolantLevel READ coolantLevel NOTIFY levelsChanged)
    Q_PROPERTY(int intakeTempLevel READ intakeTempLevel NOTIFY levelsChanged)
    Q_PROPERTY(int boostLevel READ boostLevel NOTIFY levelsChanged)
    Q_PROPERTY(int fuelLevel READ fuelLevel NOTIFY levelsChanged)
    Q_PROPERTY(int oilPressureLevel READ oilPressureLevel NOTIFY levelsChanged)
    Q_PROPERTY(int checkEngineLevel READ checkEngineLevel NOTIFY levelsChanged)
    Q_PROPERTY(int chargeLevel READ chargeLevel NOTIFY levelsChanged)
    Q_PROPERTY(int absLevel READ absLevel NOTIFY levelsChanged)
    Q_PROPERTY(int tirePressureLevel READ tirePressureLevel NOTIFY levelsChanged)
    Q_PROPERTY(int sensorLevel READ sensorLevel NOTIFY levelsChanged)
    Q_PROPERTY(int commLevel READ commLevel NOTIFY levelsChanged)
    Q_PROPERTY(double boostLimitKpa READ boostLimitKpa WRITE setBoostLimitKpa NOTIFY boostLimitKpaChanged)

public:
    AdaptiveWarning(VehicleData *vehicle, WarningMemory *memory, QObject *parent = nullptr);

    int coolantLevel() const { return levelAt(0); }
    int intakeTempLevel() const { return levelAt(1); }
    int boostLevel() const { return levelAt(2); }
    int fuelLevel() const { return levelAt(3); }
    int oilPressureLevel() const { return levelAt(4); }
    int checkEngineLevel() const { return levelAt(5); }
    int chargeLevel() const { return levelAt(6); }
    int absLevel() const { return levelAt(7); }
    int tirePressureLevel() const { return levelAt(8); }
    int sensorLevel() const { return m_sensorLevel; }
    int commLevel() const { return m_commLevel; }
    double boostLimitKpa() const { return m_boostLimit; }
    void setBoostLimitKpa(double kpa);

    // データソース切替時: 未受信警告の猶予を取り直す
    void restartGrace();

signals:
    void levelsChanged();
    void boostLimitKpaChanged();

private:
    struct Rule {
        QString code;
        VehicleSignal *signal = nullptr;
        bool lowSide = false;               // true: 値が下がると警告 (燃料など)
        std::function<double()> cautionOn;  // 注意点灯
        std::function<double()> cautionOff; // 注意消灯
        std::function<double()> warnOn;
        std::function<double()> warnOff;
        int debounceMs = 500;
        double escalateAfterS = 0.0;        // 0 で格上げなし
        double predictFrom = 0.0;           // 予測を有効にする値 (0 で無効)
        double predictRate = 0.0;           // 単位/秒
        std::function<QString(int level, double value)> message;

        int level = 0;
        int pending = 0;
        qint64 pendingSince = -1;
        qint64 levelSince = 0;
        double lastValue = 0.0;
        qint64 lastValueMono = -1;
        double rate = 0.0;
    };

    void evaluate();
    void evaluateRule(Rule &r, qint64 now);
    void evaluateSignals(qint64 now);
    static int hysteresis(int current, double v, const Rule &r);
    int levelAt(int i) const { return i < m_rules.size() ? m_rules[i].level : 0; }

    VehicleData *m_vehicle;
    WarningMemory *m_memory;
    QVector<Rule> m_rules;
    QTimer m_timer;
    qint64 m_startMono = 0;
    int m_sensorLevel = 0;
    int m_commLevel = 0;
    double m_boostLimit = 95.0;
};
