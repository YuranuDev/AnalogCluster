import QtQuick
import AnalogCluster

// 中央の小型メーター (水温・燃料・ブースト) 用のプリセット
Gauge {
    legendY: 0.34
    legendSize: 0.12
    numberSize: 0.19
    labelInset: 0.27
    outerRadius: 0.84
    majorLength: 0.14
    minorLength: 0.07
    majorWidth: 0.024
    minorWidth: 0.012
    needleLength: 0.76
    needleWidth: 0.045
    needleTail: 0.20
    hubRadius: 0.12
    lampAngles: [-120, 120]
    riseFrequency: 7
    fallFrequency: 6
    damping: 0.95
    invalidPlateY: 0.575
    invalidPlateWidth: 0.62
    invalidPlateHeight: 0.11
}
