#pragma once

#include <QObject>
#include <QString>

// 車両信号の識別子。データソース(通信モジュール)と VehicleData の間の契約。
// keyFor() の文字列はネットワークプロトコル (docs/telemetry-protocol.md) のキーと共通。
namespace Vehicle {
Q_NAMESPACE

enum class SignalId : int {
    Speed = 0,       // km/h
    Rpm,             // rpm
    CoolantTemp,     // °C
    IntakePressure,  // kPa (大気圧基準のゲージ圧。負圧はマイナス)
    IntakeAirTemp,   // °C
    FuelLevel,       // %
    Gear,            // -1:R 0:N 1..n
    Headlight,       // 0/1 (車両ライト信号 = スモール/ロービーム)
    // ---- 警告灯・表示灯 (0/1。BatteryVoltage のみ V) ----
    TurnLeft,
    TurnRight,
    HighBeam,
    CheckEngine,     // エンジン警告 (MIL)
    OilPressure,     // 油圧警告
    BatteryVoltage,  // V (充電警告はしきい値で判定)
    Abs,             // ABS 警告
    Traction,        // トラクション/横滑り制御 作動中
    ParkingBrake,
    Seatbelt,        // 運転席シートベルト未着用
    Door,            // 半ドア
    TirePressure,    // タイヤ空気圧警告
    PitLimiter,      // ピットリミッター (ゲーム用)
    Count
};
Q_ENUM_NS(SignalId)

inline QString keyFor(SignalId id)
{
    switch (id) {
    case SignalId::Speed:          return QStringLiteral("speed");
    case SignalId::Rpm:            return QStringLiteral("rpm");
    case SignalId::CoolantTemp:    return QStringLiteral("coolant");
    case SignalId::IntakePressure: return QStringLiteral("intakePressure");
    case SignalId::IntakeAirTemp:  return QStringLiteral("intakeAirTemp");
    case SignalId::FuelLevel:      return QStringLiteral("fuel");
    case SignalId::Gear:           return QStringLiteral("gear");
    case SignalId::Headlight:      return QStringLiteral("headlight");
    case SignalId::TurnLeft:       return QStringLiteral("turnLeft");
    case SignalId::TurnRight:      return QStringLiteral("turnRight");
    case SignalId::HighBeam:       return QStringLiteral("highBeam");
    case SignalId::CheckEngine:    return QStringLiteral("checkEngine");
    case SignalId::OilPressure:    return QStringLiteral("oilPressure");
    case SignalId::BatteryVoltage: return QStringLiteral("batteryVoltage");
    case SignalId::Abs:            return QStringLiteral("abs");
    case SignalId::Traction:       return QStringLiteral("traction");
    case SignalId::ParkingBrake:   return QStringLiteral("parkingBrake");
    case SignalId::Seatbelt:       return QStringLiteral("seatbelt");
    case SignalId::Door:           return QStringLiteral("door");
    case SignalId::TirePressure:   return QStringLiteral("tirePressure");
    case SignalId::PitLimiter:     return QStringLiteral("pitLimiter");
    case SignalId::Count:          break;
    }
    return {};
}

inline int idForKey(const QString &key)
{
    for (int i = 0; i < static_cast<int>(SignalId::Count); ++i)
        if (keyFor(static_cast<SignalId>(i)) == key)
            return i;
    return -1;
}

} // namespace Vehicle
