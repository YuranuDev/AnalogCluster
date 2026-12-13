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
            font.pixelSize: 56
            font.weight: Font.Light
            font.letterSpacing: 18
        }
        Rectangle {
            anchors.horizontalCenter: parent.horizontalCenter
            width: 120
            height: 2
            radius: 1
            color: Cluster.dayNight.accentColor
        }
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: "DIGITAL INSTRUMENT CLUSTER"
            color: Cluster.dayNight.legendColor
            font.family: Style.gaugeFont
            font.pixelSize: 16
            font.letterSpacing: 10
        }
    }
}
