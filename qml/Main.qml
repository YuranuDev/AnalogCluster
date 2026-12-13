import QtQuick
import QtQuick.Window
import AnalogCluster

Window {
    id: window
    width: 1920
    height: 1080
    visible: true
    color: "black"
    title: "AnalogCluster"

    // 1920×1080 の論理座標で設計し、ウィンドウサイズに合わせて縮小・拡大する
    Item {
        id: stage
        width: 1920
        height: 1080
        anchors.centerIn: parent
        scale: Math.min(window.width / width, window.height / height)

        // ---- メーターフード内の背景 ----
        Rectangle {
            anchors.fill: parent
            gradient: Gradient {
                GradientStop { position: 0.0; color: "#000000" }
                GradientStop { position: 0.18; color: "#060606" }
                GradientStop { position: 1.0; color: "#0a0a0b" }
            }
        }
        // フード上端の影
        Rectangle {
            anchors { left: parent.left; right: parent.right; top: parent.top }
            height: 140
            gradient: Gradient {
                GradientStop { position: 0.0; color: "#ff000000" }
                GradientStop { position: 1.0; color: "#00000000" }
            }
        }

        Tachometer {
            id: tach
            x: 60; y: 200
            width: 680; height: 680
        }

        Speedometer {
            id: speedo
            x: 1180; y: 200
            width: 680; height: 680
        }

        CenterPanel {
            id: center
            x: 740; y: 140
            width: 440; height: 800
        }

        StartupLogo { anchors.fill: parent }

        DiagnosticsOverlay { id: diagnostics; anchors.fill: parent; onCloseRequested: visible = false }
        WarningHistoryOverlay { id: history; anchors.fill: parent; onCloseRequested: visible = false }
        SettingsOverlay { id: settings; anchors.fill: parent; onCloseRequested: visible = false }

        HelpBar {
            id: help
            anchors { left: parent.left; right: parent.right; bottom: parent.bottom }
        }
    }

    function toggleOverlay(target) {
        const open = !target.visible
        diagnostics.visible = false
        history.visible = false
        settings.visible = false
        target.visible = open
    }

    // ---- キー操作 (フォーカスに依存しないよう Shortcut を使う) ----
    Shortcut { sequence: "D"; onActivated: window.toggleOverlay(diagnostics) }
    Shortcut { sequence: "H"; onActivated: window.toggleOverlay(history) }
    Shortcut { sequence: "S"; onActivated: window.toggleOverlay(settings) }
    Shortcut {
        sequence: "Esc"
        onActivated: {
            diagnostics.visible = false
            history.visible = false
            settings.visible = false
        }
    }
    Shortcut { sequence: "N"; onActivated: Cluster.dayNight.cycleMode() }
    Shortcut { sequence: "L"; onActivated: Cluster.simToggleHeadlight() }
    Shortcut { sequence: "Up"; onActivated: Cluster.brightness.step(0.05) }
    Shortcut { sequence: "Down"; onActivated: Cluster.brightness.step(-0.05) }
    Shortcut { sequence: "P"; onActivated: Cluster.peakHold.resetAll() }
    Shortcut { sequence: "M"; onActivated: Cluster.peakHold.showMarkers = !Cluster.peakHold.showMarkers }
    Shortcut { sequence: "A"; onActivated: Cluster.shiftAssist.enabled = !Cluster.shiftAssist.enabled }
    Shortcut { sequence: "T"; onActivated: center.messageCenter.toggleTrip() }
    Shortcut { sequence: "R"; onActivated: center.messageCenter.resetTrip() }
    Shortcut { sequence: "F1"; onActivated: help.show() }
    Shortcut { sequence: "F5"; onActivated: Cluster.simToggleLinkLoss() }
    Shortcut { sequence: "F6"; onActivated: Cluster.simToggleSensorFault("coolant") }
    Shortcut { sequence: "F7"; onActivated: Cluster.simToggleImplausible("intakePressure") }
    Shortcut { sequence: "F8"; onActivated: Cluster.simToggleDropout("speed") }
    Shortcut { sequence: "F9"; onActivated: Cluster.simSetScenario(1) }
    Shortcut { sequence: "F10"; onActivated: Cluster.simSetScenario(2) }
    Shortcut { sequence: "F12"; onActivated: Cluster.simClearInjections() }
    Shortcut {
        sequence: "F11"
        onActivated: window.visibility = (window.visibility === Window.FullScreen) ? Window.Windowed : Window.FullScreen
    }
    Shortcut { sequence: "Space"; onActivated: Cluster.startup.active ? Cluster.startup.skip() : Cluster.startup.replay() }
    Shortcut { sequence: StandardKey.Quit; onActivated: Qt.quit() }

    Component.onCompleted: {
        Cluster.startup.start()
        help.show()
    }
}
