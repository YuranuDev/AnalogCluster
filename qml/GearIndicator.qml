import QtQuick
import AnalogCluster

// ギアポジション表示窓
Item {
    id: root
    readonly property VehicleSignal gear: Cluster.vehicle.gearPosition
    readonly property bool sweeping: Cluster.startup.active

    Rectangle {
        anchors.fill: parent
        radius: 8
        color: Style.panelColor
        border.color: Style.panelBorder
        border.width: 2
    }

    Text {
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.top: parent.top
        anchors.topMargin: parent.height * 0.06
        text: "GEAR"
        color: Cluster.dayNight.legendColor
        opacity: Cluster.brightness.dialOpacity
        font.family: Style.gaugeFont
        font.pixelSize: parent.height * 0.12
        font.letterSpacing: 2
    }

    Text {
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.verticalCenter: parent.verticalCenter
        anchors.verticalCenterOffset: parent.height * 0.08
        text: root.sweeping ? "" : Cluster.vehicle.gearText
        color: root.gear.valid ? Cluster.dayNight.displayColor : Cluster.dayNight.amberColor
        opacity: Cluster.brightness.displayOpacity
        font.family: Style.gaugeFont
        font.pixelSize: parent.height * 0.62
        font.weight: Font.DemiBold
    }
}
