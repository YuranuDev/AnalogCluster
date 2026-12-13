pragma Singleton
import QtQuick

// フォントと共通の見た目
QtObject {
    id: style

    // 目盛り・ラベル: すっきりしたサンセリフ
    readonly property string gaugeFont: pick(["Inter", "Barlow", "Barlow Semi Condensed", "Noto Sans",
                                              "DejaVu Sans", "Liberation Sans"], "Sans Serif")
    // 大きな数字 (速度・ギア・回転数): 少し詰まった書体を細いウェイトで
    readonly property string numberFont: pick(["Barlow Semi Condensed", "Barlow", "Inter Display", "Inter",
                                               "Noto Sans", "DejaVu Sans Condensed", "DejaVu Sans"], "Sans Serif")
    // 互換用 (診断画面・メッセージ欄の数字)
    readonly property bool hasSegmentFont: false
    readonly property string digitFont: numberFont
    // 診断・設定画面・メッセージ (日本語)
    readonly property string uiFont: pick(["Noto Sans CJK JP", "Noto Sans JP", "IPAexGothic", "IPAGothic",
                                           "VL Gothic", "Source Han Sans JP", "Yu Gothic UI", "Meiryo"], "Sans Serif")

    readonly property color panelColor: "#0d1015"
    readonly property color panelBorder: "#1d232b"
    readonly property real cardRadius: 14

    function pick(list, fallback) {
        const families = Qt.fontFamilies()
        for (let i = 0; i < list.length; ++i) {
            if (families.indexOf(list[i]) >= 0)
                return list[i]
        }
        return fallback
    }
}
