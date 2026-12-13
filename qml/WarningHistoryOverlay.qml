import QtQuick
import QtQuick.Controls.Basic
import AnalogCluster

OverlayPanel {
    id: root
    title: "WARNING MEMORY"
    subtitle: "警告履歴  (発生中 " + Cluster.warningMemory.activeCount + " 件 / 記録 " + Cluster.warningMemory.totalCount + " 件)"

    readonly property var widths: [130, 120, 120, 820, 230, 230, 110, 80]

    Column {
        anchors.fill: parent
        spacing: 12

        Row {
            Repeater {
                model: ["状態", "重大度", "区分", "内容", "発生", "解除", "継続", "回数"]
                Text {
                    required property var modelData
                    required property int index
                    width: root.widths[index]
                    text: modelData
                    color: "#8a857c"
                    font.family: Style.uiFont
                    font.pixelSize: 18
                }
            }
        }
        Rectangle { width: parent.width; height: 1; color: "#2a2a2c" }

        ListView {
            id: list
            width: parent.width
            height: parent.height - 140
            clip: true
            model: Cluster.warningMemory
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: ScrollBar {}

            delegate: Rectangle {
                id: row
                required property bool active
                required property int severity
                required property string category
                required property string message
                required property string started
                required property string ended
                required property string duration
                required property int occurrences

                width: list.width
                height: 44
                // 現在発生中の警告は背景色で区別
                color: active ? (severity >= 2 ? "#3a120c" : "#33220a") : "transparent"

                readonly property color fg: active ? (severity >= 2 ? "#ff6a4c" : "#ffb04a") : "#a8a398"
                readonly property var cells: [
                    active ? "● 発生中" : "履歴",
                    severity >= 2 ? "警告" : (severity >= 1 ? "注意" : "情報"),
                    category, message, started, ended, duration, "×" + occurrences
                ]
                Row {
                    anchors.verticalCenter: parent.verticalCenter
                    Repeater {
                        model: row.cells.length
                        Text {
                            required property int index
                            width: root.widths[index]
                            elide: Text.ElideRight
                            text: row.cells[index]
                            color: row.fg
                            font.family: Style.uiFont
                            font.pixelSize: 19
                        }
                    }
                }
            }

            Text {
                anchors.centerIn: parent
                visible: list.count === 0
                text: "記録された警告はありません"
                color: "#77736b"
                font.family: Style.uiFont
                font.pixelSize: 22
            }
        }

        Row {
            spacing: 12
            Button { text: "解除済みの履歴を消去"; onClicked: Cluster.warningMemory.clearHistory() }
        }
    }
}
