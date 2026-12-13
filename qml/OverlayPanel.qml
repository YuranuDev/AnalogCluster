import QtQuick
import AnalogCluster

// 整備・設定用オーバーレイの共通枠 (メーター表示の上に重ねる)
Rectangle {
    id: root

    property string title
    property string subtitle
    default property alias content: body.data

    color: "#ea000000"
    visible: false

    signal closeRequested()

    // 下のメーターへの入力を遮断
    MouseArea { anchors.fill: parent; acceptedButtons: Qt.AllButtons; onWheel: (w) => w.accepted = true }

    Rectangle {
        id: frame
        anchors.fill: parent
        anchors.margins: 60
        color: "#0b0b0c"
        border.color: "#2a2a2c"
        border.width: 2
        radius: 10

        Text {
            id: titleText
            x: 30; y: 22
            text: root.title
            color: "#f2eee6"
            font.family: Style.uiFont
            font.pixelSize: 32
            font.weight: Font.DemiBold
        }
        Text {
            anchors.left: titleText.right
            anchors.leftMargin: 24
            anchors.baseline: titleText.baseline
            text: root.subtitle
            color: "#9a958c"
            font.family: Style.uiFont
            font.pixelSize: 18
        }
        Text {
            anchors.right: parent.right
            anchors.rightMargin: 30
            anchors.baseline: titleText.baseline
            text: "Esc で閉じる"
            color: "#77736b"
            font.family: Style.uiFont
            font.pixelSize: 16
            MouseArea { anchors.fill: parent; onClicked: root.closeRequested() }
        }

        Item {
            id: body
            anchors.fill: parent
            anchors.topMargin: 80
            anchors.leftMargin: 30
            anchors.rightMargin: 30
            anchors.bottomMargin: 24
        }
    }
}
