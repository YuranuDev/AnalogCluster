import QtQuick
import AnalogCluster

// 1個のメーター (モダン表示)。
// 層の順序: 文字盤 (円盤・ヘアライン・トラック) → 目盛り → 値の帯 (ArcFill) → 付加表示 → ピークマーカー → 浮いた針
// 中央は空けてあり、Tachometer / Speedometer などが大きな数字や警告灯を置く。
Item {
    id: root

    property GaugeSpec spec
    property VehicleSignal source
    property real valueScale: 1.0                      // 信号値 → 目盛り値 の換算
    readonly property bool invalid: !source || !source.valid
    readonly property real inputValue: invalid ? NaN : source.value * valueScale
    readonly property bool sweeping: Cluster.startup.active
    // linuxfb などソフトウェア描画では Scene Graph のジオメトリが描けないため簡易表示に切り替える
    readonly property bool softwareRendering: GraphicsInfo.api === GraphicsInfo.Software

    // 無効時に中央へ出す短い理由 ("" = 正常)
    readonly property string statusText: {
        if (sweeping || !invalid)
            return ""
        if (!source)
            return "NO SIGNAL"
        if (source.status === VehicleSignal.Unsupported)
            return "N/A"
        if (Cluster.vehicle.linkUp && !Cluster.vehicle.sourceLive)
            return "PAUSED"
        switch (source.status) {
        case VehicleSignal.SensorFault:
        case VehicleSignal.OutOfRange:
            return "SENSOR"
        case VehicleSignal.NoData:
            return "WAIT"
        default:
            return "NO SIGNAL"
        }
    }

    // ---- 外観 (半径比) ----
    property string legend
    property string subLegend
    property real legendY: 0.42
    property real legendSize: 0.05
    property real trackRadius: 0.86
    property real trackWidth: 0.03
    property real numberSize: 0.085
    property real labelInset: 0.20
    property real tickInset: 0.05
    property real majorLength: 0.05
    property real minorLength: 0.022
    property real majorWidth: 0.009
    property real minorWidth: 0.005
    property int numberWeight: Font.Normal
    property bool showNumbers: true
    property bool showRing: true

    // 針は目盛りとトラックの上だけを横切る短いポインター (数字には重ならない)
    property real needleInner: 0.71
    property real needleLength: 0.905
    property real needleWidth: 0.022
    property real needleGlow: 0.018

    // 値の帯の色 (先端ほど明るい)。Tachometer はシフト段階で変える
    property color fillStartColor: Qt.rgba(1, 1, 1, 0.04)
    property color fillEndColor: Qt.rgba(1, 1, 1, 0.55)
    property real fillTail: 0                          // 0 で全体グラデーション

    // 動特性
    property real riseFrequency: 16
    property real fallFrequency: 11
    property real damping: 0.82

    // ピークホールド
    property bool showPeak: false
    property real peakValue: NaN

    readonly property real displayValue: needle.displayValue
    readonly property real r: Math.min(width, height) / 2

    default property alias overlays: overlayLayer.data

    DialRenderer {
        anchors.fill: parent
        spec: root.spec
        fontFamily: Style.gaugeFont
        legend: root.legend
        subLegend: root.subLegend
        legendY: root.legendY
        legendSize: root.legendSize
        legendColor: Cluster.dayNight.legendColor
        trackColor: Cluster.dayNight.trackColor
        trackRadius: root.trackRadius
        trackWidth: root.trackWidth
        showRing: root.showRing
        opacity: Cluster.brightness.dialOpacity
    }

    ScaleRenderer {
        anchors.fill: parent
        spec: root.spec
        fontFamily: Style.gaugeFont
        color: Cluster.dayNight.scaleColor
        minorColor: Cluster.dayNight.subtleColor
        redColor: Cluster.dayNight.redColor
        cautionColor: Cluster.dayNight.amberColor
        outerRadius: root.trackRadius
        bandWidth: root.trackWidth
        tickInset: root.tickInset
        numberSize: root.numberSize
        numberWeight: root.numberWeight
        showNumbers: root.showNumbers
        labelInset: root.labelInset
        majorLength: root.majorLength
        minorLength: root.minorLength
        majorWidth: root.majorWidth
        minorWidth: root.minorWidth
        diffusion: 0
        opacity: Cluster.brightness.scaleOpacity
    }

    ArcFillRenderer {
        anchors.fill: parent
        visible: !root.softwareRendering
        spec: root.spec
        value: root.invalid && !root.sweeping ? NaN : needle.displayValue
        radiusRatio: root.trackRadius
        widthRatio: root.trackWidth
        startColor: root.fillStartColor
        endColor: root.fillEndColor
        redColor: Cluster.dayNight.redColor
        tailLength: root.fillTail
        opacity: Cluster.brightness.needleOpacity
    }

    Item {
        id: overlayLayer
        anchors.fill: parent
    }

    NeedleRenderer {
        anchors.fill: parent
        visible: root.showPeak && isFinite(root.peakValue) && !root.sweeping && !root.softwareRendering
        spec: root.spec
        needleStyle: NeedleRenderer.PeakMarker
        value: root.peakValue
        instant: true
        color: Cluster.dayNight.scaleColor
        opacity: Cluster.brightness.needleOpacity * 0.6
    }

    NeedleRenderer {
        id: needle
        anchors.fill: parent
        // ソフトウェア描画時も動特性の計算 (displayAngle) には使うので、非表示にするだけ
        visible: !root.softwareRendering
        spec: root.spec
        value: root.sweeping ? root.spec.minValue + Cluster.startup.sweep * (root.spec.maxValue - root.spec.minValue)
                             : root.inputValue
        parked: !root.sweeping && root.invalid
        color: Cluster.dayNight.needleColor
        innerRatio: root.needleInner
        lengthRatio: root.needleLength
        widthRatio: root.needleWidth
        tipWidthRatio: root.needleWidth * 0.35
        glowRatio: root.needleGlow
        hubVisible: false
        shadowVisible: false
        riseFrequency: root.riseFrequency
        fallFrequency: root.fallFrequency
        damping: root.damping
        // データが無いときは針を消す (休止位置に置いたままにしない)
        readonly property bool hidden: root.invalid && !root.sweeping
        opacity: hidden ? 0 : Cluster.brightness.needleOpacity
        Behavior on opacity { NumberAnimation { duration: 250 } }
    }

    // ---- ソフトウェア描画用の簡易針 (GPU なしの linuxfb 向け) ----
    Item {
        anchors.fill: parent
        visible: root.softwareRendering && !(root.invalid && !root.sweeping)
        opacity: Cluster.brightness.needleOpacity

        Rectangle {
            readonly property real w: Math.max(2, root.r * root.needleWidth)
            width: w
            height: root.r * (root.needleLength - root.needleInner)
            radius: w / 2
            x: root.width / 2 - w / 2
            y: root.height / 2 - root.r * root.needleLength
            color: Cluster.dayNight.needleColor
            antialiasing: true
            transform: Rotation {
                origin.x: Math.max(2, root.r * root.needleWidth) / 2
                origin.y: root.r * root.needleLength
                angle: needle.displayAngle
            }
        }
    }
}
