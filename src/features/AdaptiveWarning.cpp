#include "AdaptiveWarning.h"

#include "Clock.h"
#include "VehicleData.h"
#include "WarningMemory.h"

#include <QSettings>
#include <algorithm>
#include <cmath>
#include <iterator>

namespace {
constexpr qint64 kNoDataGraceMs = 3000; // 起動直後の未受信は警告しない猶予
constexpr double kKpaToKgf = 0.0101972;
}

AdaptiveWarning::AdaptiveWarning(VehicleData *vehicle, WarningMemory *memory, QObject *parent)
    : QObject(parent)
    , m_vehicle(vehicle)
    , m_memory(memory)
{
    m_boostLimit = QSettings().value(QStringLiteral("warning/boostLimitKpa"), 95.0).toDouble();

    auto constant = [](double v) { return [v] { return v; }; };

    // 0: 水温
    Rule coolant;
    coolant.code = QStringLiteral("COOLANT_TEMP");
    coolant.signal = vehicle->coolantTemperature();
    coolant.cautionOn = constant(105.0);
    coolant.cautionOff = constant(101.0);
    coolant.warnOn = constant(112.0);
    coolant.warnOff = constant(108.0);
    coolant.debounceMs = 1500;
    coolant.escalateAfterS = 30.0;
    coolant.predictFrom = 100.0;
    coolant.predictRate = 0.6; // °C/s
    coolant.message = [](int level, double v) {
        return level >= 2 ? QStringLiteral("水温異常 %1°C  安全な場所に停車してください").arg(v, 0, 'f', 0)
                          : QStringLiteral("水温上昇 %1°C").arg(v, 0, 'f', 0);
    };
    m_rules.append(coolant);

    // 1: 吸気温
    Rule iat;
    iat.code = QStringLiteral("INTAKE_AIR_TEMP");
    iat.signal = vehicle->intakeAirTemperature();
    iat.cautionOn = constant(55.0);
    iat.cautionOff = constant(50.0);
    iat.warnOn = constant(65.0);
    iat.warnOff = constant(60.0);
    iat.debounceMs = 2000;
    iat.escalateAfterS = 60.0;
    iat.message = [](int level, double v) {
        return level >= 2 ? QStringLiteral("吸気温異常 %1°C").arg(v, 0, 'f', 0)
                          : QStringLiteral("吸気温上昇 %1°C").arg(v, 0, 'f', 0);
    };
    m_rules.append(iat);

    // 2: 過給圧 (オーバーブースト)。しきい値は設定値に追従する。
    Rule boost;
    boost.code = QStringLiteral("OVERBOOST");
    boost.signal = vehicle->intakePressure();
    boost.cautionOn = [this] { return m_boostLimit; };
    boost.cautionOff = [this] { return m_boostLimit - 8.0; };
    boost.warnOn = [this] { return m_boostLimit + 15.0; };
    boost.warnOff = [this] { return m_boostLimit + 5.0; };
    boost.debounceMs = 250;
    boost.escalateAfterS = 3.0; // オーバーブーストの持続は短時間でも危険
    boost.message = [](int level, double v) {
        return (level >= 2 ? QStringLiteral("過給圧異常 %1 kg/cm²  アクセルを戻してください")
                           : QStringLiteral("過給圧上限超過 %1 kg/cm²"))
            .arg(v * kKpaToKgf, 0, 'f', 2);
    };
    m_rules.append(boost);

    // 3: 燃料残量 (下限側)
    Rule fuel;
    fuel.code = QStringLiteral("FUEL_LOW");
    fuel.signal = vehicle->fuelLevel();
    fuel.lowSide = true;
    fuel.cautionOn = constant(12.0);
    fuel.cautionOff = constant(15.0);
    fuel.warnOn = constant(5.0);
    fuel.warnOff = constant(7.0);
    fuel.debounceMs = 5000; // 液面の揺れを無視
    fuel.message = [](int level, double v) {
        return level >= 2 ? QStringLiteral("燃料残量わずか %1%").arg(v, 0, 'f', 0)
                          : QStringLiteral("燃料残量低下 %1%").arg(v, 0, 'f', 0);
    };
    m_rules.append(fuel);

    // 4～8: 警告灯 (0/1 のフラグ信号)。warnLevel=2 は赤 (即停車レベル)、1 はアンバー。
    auto flag = [&](const char *code, VehicleSignal *sig, int warnLevel, const QString &text, int debounceMs) {
        Rule r;
        r.code = QString::fromLatin1(code);
        r.signal = sig;
        r.cautionOn = constant(0.5);
        r.cautionOff = constant(0.5);
        r.warnOn = constant(warnLevel >= 2 ? 0.5 : 2.0);
        r.warnOff = constant(warnLevel >= 2 ? 0.5 : 2.0);
        r.debounceMs = debounceMs;
        r.message = [text](int, double) { return text; };
        m_rules.append(r);
    };
    flag("OIL_PRESSURE", vehicle->signalByKey(QStringLiteral("oilPressure")), 2,
         QStringLiteral("油圧低下  直ちにエンジンを停止してください"), 300);
    flag("CHECK_ENGINE", vehicle->signalByKey(QStringLiteral("checkEngine")), 1,
         QStringLiteral("エンジン警告灯が点灯しています"), 500);

    // 6: 充電系統 (バッテリー電圧の下限側)
    Rule charge;
    charge.code = QStringLiteral("CHARGE");
    charge.signal = vehicle->signalByKey(QStringLiteral("batteryVoltage"));
    charge.lowSide = true;
    charge.cautionOn = constant(11.8);
    charge.cautionOff = constant(12.2);
    charge.warnOn = constant(11.0);
    charge.warnOff = constant(11.4);
    charge.debounceMs = 3000; // セルモーター回転中の電圧降下は無視
    charge.message = [](int level, double v) {
        return (level >= 2 ? QStringLiteral("充電系統異常 %1 V") : QStringLiteral("バッテリー電圧低下 %1 V")).arg(v, 0, 'f', 1);
    };
    m_rules.append(charge);

    flag("ABS", vehicle->signalByKey(QStringLiteral("abs")), 1, QStringLiteral("ABS 警告灯が点灯しています"), 500);
    flag("TIRE_PRESSURE", vehicle->signalByKey(QStringLiteral("tirePressure")), 1,
         QStringLiteral("タイヤ空気圧が低下しています"), 1000);

    m_startMono = Clock::monoMs();
    m_timer.setInterval(100);
    connect(&m_timer, &QTimer::timeout, this, &AdaptiveWarning::evaluate);
    m_timer.start();
}

