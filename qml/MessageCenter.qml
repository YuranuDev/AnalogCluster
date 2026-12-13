import QtQuick
import AnalogCluster

// トリップ情報と警告メッセージの表示窓
Item {
    id: root

    property bool showTripB: false
    readonly property WarningMemory memory: Cluster.warningMemory
    readonly property bool hasMessage: memory.activeCount > 0 && memory.topMessage.length > 0
    readonly property PeakHold peak: Cluster.peakHold

    function toggleTrip() { showTripB = !showTripB }
    function resetTrip() {
        if (showTripB)
            Cluster.vehicle.resetTripB()
        else
            Cluster.vehicle.resetTripA()
    }

    function pad(num, width) {
        let s = Math.floor(num).toString()
        while (s.length < width)
            s = "0" + s
        return s
    }

    Rectangle {
        anchors.fill: parent
        radius: 8
        color: Style.panelColor
        border.color: Style.panelBorder
        border.width: 2
    }

    Column {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 6
        opacity: Cluster.brightness.displayOpacity

        // 1行目: 警告メッセージ (なければ ODO)
        Item {
            width: parent.width
            height: 40
            Text {
                anchors.fill: parent
                visible: root.hasMessage
                text: root.memory.topMessage
                color: root.memory.topSeverity >= 2 ? Cluster.dayNight.redColor : Cluster.dayNight.amberColor
                font.family: Style.uiFont
                font.pixelSize: 24
                fontSizeMode: Text.HorizontalFit
                minimumPixelSize: 14
                elide: Text.ElideRight
                verticalAlignment: Text.AlignVCenter
                horizontalAlignment: Text.AlignHCenter
            }
            Row {
                anchors.centerIn: parent
                visible: !root.hasMessage
                spacing: 12
                Text {
                    anchors.baseline: odo.baseline
                    text: "ODO"
                    color: Cluster.dayNight.legendColor
                    font.family: Style.gaugeFont
                    font.pixelSize: 18
                }
                Text {
                    id: odo
                    text: root.pad(Cluster.vehicle.odometerKm, 6)
                    color: Cluster.dayNight.displayColor
                    font.family: Style.digitFont
                    font.pixelSize: 30
                }
                Text {
                    anchors.baseline: odo.baseline
                    text: "km"
                    color: Cluster.dayNight.legendColor
                    font.family: Style.gaugeFont
                    font.pixelSize: 18
                }
            }
        }

        // 2行目: TRIP
        Row {
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: 12
            Text {
                anchors.baseline: trip.baseline
                text: root.showTripB ? "TRIP B" : "TRIP A"
                color: Cluster.dayNight.legendColor
                font.family: Style.gaugeFont
                font.pixelSize: 18
            }
            Text {
                id: trip
                text: (root.showTripB ? Cluster.vehicle.tripBKm : Cluster.vehicle.tripAKm).toFixed(1)
                color: Cluster.dayNight.displayColor
                font.family: Style.digitFont
                font.pixelSize: 30
            }
            Text {
                anchors.baseline: trip.baseline
                text: "km"
                color: Cluster.dayNight.legendColor
                font.family: Style.gaugeFont
                font.pixelSize: 18
            }
        }

        // 3行目: ピークホールド
        Text {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            color: Cluster.dayNight.legendColor
            font.family: Style.gaugeFont
            font.pixelSize: 17
            text: "PEAK  "
                  + (root.peak.hasRpm ? Math.round(root.peak.maxRpm / 10) * 10 : "----") + " r/min   "
                  + (root.peak.hasSpeed ? Math.round(root.peak.maxSpeed) : "---") + " km/h   "
                  + (root.peak.hasBoost ? (root.peak.maxBoost * 0.0101972).toFixed(2) : "-.--") + " kg/cm²"
        }
    }
}
