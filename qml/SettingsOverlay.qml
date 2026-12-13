import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import AnalogCluster

OverlayPanel {
    id: root
    title: "SETTINGS"
    subtitle: "表示設定"

    component Label2: Text {
        color: "#d8d3c8"
        font.family: Style.uiFont
        font.pixelSize: 20
        Layout.preferredWidth: 300
    }
    component ValueText: Text {
        color: "#f2eee6"
        font.family: Style.digitFont
        font.pixelSize: 20
        Layout.preferredWidth: 130
        horizontalAlignment: Text.AlignRight
    }
    component SectionTitle: Text {
        color: "#8a857c"
        font.family: Style.uiFont
        font.pixelSize: 18
        Layout.columnSpan: 3
        Layout.topMargin: 10
    }

    component SourceButton: Button {
        required property int type
        checkable: true
        checked: Cluster.sourceType === type
        Layout.preferredWidth: 220
        onClicked: Cluster.switchSource(type)
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 18

    // ---- データソース ----
    ColumnLayout {
        Layout.fillWidth: true
        spacing: 10

        RowLayout {
            spacing: 16
            Label2 { text: "データソース" }
            SourceButton { type: Cluster.Simulation; text: "シミュレーション" }
            SourceButton { type: Cluster.Network; text: "ネットワーク (ブリッジ)" }
            SourceButton { type: Cluster.AcUdp; text: "AC 直結 (UDP)" }
            Text {
                Layout.leftMargin: 16
                text: (Cluster.vehicle.linkUp ? "● 受信中" : "○ 待機中")
                      + (Cluster.vehicle.vehicleName ? "  " + Cluster.vehicle.vehicleName : "")
                      + (Cluster.vehicle.sourceError ? "  " + Cluster.vehicle.sourceError : "")
                color: Cluster.vehicle.sourceError ? "#ff5a3c" : (Cluster.vehicle.linkUp ? "#9fd08a" : "#9a958c")
                font.family: Style.uiFont
                font.pixelSize: 18
            }
        }

        RowLayout {
            spacing: 16
            Label2 { text: "" }
            Text { text: "受信ポート"; color: "#b8b3a8"; font.family: Style.uiFont; font.pixelSize: 18 }
            TextField {
                id: netPortField
                Layout.preferredWidth: 110
                text: Cluster.networkPort
                validator: IntValidator { bottom: 1; top: 65535 }
                onEditingFinished: Cluster.networkPort = parseInt(text)
            }
            Text { Layout.leftMargin: 24; text: "AC のPC"; color: "#b8b3a8"; font.family: Style.uiFont; font.pixelSize: 18 }
            TextField {
                Layout.preferredWidth: 220
                placeholderText: "192.168.1.20"
                text: Cluster.acHost
                onEditingFinished: Cluster.acHost = text
            }
            Text { text: ":"; color: "#b8b3a8"; font.pixelSize: 18 }
            TextField {
                Layout.preferredWidth: 90
                text: Cluster.acPort
                validator: IntValidator { bottom: 1; top: 65535 }
                onEditingFinished: Cluster.acPort = parseInt(text)
            }
            Button {
                Layout.leftMargin: 24
                text: "接続し直す"
                onClicked: Cluster.switchSource(Cluster.sourceType)
            }
        }
    }

    Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: "#2a2a2c" }

    RowLayout {
        Layout.fillWidth: true
        Layout.fillHeight: true
        spacing: 60

        // ---- 左列: 照明 ----
        GridLayout {
            Layout.alignment: Qt.AlignTop
            columns: 3
            columnSpacing: 16
            rowSpacing: 10

            SectionTitle { text: "照明 (Day / Night)" }

            Label2 { text: "昼夜モード" }
            Button {
                text: Cluster.dayNight.modeText + (Cluster.dayNight.night ? "  (夜間)" : "  (昼間)")
                Layout.preferredWidth: 320
                onClicked: Cluster.dayNight.cycleMode()
            }
            Item { Layout.preferredWidth: 130 }

            Label2 { text: "ライト信号 (シミュレーション)" ; visible: Cluster.simulation }
            Button {
                visible: Cluster.simulation
                text: Cluster.dayNight.headlightOn ? "ON" : "OFF"
                Layout.preferredWidth: 320
                onClicked: Cluster.simToggleHeadlight()
            }
            Item { Layout.preferredWidth: 130; visible: Cluster.simulation }

            Label2 { text: "昼間の明るさ" }
            Slider { from: 0.05; to: 1; value: Cluster.brightness.dayLevel; Layout.preferredWidth: 320
                     onMoved: Cluster.brightness.dayLevel = value }
            ValueText { text: Math.round(Cluster.brightness.dayLevel * 100) + "%" }

            Label2 { text: "夜間の明るさ" }
            Slider { from: 0.05; to: 1; value: Cluster.brightness.nightLevel; Layout.preferredWidth: 320
                     onMoved: Cluster.brightness.nightLevel = value }
            ValueText { text: Math.round(Cluster.brightness.nightLevel * 100) + "%" }

            SectionTitle { text: "個別調光" }

            Label2 { text: "文字盤 (照明・印刷)" }
            Slider { from: 0.05; to: 1; value: Cluster.brightness.dialTrim; Layout.preferredWidth: 320
                     onMoved: Cluster.brightness.dialTrim = value }
            ValueText { text: Math.round(Cluster.brightness.dialTrim * 100) + "%" }

            Label2 { text: "目盛り・数字" }
            Slider { from: 0.05; to: 1; value: Cluster.brightness.scaleTrim; Layout.preferredWidth: 320
                     onMoved: Cluster.brightness.scaleTrim = value }
            ValueText { text: Math.round(Cluster.brightness.scaleTrim * 100) + "%" }

            Label2 { text: "針" }
            Slider { from: 0.05; to: 1; value: Cluster.brightness.needleTrim; Layout.preferredWidth: 320
                     onMoved: Cluster.brightness.needleTrim = value }
            ValueText { text: Math.round(Cluster.brightness.needleTrim * 100) + "%" }

            Label2 { text: "警告灯" }
            Slider { from: 0.05; to: 1; value: Cluster.brightness.lampTrim; Layout.preferredWidth: 320
                     onMoved: Cluster.brightness.lampTrim = value }
            ValueText { text: Math.round(Cluster.brightness.lampTrim * 100) + "%" }
        }

        // ---- 右列: 機能 ----
        GridLayout {
            Layout.alignment: Qt.AlignTop
            columns: 3
            columnSpacing: 16
            rowSpacing: 10

            SectionTitle { text: "Shift Assist" }

            Label2 { text: "シフト表示" }
            Switch { checked: Cluster.shiftAssist.enabled; onToggled: Cluster.shiftAssist.enabled = checked }
            Item { Layout.preferredWidth: 130 }

            Label2 { text: "シフトアップ目標" }
            Slider { from: 3000; to: 9500; stepSize: 100; value: Cluster.shiftAssist.targetRpm
                     Layout.preferredWidth: 320; onMoved: Cluster.shiftAssist.targetRpm = value }
            ValueText { text: Math.round(Cluster.shiftAssist.targetRpm) + " rpm" }

            Label2 { text: "予告開始 (目標の手前)" }
            Slider { from: 200; to: 2000; stepSize: 100; value: Cluster.shiftAssist.approachRpm
                     Layout.preferredWidth: 320; onMoved: Cluster.shiftAssist.approachRpm = value }
            ValueText { text: Math.round(Cluster.shiftAssist.approachRpm) + " rpm" }

            Label2 { text: "レッドゾーンを車両に合わせる" }
            Switch { checked: Cluster.shiftAssist.autoFromSource; onToggled: Cluster.shiftAssist.autoFromSource = checked }
            Text {
                Layout.preferredWidth: 130
                text: Cluster.shiftAssist.autoActive ? "自動設定中" : ""
                color: "#9fd08a"
                font.family: Style.uiFont
                font.pixelSize: 16
            }

            Label2 { text: "レッドゾーン開始" }
            Slider { from: 5000; to: 9500; stepSize: 100; value: Cluster.shiftAssist.redlineRpm
                     Layout.preferredWidth: 320; onMoved: Cluster.shiftAssist.redlineRpm = value }
            ValueText { text: Math.round(Cluster.shiftAssist.redlineRpm) + " rpm" }

            SectionTitle { text: "警告" }

            Label2 { text: "過給圧上限" }
            Slider { from: 40; to: 140; stepSize: 1; value: Cluster.warnings.boostLimitKpa
                     Layout.preferredWidth: 320; onMoved: Cluster.warnings.boostLimitKpa = value }
            ValueText { text: (Cluster.warnings.boostLimitKpa * 0.0101972).toFixed(2) + " kg/cm²" }

            SectionTitle { text: "その他" }

            Label2 { text: "ピークマーカー表示" }
            Switch { checked: Cluster.peakHold.showMarkers; onToggled: Cluster.peakHold.showMarkers = checked }
            Item { Layout.preferredWidth: 130 }

            Label2 { text: "ピークホールド" }
            Button { text: "リセット"; Layout.preferredWidth: 320; onClicked: Cluster.peakHold.resetAll() }
            Item { Layout.preferredWidth: 130 }

            Label2 { text: "起動アニメーション" }
            Switch { checked: Cluster.startup.enabled; onToggled: Cluster.startup.enabled = checked }
            Button { text: "再生"; onClicked: Cluster.startup.replay() }

            SectionTitle { text: "アプリ" }

            Label2 { text: "AnalogCluster を閉じる" }
            Button {
                id: quitButton
                // 誤操作防止: 1 回目で確認表示、3 秒以内にもう一度押すと終了
                property bool armed: false
                Layout.preferredWidth: 320
                text: armed ? "もう一度押すと終了します" : "閉じる"
                palette.button: armed ? "#7a1f16" : "#2a2f37"
                palette.buttonText: "#f2eee6"
                onClicked: {
                    if (armed)
                        Qt.quit()
                    else
                        armed = true
                }
                Timer {
                    running: quitButton.armed
                    interval: 3000
                    onTriggered: quitButton.armed = false
                }
            }
            Item { Layout.preferredWidth: 130 }
        }
    }
    }
}
