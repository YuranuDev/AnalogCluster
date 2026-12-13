import QtQuick
import QtQuick.Controls.Basic
import AnalogCluster

OverlayPanel {
    id: root
    title: "SENSOR DIAGNOSTICS"
    subtitle: "センサー診断"

    onVisibleChanged: Cluster.diagnostics.active = visible

    readonly property var columns: [
        { title: "信号",       width: 220 },
        { title: "状態",       width: 170 },
        { title: "区分",       width: 170 },
        { title: "最終値",     width: 170 },
        { title: "経過",       width: 130 },
        { title: "更新レート", width: 130 },
        { title: "最終受信",   width: 170 },
        { title: "受信数",     width: 120 },
        { title: "異常回数",   width: 110 },
        { title: "詳細",       width: 380 }
    ]

    function statusColor(status) {
        switch (status) {
        case VehicleSignal.Ok:          return "#9fd08a"
        case VehicleSignal.NoData:
        case VehicleSignal.Unsupported: return "#9a958c"
        case VehicleSignal.SensorFault:
        case VehicleSignal.OutOfRange:  return "#ff5a3c"
        default:                        return "#ffa234"
        }
    }

    Column {
        anchors.fill: parent
        spacing: 14

        Text {
            text: "データソース: " + Cluster.sourceName
                  + "    通信路: " + (Cluster.vehicle.linkUp ? "接続" : "切断")
                  + "    正常 " + Cluster.diagnostics.okCount + " / 異常・未受信 " + Cluster.diagnostics.faultCount
                  + (Cluster.simulation ? "    異常注入: " + Cluster.injectionState : "")
            color: Cluster.vehicle.linkUp ? "#d8d3c8" : "#ff5a3c"
            font.family: Style.uiFont
            font.pixelSize: 20
        }
        Text {
            text: "状態: " + (Cluster.vehicle.sourceState || "—")
                  + "    車両: " + (Cluster.vehicle.vehicleName || "—")
                  + "    送信元: " + (Cluster.vehicle.sourcePeer || "—")
                  + (Cluster.vehicle.sourceError ? "    エラー: " + Cluster.vehicle.sourceError : "")
            color: Cluster.vehicle.sourceError ? "#ff5a3c" : "#b8b3a8"
            font.family: Style.uiFont
            font.pixelSize: 18
        }

        // 見出し
        Row {
            Repeater {
                model: root.columns
                Text {
                    required property var modelData
                    width: modelData.width
                    text: modelData.title
                    color: "#8a857c"
                    font.family: Style.uiFont
                    font.pixelSize: 18
                }
            }
        }
        Rectangle { width: parent.width; height: 1; color: "#2a2a2c" }

        ListView {
            width: parent.width
            height: 10 * 40
            clip: true          // 信号数が多いのでスクロール
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: ScrollBar { policy: ScrollBar.AlwaysOn }
            model: Cluster.diagnostics
            delegate: Row {
                id: row
                required property string name
                required property string unit
                required property int status
                required property string statusText
                required property string category
                required property string valueText
                required property string ageText
                required property string rateText
                required property string lastUpdate
                required property int updateCount
                required property int faultCount
                required property string reason

                height: 40
                readonly property var cells: [
                    name, statusText, category, valueText + (unit.length ? " " + unit : ""),
                    ageText, rateText, lastUpdate, updateCount, faultCount, reason
                ]
                Repeater {
                    model: row.cells.length
                    Text {
                        required property int index
                        width: root.columns[index].width
                        height: 40
                        verticalAlignment: Text.AlignVCenter
                        elide: Text.ElideRight
                        text: row.cells[index]
                        color: (index === 1 || index === 2) ? root.statusColor(row.status) : "#e6e1d6"
                        font.family: index === 3 || index === 4 || index === 5 ? Style.digitFont : Style.uiFont
                        font.pixelSize: index === 3 || index === 4 || index === 5 ? 18 : 20
                    }
                }
            }
        }

        Rectangle { width: parent.width; height: 1; color: "#2a2a2c" }

        Text {
            visible: Cluster.simulation
            text: "異常注入 (シミュレーション)"
            color: "#8a857c"
            font.family: Style.uiFont
            font.pixelSize: 18
        }
        Flow {
            visible: Cluster.simulation
            width: parent.width
            spacing: 10
            Button { text: "通信断 [F5]";            onClicked: Cluster.simToggleLinkLoss() }
            Button { text: "水温センサー断線 [F6]";  onClicked: Cluster.simToggleSensorFault("coolant") }
            Button { text: "吸気圧 異常値 [F7]";     onClicked: Cluster.simToggleImplausible("intakePressure") }
            Button { text: "車速 途絶 [F8]";         onClicked: Cluster.simToggleDropout("speed") }
            Button { text: "回転数 途絶";            onClicked: Cluster.simToggleDropout("rpm") }
            Button { text: "吸気温センサー断線";     onClicked: Cluster.simToggleSensorFault("intakeAirTemp") }
            Button { text: "オーバーヒート [F9]";    onClicked: Cluster.simSetScenario(1) }
            Button { text: "オーバーブースト [F10]"; onClicked: Cluster.simSetScenario(2) }
            Button { text: "油圧警告";               onClicked: Cluster.simToggleLamp("oilPressure") }
            Button { text: "エンジン警告";           onClicked: Cluster.simToggleLamp("checkEngine") }
            Button { text: "充電警告 (低電圧)";      onClicked: Cluster.simToggleLamp("batteryVoltage") }
            Button { text: "ABS";                    onClicked: Cluster.simToggleLamp("abs") }
            Button { text: "タイヤ空気圧";           onClicked: Cluster.simToggleLamp("tirePressure") }
            Button { text: "ハザード";               onClicked: { Cluster.simToggleLamp("turnLeft"); Cluster.simToggleLamp("turnRight") } }
            Button { text: "すべて解除 [F12]";       onClicked: Cluster.simClearInjections() }
        }
    }
}
