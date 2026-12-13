import QtQuick
import AnalogCluster

// 中央: ブースト / 水温・燃料 / 情報カード / 通信・センサー状態
Item {
    id: root

    property alias messageCenter: messages
    readonly property AdaptiveWarning warn: Cluster.warnings
    readonly property real kgf: 0.0101972

    // ---- ブースト計 ----
    SubGauge {
        id: boostGauge
        x: (root.width - width) / 2
        y: 0
        width: 300; height: 300
        source: Cluster.vehicle.intakePressure
        valueScale: root.kgf   // kPa → kg/cm²
        legend: "BOOST  kg/cm²"
        legendY: 0.56
        legendSize: 0.065
        numberSize: 0.085
        labelInset: 0.21
        tickInset: 0.06
        majorLength: 0.05
        minorLength: 0.025
        majorWidth: 0.01
        minorWidth: 0.006
        trackWidth: 0.035
        needleInner: 0.68
        needleLength: 0.92
        needleWidth: 0.028
        needleGlow: 0.02
        riseFrequency: 14
        fallFrequency: 10
        damping: 0.8
        showPeak: Cluster.peakHold.showMarkers
        peakValue: Cluster.peakHold.hasBoost ? Cluster.peakHold.maxBoost * root.kgf : NaN
        fillEndColor: Cluster.dayNight.accentColor
        spec: GaugeSpec {
            minValue: -1.0
            maxValue: 1.5
            majorStep: 0.5
            minorDivisions: 5
            labelDecimals: 1
            redFrom: Cluster.warnings.boostLimitKpa * 0.0101972
            redTo: 1.5
        }
        // オーバーブースト時にレッドゾーン帯を点灯
        WarningRenderer {
            anchors.fill: parent
            mode: WarningRenderer.Arc
            spec: boostGauge.spec
            fromValue: Cluster.warnings.boostLimitKpa * root.kgf
            toValue: 1.5
            radiusRatio: boostGauge.trackRadius + 0.015
            thicknessRatio: boostGauge.trackWidth + 0.03
            color: Cluster.dayNight.redColor
            active: root.warn.boostLevel > 0 && !boostGauge.sweeping
        }
        DigitalReadout {
            width: parent.width * 0.6
            height: parent.height * 0.2
            x: (parent.width - width) / 2
            y: parent.height * 0.40
            source: Cluster.vehicle.intakePressure
            scaleFactor: root.kgf
            decimals: 2
            roundTo: 0.01
            pixelSize: parent.height * 0.15
            forceInvalid: boostGauge.sweeping
        }
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            y: parent.height * 0.62
            visible: boostGauge.statusText.length > 0
            text: boostGauge.statusText
            color: Cluster.dayNight.amberColor
            font.family: Style.gaugeFont
            font.pixelSize: parent.height * 0.04
            font.weight: Font.DemiBold
            font.letterSpacing: 2
        }
    }

    // ---- 水温 / 燃料 ----
    component SmallGauge: SubGauge {
        id: g
        property string iconPath
        property int warnLevel: 0
        property string valueUnit
        property int refresh: 500
        width: 190; height: 190
        TelltaleIcon {
            anchors.horizontalCenter: parent.horizontalCenter
            y: parent.height * 0.24
            height: parent.height * 0.13
            icon: g.iconPath
            source: g.source
            active: g.warnLevel > 0
            blink: g.warnLevel >= 2
            color: g.warnLevel >= 2 ? Cluster.dayNight.redColor : Cluster.dayNight.amberColor
        }
        DigitalReadout {
            width: parent.width * 0.7
            height: parent.height * 0.2
            x: (parent.width - width) / 2
            y: parent.height * 0.42
            source: g.source
            unit: g.valueUnit
            refreshInterval: g.refresh
            pixelSize: parent.height * 0.17
            forceInvalid: g.sweeping
        }
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            y: parent.height * 0.66
            visible: g.statusText.length > 0
            text: g.statusText
            color: Cluster.dayNight.amberColor
            font.family: Style.gaugeFont
            font.pixelSize: parent.height * 0.06
            font.weight: Font.DemiBold
            font.letterSpacing: 2
        }
    }

    SmallGauge {
        id: tempGauge
        x: 20; y: 320
        source: Cluster.vehicle.coolantTemperature
        iconPath: Icons.coolant
        warnLevel: root.warn.coolantLevel
        valueUnit: "°C"
        spec: GaugeSpec {
            minValue: 50
            maxValue: 130
            majorStep: 40
            minorDivisions: 4
            redFrom: 112
            redTo: 130
            customLabels: [{ value: 50, text: "C" }, { value: 130, text: "H" }]
        }
    }

    SmallGauge {
        id: fuelGauge
        x: root.width - width - 20; y: 320
        source: Cluster.vehicle.fuelLevel
        iconPath: Icons.fuel
        warnLevel: root.warn.fuelLevel
        valueUnit: "%"
        refresh: 1000
        spec: GaugeSpec {
            minValue: 0
            maxValue: 100
            majorStep: 50
            minorDivisions: 4
            cautionFrom: 0
            cautionTo: 12
            customLabels: [{ value: 0, text: "E" }, { value: 100, text: "F" }]
        }
    }

    // ---- 情報カード ----
    MessageCenter {
        id: messages
        x: 0; y: 545
        width: root.width
        height: 140
    }

    // ---- データ状態 ----
    Row {
        anchors.horizontalCenter: parent.horizontalCenter
        y: 705
        spacing: 28
        TelltaleIcon {
            height: 30
            icon: Icons.sensor
            label: "SENSOR"
            active: root.warn.sensorLevel > 0
            color: root.warn.sensorLevel >= 2 ? Cluster.dayNight.redColor : Cluster.dayNight.amberColor
        }
        TelltaleIcon {
            height: 30
            icon: Icons.comm
            label: "COMM"
            active: root.warn.commLevel > 0
            blink: root.warn.commLevel >= 2
            color: Cluster.dayNight.amberColor
        }
    }
}
