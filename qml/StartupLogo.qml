import QtQuick
import AnalogCluster

// 起動ロゴ (実在ブランドは使用しない)
Item {
    id: root
    opacity: Cluster.startup.logoOpacity
    visible: opacity > 0.001

    Rectangle {
        anchors.fill: parent
        color: "black"
    }

    Column {
        anchors.centerIn: parent
        spacing: 18

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: "ANALOG CLUSTER"
            color: Cluster.dayNight.scaleColor
            font.family: Style.gaugeFont
            font.pixelSize: 64
            font.weight: Font.DemiBold
            font.letterSpacing: 14
        }
        Rectangle {
            anchors.horizontalCenter: parent.horizontalCenter
            width: 520
            height: 2
            color: Cluster.dayNight.needleColor
        }
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: "ELECTRONIC INSTRUMENTATION"
            color: Cluster.dayNight.legendColor
            font.family: Style.gaugeFont
            font.pixelSize: 22
            font.letterSpacing: 8
        }
    }
}
