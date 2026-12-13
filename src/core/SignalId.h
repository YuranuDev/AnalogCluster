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
    Headlight,       // 0/1 (車両ライト信号)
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