void AdaptiveWarning::setBoostLimitKpa(double kpa)
{
    if (qFuzzyCompare(m_boostLimit, kpa))
        return;
    m_boostLimit = kpa;
    QSettings().setValue(QStringLiteral("warning/boostLimitKpa"), kpa);
    emit boostLimitKpaChanged();
}

void AdaptiveWarning::restartGrace()
{
    m_startMono = Clock::monoMs();
}

int AdaptiveWarning::hysteresis(int current, double v, const Rule &r)
{
    // lowSide の場合は値の符号を反転させて同じ判定を使う
    const double s = r.lowSide ? -1.0 : 1.0;
    const double x = v * s;
    if (x >= r.warnOn() * s)
        return 2;
    if (current == 2 && x >= r.warnOff() * s)
        return 2;
    if (x >= r.cautionOn() * s)
        return 1;
    if (current >= 1 && x >= r.cautionOff() * s)
        return 1;
    return 0;
}

void AdaptiveWarning::evaluate()
{
    const qint64 now = Clock::monoMs();
    auto snapshot = [this] {
        QVector<int> v;
        for (const Rule &r : std::as_const(m_rules))
            v.append(r.level);
        v << m_sensorLevel << m_commLevel;
        return v;
    };
    const QVector<int> before = snapshot();
    for (Rule &r : m_rules)
        evaluateRule(r, now);
    evaluateSignals(now);
    if (snapshot() != before)
        emit levelsChanged();
}

