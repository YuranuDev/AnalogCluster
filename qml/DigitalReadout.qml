import QtQuick
import AnalogCluster

// 文字盤に埋め込まれた液晶窓。
// 表示は一定周期でサンプリングし、50Hz で数字がちらついて読めなくなるのを防ぐ。
// 信号が無効なときは必ず "----" を表示する (古い値を残さない)。
Item {
    id: root

    property VehicleSignal source
    property real scaleFactor: 1.0
    property int decimals: 0
    property real roundTo: 1
    property int digits: 4
    property string unit
    property int refreshInterval: 100
    property bool forceInvalid: false

    property string text: "-".repeat(digits)
    readonly property bool valid: !forceInvalid && !!source && source.valid

    function refresh() {
        if (!root.valid) {
            root.text = "-".repeat(root.digits)
            return
        }
        let v = root.source.value * root.scaleFactor
        if (root.roundTo > 0)
            v = Math.round(v / root.roundTo) * root.roundTo
        root.text = v.toFixed(root.decimals)
    }

    Timer {
        interval: root.refreshInterval
        running: root.visible
        repeat: true
        triggeredOnStart: true
        onTriggered: root.refresh()
    }
    onValidChanged: refresh()

    // 窓枠 (文字盤より一段奥に見えるよう上辺に影)
    Rectangle {
        anchors.fill: parent
        radius: height * 0.12
        color: Style.panelColor
        border.color: Style.panelBorder
        border.width: Math.max(1, height * 0.04)
        Rectangle {
            anchors { left: parent.left; right: parent.right; top: parent.top; margins: parent.border.width }
            height: parent.height * 0.25
            radius: parent.radius
            gradient: Gradient {
                GradientStop { position: 0.0; color: "#c0000000" }
                GradientStop { position: 1.0; color: "#00000000" }
            }
        }
    }

    Item {
        id: content
        anchors.fill: parent
        anchors.leftMargin: parent.height * 0.25
        anchors.rightMargin: parent.height * 0.25
        opacity: Cluster.brightness.displayOpacity

        Text {
            id: unitText
            anchors.right: parent.right
            anchors.baseline: valueText.baseline
            text: root.unit
            visible: root.unit.length > 0
            color: Cluster.dayNight.legendColor
            font.family: Style.gaugeFont
            font.pixelSize: root.height * 0.30
        }

        // 7セグ書体のときは消灯セグメントをうっすら見せる
        Text {
            anchors.right: valueText.right
            anchors.verticalCenter: parent.verticalCenter
            visible: Style.hasSegmentFont
            text: "8".repeat(root.digits)
            color: Cluster.dayNight.displayColor
            opacity: 0.07
            font: valueText.font
        }

        Text {
            id: valueText
            anchors.right: unitText.visible ? unitText.left : parent.right
            anchors.rightMargin: unitText.visible ? root.height * 0.12 : 0
            anchors.verticalCenter: parent.verticalCenter
            text: root.text
            color: root.valid ? Cluster.dayNight.displayColor : Cluster.dayNight.amberColor
            font.family: Style.digitFont
            font.pixelSize: root.height * 0.62
            font.letterSpacing: Style.hasSegmentFont ? 0 : -1
        }
    }
}
