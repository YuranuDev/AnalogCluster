import QtQuick
import AnalogCluster

// 中央の小型メーター (ブースト・水温・燃料) 用のプリセット
Gauge {
    trackRadius: 0.88
    trackWidth: 0.055
    numberSize: 0.13
    labelInset: 0.30
    tickInset: 0.085
    majorLength: 0.08
    minorLength: 0.04
    majorWidth: 0.014
    minorWidth: 0.008
    needleInner: 0.66
    needleLength: 0.93
    needleWidth: 0.04
    needleGlow: 0.025
    legendY: 0.50
    legendSize: 0.10
    showRing: false
    riseFrequency: 7
    fallFrequency: 6
    damping: 0.95
}
