import QtQuick
import AnalogCluster

Gauge {
    id: root

    readonly property ShiftAssist shift: Cluster.shiftAssist

    source: Cluster.vehicle.rpm
    legend: "×1000r/min"
    legendY: -0.36
    riseFrequency: 18
    fallFrequency: 12
    showPeak: Cluster.peakHold.showMarkers
    peakValue: Cluster.peakHold.hasRpm ? Cluster.peakHold.maxRpm : NaN

    spec: GaugeSpec {
        minValue: 0
        maxValue: 10000
        majorStep: 1000
        minorDivisions: 5
        labelScale: 0.001
        redFrom: root.shift.redlineRpm
        redTo: 10000
    }

    // Shift Assist: 目標回転の手前から文字盤の帯を点灯
    WarningRenderer {
        anchors.fill: parent
        mode: WarningRenderer.Arc
        spec: root.spec
        fromValue: root.shift.targetRpm - root.shift.approachRpm
        toValue: root.shift.targetRpm
        radiusRatio: 0.50
        thicknessRatio: 0.022
        color: root.shift.stage >= 2 ? Cluster.dayNight.redColor : Cluster.dayNight.amberColor
        active: root.shift.stage >= 1 && !root.sweeping
        opacity: Cluster.brightness.lampOpacity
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
        radiusRatio: 0.845
        thicknessRatio: 0.032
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

    // SHIFT ランプ
    Telltale {
        width: root.width * 0.20
        height: root.height * 0.055
        x: (root.width - width) / 2
        y: root.height * 0.385
        text: "SHIFT"
        visible: root.shift.enabled
        // 接近 (stage 1) は文字盤の帯だけ、シフト時点でランプ点灯、レッドゾーンで赤点滅
        level: root.sweeping ? 0 : (root.shift.stage >= 3 ? 2 : (root.shift.stage >= 2 ? 1 : 0))
    }

    DigitalReadout {
        width: root.width * 0.34
        height: root.height * 0.085
        x: (root.width - width) / 2
        y: root.height * 0.69
        source: Cluster.vehicle.rpm
        roundTo: 50
        digits: 5
        unit: "r/min"
        forceInvalid: root.sweeping
    }
}
