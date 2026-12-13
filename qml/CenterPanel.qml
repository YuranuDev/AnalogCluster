import QtQuick
import AnalogCluster

// 中央: 水温・ギア・燃料 / ブースト / メッセージ・トリップ / 警告灯
Item {
    id: root

    property alias messageCenter: messages
    readonly property AdaptiveWarning warn: Cluster.warnings

    // ---- 1段目: 水温 | ギア | 燃料 ----
    SubGauge {
        id: tempGauge
        x: 0; y: 0
        width: 160; height: 160
        source: Cluster.vehicle.coolantTemperature
        legend: "TEMP"
        spec: GaugeSpec {
            minValue: 50
            maxValue: 130
            startAngle: -60
            sweepAngle: 120
            majorStep: 40
            minorDivisions: 4
            redFrom: 112
            redTo: 130
            customLabels: [{ value: 50, text: "C" }, { value: 130, text: "H" }]
        }
        // 水温警告で H 側の帯を点灯
        WarningRenderer {
            anchors.fill: parent
            mode: WarningRenderer.Arc
            spec: tempGauge.spec
            fromValue: 105
            toValue: 130
            radiusRatio: 0.80
            thicknessRatio: 0.06
            color: root.warn.coolantLevel >= 2 ? Cluster.dayNight.redColor : Cluster.dayNight.amberColor
            active: root.warn.coolantLevel > 0 && !tempGauge.sweeping
        }
        DigitalReadout {
            width: parent.width * 0.50
            height: parent.height * 0.15
            x: (parent.width - width) / 2
            y: parent.height * 0.78
            source: Cluster.vehicle.coolantTemperature
            digits: 3
            unit: "°C"
            refreshInterval: 500
            forceInvalid: tempGauge.sweeping
        }
    }

    GearIndicator {
        x: 170; y: 15
        width: 100; height: 130
    }

    SubGauge {
        id: fuelGauge
        x: 280; y: 0
        width: 160; height: 160
        source: Cluster.vehicle.fuelLevel
        legend: "FUEL"
        spec: GaugeSpec {
            minValue: 0
            maxValue: 100
            startAngle: -60
            sweepAngle: 120
            majorStep: 50
            minorDivisions: 4
            cautionFrom: 0
            cautionTo: 12
            customLabels: [{ value: 0, text: "E" }, { value: 50, text: "½" }, { value: 100, text: "F" }]
        }
        DigitalReadout {
            width: parent.width * 0.50
            height: parent.height * 0.15
            x: (parent.width - width) / 2
            y: parent.height * 0.78
            source: Cluster.vehicle.fuelLevel
            digits: 3
            unit: "%"
            refreshInterval: 1000
            forceInvalid: fuelGauge.sweeping
        }
    }

    // ---- 2段目: ブースト計 ----
    SubGauge {
        id: boostGauge
        x: (root.width - width) / 2
        y: 180
        width: 270; height: 270
        source: Cluster.vehicle.intakePressure
        valueScale: 0.0101972   // kPa → kg/cm²
        legend: "BOOST"
        subLegend: "×kg/cm²"
        legendY: 0.30
        legendSize: 0.085
        numberSize: 0.12
        labelInset: 0.24
        majorLength: 0.11
        minorLength: 0.055
        majorWidth: 0.020
        minorWidth: 0.009
        needleLength: 0.78
        needleWidth: 0.034
        hubRadius: 0.09
        riseFrequency: 14
        fallFrequency: 10
        damping: 0.8
        invalidPlateY: 0.56
        invalidPlateWidth: 0.42
        invalidPlateHeight: 0.07
        showPeak: Cluster.peakHold.showMarkers
        peakValue: Cluster.peakHold.hasBoost ? Cluster.peakHold.maxBoost * 0.0101972 : NaN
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
            fromValue: Cluster.warnings.boostLimitKpa * 0.0101972
            toValue: 1.5
            radiusRatio: 0.825
            thicknessRatio: 0.04
            color: Cluster.dayNight.redColor
            active: root.warn.boostLevel > 0 && !boostGauge.sweeping
        }
        DigitalReadout {
            width: parent.width * 0.36
            height: parent.height * 0.10
            x: (parent.width - width) / 2
            y: parent.height * 0.755
            source: Cluster.vehicle.intakePressure
            scaleFactor: 0.0101972
            decimals: 2
            roundTo: 0.01
            digits: 4
            forceInvalid: boostGauge.sweeping
        }
    }

    // ---- 3段目: メッセージ・トリップ ----
    MessageCenter {
        id: messages
        x: 0; y: 480
        width: root.width
        height: 150
    }

    // ---- 4段目: 警告灯 ----
    Grid {
        x: 0; y: 650
        width: root.width
        columns: 3
        rowSpacing: 10
        columnSpacing: 10
        readonly property real lampW: (width - columnSpacing * 2) / 3

        Telltale { width: parent.lampW; height: 40; text: "TEMP";   level: root.warn.coolantLevel }
        Telltale { width: parent.lampW; height: 40; text: "BOOST";  level: root.warn.boostLevel }
        Telltale { width: parent.lampW; height: 40; text: "AIR TEMP"; level: root.warn.intakeTempLevel }
        Telltale { width: parent.lampW; height: 40; text: "FUEL";   level: root.warn.fuelLevel }
        Telltale { width: parent.lampW; height: 40; text: "SENSOR"; level: root.warn.sensorLevel }
        Telltale { width: parent.lampW; height: 40; text: "COMM";   level: root.warn.commLevel }
    }
}