void AdaptiveWarning::evaluateRule(Rule &r, qint64 now)
{
    if (!r.signal->isValid()) {
        // 値が信用できないときは判定しない (センサー/通信警告が代わりに出る)
        if (r.level != 0) {
            r.level = 0;
            m_memory->clear(r.code);
        }
        r.pending = 0;
        r.pendingSince = -1;
        r.lastValueMono = -1;
        return;
    }

    const double v = r.signal->value();

    // 変化率 (指数移動平均)
    if (r.lastValueMono >= 0) {
        const double dt = (now - r.lastValueMono) / 1000.0;
        if (dt > 0.0)
            r.rate = r.rate * 0.85 + ((v - r.lastValue) / dt) * 0.15;
    }
    r.lastValue = v;
    r.lastValueMono = now;

    int target = hysteresis(r.level, v, r);

    // 予測: しきい値前でも急上昇していれば注意
    if (r.predictFrom > 0.0 && target == 0 && v >= r.predictFrom && r.rate >= r.predictRate)
        target = 1;

    // 格上げ: 注意が長く続いたら警告に
    if (r.escalateAfterS > 0.0 && r.level >= 1 && target >= 1
        && (now - r.levelSince) / 1000.0 >= r.escalateAfterS)
        target = 2;

    if (target > r.level) {
        // 立ち上がりはデバウンス
        if (r.pending != target) {
            r.pending = target;
            r.pendingSince = now;
        }
        if (now - r.pendingSince < r.debounceMs)
            target = r.level;
    } else {
        r.pending = 0;
        r.pendingSince = -1;
    }

    if (target != r.level) {
        if (r.level == 0 || target == 0)
            r.levelSince = now;
        r.level = target;
    }

    if (r.level > 0)
        m_memory->raise(r.code, QStringLiteral("車両"), r.level, r.message(r.level, v));
    else
        m_memory->clear(r.code);
}

void AdaptiveWarning::evaluateSignals(qint64 now)
{
    int sensor = 0;
    int comm = 0;
    const bool linkUp = m_vehicle->linkUp();
    // ゲームのポーズ・メニュー中は値が止まるのが正常なので、個別の途絶警告は出さない
    const bool live = m_vehicle->sourceLive();
    const bool pastGrace = now - m_startMono > kNoDataGraceMs;

    // 通信路全体
    const QString linkCode = QStringLiteral("COMM_LINK");
    if (!linkUp && pastGrace) {
        m_memory->raise(linkCode, QStringLiteral("通信"), WarningMemory::Warning, QStringLiteral("車両通信が切断されています"));
        comm = 2;
    } else {
        m_memory->clear(linkCode);
    }

    for (VehicleSignal *s : m_vehicle->signalList()) {
        const QString sensorCode = QStringLiteral("SENSOR_") + s->key().toUpper();
        const QString commCode = QStringLiteral("COMM_") + s->key().toUpper();
        const auto st = s->status();

        if (s->isSensorFault()) {
            // 走行に直結する信号は重大度を上げる
            const bool critical = s == m_vehicle->coolantTemperature() || s == m_vehicle->intakePressure()
                               || s == m_vehicle->speed() || s == m_vehicle->rpm();
            const int sev = critical ? WarningMemory::Warning : WarningMemory::Caution;
            m_memory->raise(sensorCode, QStringLiteral("センサー"), sev,
                            QStringLiteral("%1センサー異常 (%2)").arg(s->displayName(), s->faultReason()));
            sensor = std::max(sensor, sev);
        } else {
            m_memory->clear(sensorCode);
        }

        // 通信路全体が切れているときは個別の通信警告は出さない (COMM_LINK にまとめる)
        const bool commFault = linkUp && live && (st == VehicleSignal::Stale || (st == VehicleSignal::NoData && pastGrace));
        if (commFault) {
            m_memory->raise(commCode, QStringLiteral("通信"), WarningMemory::Caution,
                            QStringLiteral("%1データ途絶").arg(s->displayName()));
            comm = std::max(comm, 1);
        } else {
            m_memory->clear(commCode);
        }
    }

    m_sensorLevel = sensor;
    m_commLevel = comm;
}
