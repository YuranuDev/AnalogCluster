import QtQuick
import AnalogCluster

// 数値表示 (枠なし)。
// 表示は一定周期でサンプリングし、50Hz で数字がちらついて読めなくなるのを防ぐ。
// 信号が無効なときは必ず "--" を表示する (古い値を残さない)。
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
    property bool grouping: false             // 3桁区切り (回転数など)
    property real pixelSize: height * 0.8
    property real unitPixelSize: Math.max(13, pixelSize * 0.34)
    property int weight: Font.Light
    property color color: Cluster.dayNight.displayColor
    property int alignment: Qt.AlignHCenter   // AlignHCenter / AlignLeft / AlignRight
    property string placeholder: "--"

    property string text: placeholder
    readonly property bool valid: !forceInvalid && !!source && source.valid

    function format(v) {
        let s = v.toFixed(root.decimals)
        if (root.grouping) {
            // 3桁区切り (正規表現の先読みは使わず手で入れる)
            const parts = s.split(".")
            const neg = parts[0].startsWith("-")
            let digits = neg ? parts[0].substring(1) : parts[0]
            let out = ""
            while (digits.length > 3) {
                out = "," + digits.substring(digits.length - 3) + out
                digits = digits.substring(0, digits.length - 3)
            }
            parts[0] = (neg ? "-" : "") + digits + out
            s = parts.join(".")
        }
        return s
    }

    function refresh() {
        if (!root.valid) {
            root.text = root.placeholder
            return
        }
        let v = root.source.value * root.scaleFactor
        if (root.roundTo > 0)
            v = Math.round(v / root.roundTo) * root.roundTo
        root.text = format(v)
    }

    Timer {
        interval: root.refreshInterval
        running: root.visible
        repeat: true
        triggeredOnStart: true
        onTriggered: root.refresh()
    }
    onValidChanged: refresh()

    Row {
        id: row
        spacing: root.unitPixelSize * 0.35
        opacity: Cluster.brightness.displayOpacity
        anchors.verticalCenter: parent.verticalCenter
        x: root.alignment === Qt.AlignLeft ? 0
         : root.alignment === Qt.AlignRight ? root.width - width
         : (root.width - width) / 2

        Text {
            id: valueText
            text: root.text
            color: root.valid ? root.color : Cluster.dayNight.subtleColor
            font.family: Style.numberFont
            font.pixelSize: root.pixelSize
            font.weight: root.weight
        }
        Text {
            anchors.baseline: valueText.baseline
            visible: root.unit.length > 0
            text: root.unit
            color: Cluster.dayNight.legendColor
            font.family: Style.gaugeFont
            font.pixelSize: root.unitPixelSize
            font.weight: Font.Medium
        }
    }
}
