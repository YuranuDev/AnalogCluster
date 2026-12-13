import QtQuick
import AnalogCluster

// 画面上部中央: ウインカー (左右) とヘッドライト / ハイビーム表示灯。
// ウインカーは左右で点滅の位相をそろえる (ハザード時も同時に点滅)。
Item {
    id: root

    readonly property VehicleData vehicle: Cluster.vehicle
    readonly property VehicleSignal leftSignal: vehicle.signalByKey("turnLeft")
    readonly property VehicleSignal rightSignal: vehicle.signalByKey("turnRight")
    readonly property bool leftOn: leftSignal.valid && leftSignal.value > 0.5
    readonly property bool rightOn: rightSignal.valid && rightSignal.value > 0.5
    property bool phase: true
    property real iconSize: 44

    Timer {
        running: root.leftOn || root.rightOn
        interval: 350              // 約 85 回/分 (保安基準の 60～120 回/分)
        repeat: true
        onTriggered: root.phase = !root.phase
        onRunningChanged: root.phase = true
    }

    TelltaleIcon {
        anchors.left: parent.left
        anchors.verticalCenter: parent.verticalCenter
        height: root.iconSize
        icon: Icons.turnLeft
        source: root.leftSignal
        active: root.leftOn && root.phase
        color: Cluster.dayNight.greenColor
    }

    Row {
        anchors.centerIn: parent
        spacing: root.iconSize * 0.6
        TelltaleIcon {
            height: root.iconSize * 0.85
            icon: Icons.lowBeam
            source: root.vehicle.headlight
            active: root.vehicle.headlight.valid && root.vehicle.headlight.value > 0.5
            color: Cluster.dayNight.greenColor
        }
        TelltaleIcon {
            height: root.iconSize * 0.85
            icon: Icons.highBeam
            source: root.vehicle.signalByKey("highBeam")
            active: source.valid && source.value > 0.5
            color: Cluster.dayNight.blueColor
        }
    }

    TelltaleIcon {
        anchors.right: parent.right
        anchors.verticalCenter: parent.verticalCenter
        height: root.iconSize
        icon: Icons.turnRight
        source: root.rightSignal
        active: root.rightOn && root.phase
        color: Cluster.dayNight.greenColor
    }
}
