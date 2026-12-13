import QtQuick
import AnalogCluster

// 操作キーの案内 (起動後しばらく表示し、F1 で再表示)
Rectangle {
    id: root
    height: 44
    color: "#d0000000"
    opacity: 0
    visible: opacity > 0.01

    function show() {
        opacity = 1
        hideTimer.restart()
    }

    Behavior on opacity { NumberAnimation { duration: 400 } }
    Timer { id: hideTimer; interval: 8000; onTriggered: root.opacity = 0 }

    Text {
        anchors.centerIn: parent
        text: "D:診断  H:警告履歴  S:設定  N:昼夜  L:ライト  ↑↓:明るさ  P:ピークリセット  M:ピークマーカー  "
              + "A:シフト表示  T:TRIP切替  R:TRIPリセット  F5-F10:異常注入  F12:注入解除  F11:全画面  Space:起動演出  Ctrl+Q:終了"
        color: "#b8b3a8"
        font.family: Style.uiFont
        font.pixelSize: 17
    }
}
