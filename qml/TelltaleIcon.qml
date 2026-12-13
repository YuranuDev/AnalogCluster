import QtQuick
import QtQuick.Shapes
import AnalogCluster

// アイコン式の警告灯・表示灯 (Material Design Icons)。
//  - 点灯時: 規定色 (赤=危険 / アンバー=注意 / 緑・青=作動表示)
//  - 消灯時: 位置がわかる程度にうっすら
//  - データソースが提供しない灯: さらに薄く (存在だけ示す)
//  - 起動演出中は実車のバルブチェックと同じく全灯点灯
Item {
    id: root

    property string icon                       // Icons.xxx (24x24 の SVG パス)
    property color color: Cluster.dayNight.amberColor
    property bool active: false
    property bool blink: false
    property int blinkInterval: 400
    property VehicleSignal source              // 任意: 非対応判定に使う
    property string label                      // 任意: アイコンの右に小さく出す文字

    readonly property bool supported: !source || source.status !== VehicleSignal.Unsupported
    readonly property bool bulbCheck: Cluster.startup.active
    property bool phase: true
    readonly property bool lit: bulbCheck || (active && (!blink || phase))

    implicitHeight: 40
    height: implicitHeight
    width: height + (label.length > 0 ? labelText.implicitWidth + height * 0.2 : 0)

    Timer {
        running: root.active && root.blink && !root.bulbCheck
        interval: root.blinkInterval
        repeat: true
        onTriggered: root.phase = !root.phase
        onRunningChanged: root.phase = true
    }

    Item {
        id: iconBox
        width: root.height
        height: root.height
        opacity: root.lit ? Cluster.brightness.lampOpacity : (root.supported ? 0.55 : 0.22)

        Shape {
            width: 24
            height: 24
            scale: iconBox.width / 24
            transformOrigin: Item.TopLeft
            antialiasing: true
            ShapePath {
                strokeWidth: -1
                strokeColor: "transparent"
                fillColor: root.lit ? root.color : Cluster.dayNight.trackColor
                fillRule: ShapePath.WindingFill
                PathSvg { path: root.icon }
            }
        }
    }

    Text {
        id: labelText
        visible: root.label.length > 0
        anchors.left: iconBox.right
        anchors.leftMargin: root.height * 0.2
        anchors.verticalCenter: parent.verticalCenter
        text: root.label
        color: root.lit ? root.color : Cluster.dayNight.subtleColor
        font.family: Style.gaugeFont
        font.pixelSize: root.height * 0.42
        font.weight: Font.DemiBold
        font.letterSpacing: 1
        opacity: iconBox.opacity
    }
}
