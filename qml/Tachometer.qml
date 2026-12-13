import QtQuick
import AnalogCluster

// タコメーター: 中央に大きくギア、その下に回転数。下部の空き (目盛りのない 120°) にエンジン系の警告灯。
Gauge {
    id: root

    readonly property ShiftAssist shift: Cluster.shiftAssist
    readonly property AdaptiveWarning warn: Cluster.warnings
    readonly property VehicleData vehicle: Cluster.vehicle

    source: vehicle.rpm
    legend: "×1000 r/min"
    legendY: 0.46
    riseFrequency: 18
    fallFrequency: 12
    showPeak: Cluster.peakHold.showMarkers
    peakValue: Cluster.peakHold.hasRpm ? Cluster.peakHold.maxRpm : NaN

    // Shift Assist: 値の帯の先端色で知らせる (白 → アンバー → 赤)
    fillEndColor: shift.stage >= 2 ? Cluster.dayNight.redColor
                : shift.stage === 1 ? Cluster.dayNight.amberColor
                : Qt.rgba(1, 1, 1, 0.55)

    spec: GaugeSpec {
        minValue: 0
        maxValue: 10000
        majorStep: 1000
        minorDivisions: 5
        labelScale: 0.001
        redFrom: root.shift.redlineRpm
        redTo: 10000
    }

    // 過回転: レッドゾーンの帯そのものを点滅させる
    WarningRenderer {
        id: overRevArc
        property bool phase: true
        anchors.fill: parent
        mode: WarningRenderer.Arc
        spec: root.spec
        fromValue: root.shift.redlineRpm
        toValue: 10000
        radiusRatio: root.trackRadius + 0.012
        thicknessRatio: root.trackWidth + 0.02
        color: Cluster.dayNight.redColor
        active: root.shift.overRev && phase && !root.sweeping
        Timer {
            running: root.shift.overRev
            interval: 120
            repeat: true
            onTriggered: overRevArc.phase = !overRevArc.phase
            onRunningChanged: overRevArc.phase = true
        }
    }

    // ---- シフトインジケーター ----
    TelltaleIcon {
        anchors.horizontalCenter: parent.horizontalCenter
        y: root.height / 2 - root.r * 0.50
        height: root.r * 0.13
        icon: Icons.shiftUp
        visible: root.shift.enabled
        active: root.shift.stage >= 2
        blink: root.shift.stage >= 3
        blinkInterval: 120
        color: root.shift.stage >= 3 ? Cluster.dayNight.redColor : Cluster.dayNight.amberColor
    }

    // ---- ギア ----
    Text {
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.verticalCenter: parent.verticalCenter
        anchors.verticalCenterOffset: -root.r * 0.06
        text: root.sweeping ? "" : root.vehicle.gearText
        color: root.vehicle.gearPosition.valid ? Cluster.dayNight.displayColor : Cluster.dayNight.subtleColor
        opacity: Cluster.brightness.displayOpacity
        font.family: Style.numberFont
        font.pixelSize: root.r * 0.48
        font.weight: Font.Light
    }

    // ---- 回転数 ----
    DigitalReadout {
        width: root.width * 0.5
        height: root.r * 0.12
        x: (root.width - width) / 2
        y: root.height / 2 + root.r * 0.22
        source: root.vehicle.rpm
        roundTo: 50
        grouping: true
        unit: "rpm"
        pixelSize: root.r * 0.11
        weight: Font.Normal
        forceInvalid: root.sweeping
    }
    Text {
        anchors.horizontalCenter: parent.horizontalCenter
        y: root.height / 2 + root.r * 0.36
        visible: root.statusText.length > 0
        text: root.statusText
        color: Cluster.dayNight.amberColor
        font.family: Style.gaugeFont
        font.pixelSize: root.r * 0.05
        font.weight: Font.DemiBold
        font.letterSpacing: 2
    }

    // ---- エンジン系の警告灯 (下部の空き) ----
    Grid {
        anchors.horizontalCenter: parent.horizontalCenter
        y: root.height / 2 + root.r * 0.55
        columns: 4
        columnSpacing: root.r * 0.06
        rowSpacing: root.r * 0.04
        readonly property real s: root.r * 0.105

        TelltaleIcon {
            height: parent.s; icon: Icons.checkEngine
            source: root.vehicle.signalByKey("checkEngine")
            active: root.warn.checkEngineLevel > 0
            color: Cluster.dayNight.amberColor
        }
        TelltaleIcon {
            height: parent.s; icon: Icons.oilPressure
            source: root.vehicle.signalByKey("oilPressure")
            active: root.warn.oilPressureLevel > 0
            color: Cluster.dayNight.redColor
        }
        TelltaleIcon {
            height: parent.s; icon: Icons.battery
            source: root.vehicle.signalByKey("batteryVoltage")
            active: root.warn.chargeLevel > 0
            color: root.warn.chargeLevel >= 2 ? Cluster.dayNight.redColor : Cluster.dayNight.amberColor
        }
        TelltaleIcon {
            height: parent.s; icon: Icons.coolant
            source: root.vehicle.coolantTemperature
            active: root.warn.coolantLevel > 0
            blink: root.warn.coolantLevel >= 2
            color: root.warn.coolantLevel >= 2 ? Cluster.dayNight.redColor : Cluster.dayNight.amberColor
        }
        TelltaleIcon {
            height: parent.s; icon: Icons.traction
            source: root.vehicle.signalByKey("traction")
            active: root.vehicle.signalByKey("traction").valid && root.vehicle.signalByKey("traction").value > 0.5
            blink: true
            blinkInterval: 250
            color: Cluster.dayNight.amberColor
        }
        TelltaleIcon {
            height: parent.s; icon: Icons.boost
            source: root.vehicle.intakePressure
            active: root.warn.boostLevel > 0
            blink: root.warn.boostLevel >= 2
            color: root.warn.boostLevel >= 2 ? Cluster.dayNight.redColor : Cluster.dayNight.amberColor
        }
        TelltaleIcon {
            height: parent.s; icon: Icons.intakeAirTemp
            source: root.vehicle.intakeAirTemperature
            active: root.warn.intakeTempLevel > 0
            color: root.warn.intakeTempLevel >= 2 ? Cluster.dayNight.redColor : Cluster.dayNight.amberColor
        }
    }
}
