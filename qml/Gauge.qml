import QtQuick
import AnalogCluster

// 1個のアナログメーター。
// 層の順序: 文字盤 → 照明 → 目盛り → 付加表示 (警告帯・液晶窓など) → ピークマーカー → 針
Item {
    id: root

    property GaugeSpec spec
    property VehicleSignal source
    property real valueScale: 1.0                      // 信号値 → 目盛り値 の換算
    readonly property bool invalid: !source || !source.valid
    readonly property real inputValue: invalid ? NaN : source.value * valueScale
    readonly property bool sweeping: Cluster.startup.active
    // linuxfb などソフトウェア描画では Scene Graph のジオメトリ針が描けないため簡易針に切り替える
    readonly property bool softwareRendering: GraphicsInfo.api === GraphicsInfo.Software

    // 外観
    property string legend
    property string subLegend
    property real legendY: -0.30
    property real legendSize: 0.065
    property real numberSize: 0.12
    property real labelInset: 0.22
    property real outerRadius: 0.86
    property real majorLength: 0.10
    property real minorLength: 0.048
    property real majorWidth: 0.016
    property real minorWidth: 0.007
    property real needleLength: 0.80
    property real needleWidth: 0.026
    property real needleTail: 0.17
    property real hubRadius: 0.075
    property var lampAngles: [-140, 140, 0]

    // 動特性
    property real riseFrequency: 16
    property real fallFrequency: 11
    property real damping: 0.82

    // ピークホールド
    property bool showPeak: false
    property real peakValue: NaN

    // 無効表示プレート位置 (高さ比)
    property real invalidPlateY: 0.60
    property real invalidPlateWidth: 0.30
    property real invalidPlateHeight: 0.055
    property bool showInvalidPlate: true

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
    }

    IlluminationRenderer {
        anchors.fill: parent
        color: Cluster.dayNight.backlightColor
        lampAngles: root.lampAngles
        opacity: Cluster.brightness.glowOpacity
        visible: opacity > 0.01
    }

    ScaleRenderer {
        anchors.fill: parent
        spec: root.spec
        fontFamily: Style.gaugeFont
        color: Cluster.dayNight.scaleColor
        redColor: Cluster.dayNight.redColor
        cautionColor: Cluster.dayNight.amberColor
        numberSize: root.numberSize
        labelInset: root.labelInset
        outerRadius: root.outerRadius
        majorLength: root.majorLength
        minorLength: root.minorLength
        majorWidth: root.majorWidth
        minorWidth: root.minorWidth
        diffusion: 0.4 + 0.6 * Cluster.dayNight.nightFactor
        opacity: Cluster.brightness.scaleOpacity
    }

    Item {
        id: overlayLayer
        anchors.fill: parent
    }

    // 信号が無効なときの表示。針は休止位置に落ち、ここで理由を示す。
    WarningRenderer {
        visible: root.showInvalidPlate && root.invalid && !root.sweeping
        width: root.width * root.invalidPlateWidth
        height: root.height * root.invalidPlateHeight
        x: (root.width - width) / 2
        y: root.height * root.invalidPlateY
        mode: WarningRenderer.Lamp
        active: true
        fontFamily: Style.gaugeFont
        readonly property bool unsupported: !!root.source && root.source.status === VehicleSignal.Unsupported
        color: unsupported ? Cluster.dayNight.legendColor : Cluster.dayNight.amberColor
        opacity: Cluster.brightness.lampOpacity * (unsupported ? 0.6 : 1.0)
        text: {
            if (!root.source)
                return "NO SIGNAL"
            if (root.source.status === VehicleSignal.Unsupported)
                return "N/A"
            // ゲームのポーズ・メニュー中
            if (Cluster.vehicle.linkUp && !Cluster.vehicle.sourceLive)
                return "PAUSED"
            switch (root.source.status) {
            case VehicleSignal.SensorFault:
            case VehicleSignal.OutOfRange:
                return "SENSOR"
            case VehicleSignal.NoData:
                return "WAIT"
            default:
                return "NO SIGNAL"
            }
        }
    }

    NeedleRenderer {
        id: peakNeedle
        anchors.fill: parent
        visible: root.showPeak && isFinite(root.peakValue) && !root.sweeping && !root.softwareRendering
        spec: root.spec
        needleStyle: NeedleRenderer.PeakMarker
        value: root.peakValue
        instant: true
        color: Cluster.dayNight.redColor
        opacity: Cluster.brightness.needleOpacity * 0.9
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
        lengthRatio: root.needleLength
        widthRatio: root.needleWidth
        tailRatio: root.needleTail
        hubRadiusRatio: root.hubRadius
        riseFrequency: root.riseFrequency
        fallFrequency: root.fallFrequency
        damping: root.damping
        opacity: Cluster.brightness.needleOpacity
    }

    // ---- ソフトウェア描画用の簡易針 (GPU なしの linuxfb 向け) ----
    Item {
        anchors.fill: parent
        visible: root.softwareRendering
        opacity: Cluster.brightness.needleOpacity

        // ピークマーカー
        Rectangle {
            visible: root.showPeak && isFinite(root.peakValue) && !root.sweeping
            width: Math.max(3, root.r * 0.03)
            height: root.r * 0.12
            x: root.width / 2 - width / 2
            y: root.height / 2 - root.r * 0.90
            color: Cluster.dayNight.redColor
            transform: Rotation {
                origin.x: root.r * 0.015
                origin.y: root.r * 0.90
                angle: root.spec ? root.spec.angleFor(root.peakValue) : 0
            }
        }

        Rectangle {
            width: Math.max(2, root.r * root.needleWidth)
            height: root.r * (root.needleLength + root.needleTail)
            radius: width / 2
            x: root.width / 2 - width / 2
            y: root.height / 2 - root.r * root.needleLength
            color: Cluster.dayNight.needleColor
            antialiasing: true
            transform: Rotation {
                origin.x: Math.max(2, root.r * root.needleWidth) / 2
                origin.y: root.r * root.needleLength
                angle: needle.displayAngle
            }
        }

        Rectangle {
            width: root.r * root.hubRadius * 2
            height: width
            radius: width / 2
            anchors.centerIn: parent
            color: "#1c1c1e"
            border.color: "#3a3a3c"
            border.width: 1
        }
    }
}
