pragma Singleton
import QtQuick

// フォントと共通寸法
QtObject {
    id: style

    // 文字盤用: 細めのコンデンスド・サンセリフを優先 (80～90年代の計器の書体に近いもの)
    readonly property string gaugeFont: pick(["Barlow Semi Condensed", "Barlow Condensed", "D-DIN Condensed",
                                              "DIN 1451 Mittelschrift", "DejaVu Sans Condensed",
                                              "Liberation Sans Narrow", "Arial Narrow"], "Sans Serif")
    // デジタル表示用: 7セグ書体があれば液晶風に表示する
    readonly property string segmentFont: pick(["DSEG7 Classic", "DSEG7 Classic Mini"], "")
    readonly property bool hasSegmentFont: segmentFont.length > 0
    readonly property string digitFont: hasSegmentFont ? segmentFont
                                                       : pick(["DejaVu Sans Mono", "Liberation Mono"], "Monospace")
    // 診断・設定画面用 (日本語)
    readonly property string uiFont: pick(["Noto Sans CJK JP", "Noto Sans JP", "IPAexGothic", "IPAGothic",
                                           "VL Gothic", "Source Han Sans JP"], "Sans Serif")

    readonly property color panelColor: "#050505"
    readonly property color panelBorder: "#1d1d1f"

    function pick(list, fallback) {
        const families = Qt.fontFamilies()
        for (let i = 0; i < list.length; ++i) {
            if (families.indexOf(list[i]) >= 0)
                return list[i]
        }
        return fallback
    }
}
