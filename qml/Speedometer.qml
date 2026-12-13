import QtQuick
import AnalogCluster

// スピードメーター: 中央に大きく車速。下部の空きに車体系の警告灯。
Gauge {
    id: root

    readonly property AdaptiveWarning warn: Cluster.warnings
    readonly property VehicleData vehicle: Cluster.vehicle

    function flagOn(key) {
        const s = vehicle.signalByKey(key)
        return !!s && s.valid && s.value > 0.5
    }

    source: vehicle.speed
    legend: "km/h"
    legendY: 0.27
    legendSize: 0.06
    riseFrequency: 11
    fallFrequency: 9
    showPeak: Cluster.peakHold.showMarkers
    peakValue: Cluster.peakHold.hasSpeed ? Cluster.peakHold.maxSpeed : NaN

    spec: GaugeSpec {
        minValue: 0
        maxValue: 180
        majorStep: 20
        minorDivisions: 4   // 5 km/h 刻み、10 km/h に中目盛り
    }

    // ---- 車速 ----
    DigitalReadout {
        width: root.width * 0.6
        height: root.r * 0.5
        x: (root.width - width) / 2
        y: root.height / 2 - root.r * 0.31
        source: root.vehicle.speed
        digits: 3
        pixelSize: root.r * 0.46
        weight: Font.Light
        forceInvalid: root.sweeping
    }
    Text {
        anchors.horizontalCenter: parent.horizontalCenter
        y: root.height / 2 + root.r * 0.36
        visible: root.statusText.length > 0
        text: root.statusText
        color: Cluster.dayNight.amberColor
        font.family: Style.gaugeFont
        font.pixelSize: root.r * 0.05
        font.weight: Font.DemiBold
        font.letterSpacing: 2
    }

    // ---- 車体系の警告灯 (下部の空き) ----
    Grid {
        anchors.horizontalCenter: parent.horizontalCenter
        y: root.height / 2 + root.r * 0.55
        columns: 4
        columnSpacing: root.r * 0.06
        rowSpacing: root.r * 0.04
        readonly property real s: root.r * 0.105

        TelltaleIcon {
            height: parent.s; icon: Icons.abs
            source: root.vehicle.signalByKey("abs")
            active: root.warn.absLevel > 0
            color: Cluster.dayNight.amberColor
        }
        TelltaleIcon {
            height: parent.s; icon: Icons.parkingBrake
            source: root.vehicle.signalByKey("parkingBrake")
            active: root.flagOn("parkingBrake")
            color: Cluster.dayNight.redColor
        }
        TelltaleIcon {
            height: parent.s; icon: Icons.tirePressure
            source: root.vehicle.signalByKey("tirePressure")
            active: root.warn.tirePressureLevel > 0
            color: Cluster.dayNight.amberColor
        }
        TelltaleIcon {
            height: parent.s; icon: Icons.fuel
            source: root.vehicle.fuelLevel
            active: root.warn.fuelLevel > 0
            color: Cluster.dayNight.amberColor
        }
        TelltaleIcon {
            height: parent.s; icon: Icons.seatbelt
            source: root.vehicle.signalByKey("seatbelt")
            active: root.flagOn("seatbelt")
            // 走り出したら点滅 (実車の警告と同じ考え方)
            blink: root.vehicle.speed.valid && root.vehicle.speed.value > 10
            color: Cluster.dayNight.redColor
        }
        TelltaleIcon {
            height: parent.s; icon: Icons.door
            source: root.vehicle.signalByKey("door")
            active: root.flagOn("door")
            color: Cluster.dayNight.redColor
        }
        TelltaleIcon {
            height: parent.s; icon: Icons.pitLimiter
            source: root.vehicle.signalByKey("pitLimiter")
            active: root.flagOn("pitLimiter")
            color: Cluster.dayNight.greenColor
        }
    }
}
