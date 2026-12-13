import QtQuick
import AnalogCluster

// 情報カード: 警告メッセージ / ODO・TRIP / ピークホールド
Item {
    id: root

    property bool showTripB: false
    readonly property WarningMemory memory: Cluster.warningMemory
    readonly property bool hasMessage: memory.activeCount > 0 && memory.topMessage.length > 0
    readonly property PeakHold peak: Cluster.peakHold
    readonly property color severityColor: memory.topSeverity >= 2 ? Cluster.dayNight.redColor : Cluster.dayNight.amberColor

    function toggleTrip() { showTripB = !showTripB }
    function resetTrip() {
        if (showTripB)
            Cluster.vehicle.resetTripB()
        else
            Cluster.vehicle.resetTripA()
    }

    Rectangle {
        anchors.fill: parent
        radius: Style.cardRadius
        color: Style.panelColor
        border.color: root.hasMessage ? Qt.rgba(root.severityColor.r, root.severityColor.g, root.severityColor.b, 0.55)
                                      : Style.panelBorder
        border.width: 1
        Behavior on border.color { ColorAnimation { duration: 250 } }
    }

    Column {
        anchors.fill: parent
        anchors.margins: 18
        spacing: 10
        opacity: Cluster.brightness.displayOpacity

        // 警告メッセージ
        Row {
            visible: root.hasMessage
            width: parent.width
            spacing: 10
            Rectangle {
                anchors.verticalCenter: parent.verticalCenter
                width: 8; height: 8; radius: 4
                color: root.severityColor
            }
            Text {
                width: parent.width - 18
                text: root.memory.topMessage
                color: root.severityColor
                font.family: Style.uiFont
                font.pixelSize: 20
                elide: Text.ElideRight
            }
        }

        // ODO / TRIP
        Row {
            width: parent.width
            Column {
                width: parent.width / 2
                Text {
                    text: "ODO"
                    color: Cluster.dayNight.legendColor
                    font.family: Style.gaugeFont
                    font.pixelSize: 13
                    font.letterSpacing: 2
                }
                Text {
                    text: Math.floor(Cluster.vehicle.odometerKm).toLocaleString(Qt.locale("en_US"), "f", 0) + " km"
                    color: Cluster.dayNight.displayColor
                    font.family: Style.numberFont
                    font.pixelSize: 26
                    font.weight: Font.Light
                }
            }
            Column {
                width: parent.width / 2
                Text {
                    text: root.showTripB ? "TRIP B" : "TRIP A"
                    color: Cluster.dayNight.legendColor
                    font.family: Style.gaugeFont
                    font.pixelSize: 13
                    font.letterSpacing: 2
                }
                Text {
                    text: (root.showTripB ? Cluster.vehicle.tripBKm : Cluster.vehicle.tripAKm).toFixed(1) + " km"
                    color: Cluster.dayNight.displayColor
                    font.family: Style.numberFont
                    font.pixelSize: 26
                    font.weight: Font.Light
                }
            }
        }

        // ピークホールド
        Text {
            visible: !root.hasMessage
            width: parent.width
            color: Cluster.dayNight.legendColor
            font.family: Style.gaugeFont
            font.pixelSize: 14
            elide: Text.ElideRight
            text: "PEAK   "
                  + (root.peak.hasRpm ? (Math.round(root.peak.maxRpm / 10) * 10).toLocaleString(Qt.locale("en_US"), "f", 0) : "–") + " rpm   ·   "
                  + (root.peak.hasSpeed ? Math.round(root.peak.maxSpeed) : "–") + " km/h   ·   "
                  + (root.peak.hasBoost ? (root.peak.maxBoost * 0.0101972).toFixed(2) : "–") + " kg/cm²"
        }
    }
}
