import QtQuick
import AnalogCluster

Gauge {
    id: root

    source: Cluster.vehicle.speed
    legend: "km/h"
    legendY: -0.36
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

    DigitalReadout {
        width: root.width * 0.30
        height: root.height * 0.085
        x: (root.width - width) / 2
        y: root.height * 0.69
        source: Cluster.vehicle.speed
        digits: 3
        unit: "km/h"
        forceInvalid: root.sweeping
    }
}
