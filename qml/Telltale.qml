import QtQuick
import AnalogCluster

// 警告灯。level 0: 消灯 / 1: 注意 (アンバー点灯) / 2: 警告 (赤点滅)
WarningRenderer {
    id: lamp

    property int level: 0
    property bool blinkPhase: true

    mode: WarningRenderer.Lamp
    fontFamily: Style.gaugeFont
    color: level >= 2 ? Cluster.dayNight.redColor : Cluster.dayNight.amberColor
    active: level > 0 && (level < 2 || blinkPhase)
    opacity: Cluster.brightness.lampOpacity

    Timer {
        running: lamp.level >= 2
        interval: 400
        repeat: true
        onTriggered: lamp.blinkPhase = !lamp.blinkPhase
        onRunningChanged: lamp.blinkPhase = true
    }
}
