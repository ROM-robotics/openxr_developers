import QtQuick 2.12
import QtQuick.Controls 2.5
import QtQuick.Layouts 1.12

Rectangle {
    anchors.fill: parent
    color: "#202631"

    implicitWidth: 360
    implicitHeight: 420
    Layout.minimumWidth: 280
    Layout.minimumHeight: 360

    ScrollView {
        id: scrollView
        objectName: "statusScroll"
        anchors.fill: parent
        clip: true
        contentWidth: availableWidth
        contentHeight: content.implicitHeight + 32
        ScrollBar.vertical.policy: ScrollBar.AsNeeded

        ColumnLayout {
            id: content
            x: 16
            y: 16
            width: Math.max(0, scrollView.availableWidth - 32)
            spacing: 12

            Label {
                text: "Gazebo OpenXR"
                color: "white"
                font.pixelSize: 22
                font.bold: true
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 8

                Label {
                    text: "VRRobotics | Meta Quest | WiVRn"
                    color: "#a0aec0"
                    font.pixelSize: 13
                    Layout.fillWidth: true
                    elide: Text.ElideRight
                }

                Rectangle {
                    objectName: "modeIndicator"
                    implicitWidth: modeLabel.implicitWidth + 16
                    implicitHeight: modeLabel.implicitHeight + 4
                    radius: height / 2
                    color: "#58a6ff"
                    Label {
                        id: modeLabel
                        anchors.centerIn: parent
                        text: GazeboOpenXR.mode
                        color: "#0d1117"
                        font.pixelSize: 11
                        font.bold: true
                    }
                }
            }

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 1
                color: "#475569"
            }

            Label {
                objectName: "runtimeStatus"
                text: GazeboOpenXR.status
                color: "#4ade80"
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }

            Button {
                objectName: "runtimeButton"
                text: "Check OpenXR Runtime"
                Layout.fillWidth: true

                onClicked: GazeboOpenXR.CheckRuntime()
            }

            Button {
                objectName: "startButton"
                text: "Start VR Session"
                Layout.fillWidth: true

                onClicked: GazeboOpenXR.StartVR()
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 8

                Button {
                    objectName: "stopButton"
                    text: "Stop VR Session"
                    Layout.fillWidth: true

                    onClicked: GazeboOpenXR.StopVR()
                }

                Button {
                    objectName: "recenterButton"
                    text: "Recenter VR View"
                    Layout.fillWidth: true

                    onClicked: GazeboOpenXR.RecenterVR()
                }
            }

            Button {
                objectName: "reloadBindingsButton"
                text: "Reload Bindings"
                Layout.fillWidth: true

                onClicked: GazeboOpenXR.ReloadBindings()
            }

            Button {
                objectName: "renderDiagnosticButton"
                text: "Test Stereo Rendering"
                Layout.fillWidth: true

                onClicked: GazeboOpenXR.TestStereoRendering()
            }

            Button {
                objectName: "startContinuousButton"
                text: "Start Continuous Test"
                Layout.fillWidth: true

                onClicked: GazeboOpenXR.StartContinuousTest()
            }

            Button {
                objectName: "stopContinuousButton"
                text: "Stop Continuous Test"
                Layout.fillWidth: true

                onClicked: GazeboOpenXR.StopContinuousTest()
            }

            ColumnLayout {
                id: calibrationPanel
                Layout.fillWidth: true
                spacing: 8

                property string state: "idle"
                property string instruction: "Press AutoCalibration to begin"
                property string phase: ""
                property int stepNumber: 0
                property int totalSteps: 24
                property int seconds: 0
                property int duration: 10
                property string reportPath: ""

                Label {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    text: "Calibration holds take about 3 minutes 45 seconds, plus movement time. Do not force 90-degree head poses or 0.2-metre movements; cancel if unsafe. Restart after an OpenXR recenter."
                    color: "#fbbf24"
                }

                Button {
                    id: autoCalibrationButton
                    objectName: "autoCalibrationButton"
                    text: "AutoCalibration"
                    Layout.fillWidth: true
                    enabled: calibrationPanel.state !== "recording" &&
                             calibrationPanel.state !== "instruction"
                    onClicked: GazeboOpenXR.calibirateQuest()
                }

                Label {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    text: calibrationPanel.instruction
                    color: "white"
                }

                Label {
                    Layout.fillWidth: true
                    font.bold: true
                    text: "Phase: " + calibrationPanel.phase +
                          " | State: " + calibrationPanel.stepNumber +
                          "/" + calibrationPanel.totalSteps
                    color: "white"
                }

                Label {
                    Layout.fillWidth: true
                    font.pixelSize: 20
                    font.bold: true
                    text: "Count UP: " + calibrationPanel.seconds +
                          " / " + calibrationPanel.duration + " sec"
                    color: "white"
                }

                RowLayout {
                    Layout.fillWidth: true
                    Button {
                        text: "READY - Start hold"
                        enabled: calibrationPanel.state === "instruction"
                        onClicked: GazeboOpenXR.calibrationReady()
                    }
                    Button {
                        text: "CANCEL"
                        enabled: calibrationPanel.state === "instruction" ||
                                 calibrationPanel.state === "recording"
                        onClicked: GazeboOpenXR.calibrationCancel()
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    height: 34
                    radius: 5
                    color: calibrationPanel.state === "success" ? "#16803c" :
                           calibrationPanel.state === "failed" ? "#b91c1c" :
                           calibrationPanel.state === "cancelled" ? "#666666" : "#4b5563"
                    Label {
                        anchors.centerIn: parent
                        color: "white"
                        font.bold: true
                        text: calibrationPanel.state === "success" ? "CALIBRATION SUCCESS" :
                              calibrationPanel.state === "failed" ? "CALIBRATION FAILED" :
                              calibrationPanel.state === "recording" ? "RECORDING" :
                              calibrationPanel.state === "instruction" ? "WAITING FOR READY" :
                              calibrationPanel.state.toUpperCase()
                    }
                }

                Label {
                    Layout.fillWidth: true
                    wrapMode: Text.WrapAnywhere
                    visible: calibrationPanel.reportPath.length > 0
                    text: "Calibration data: " + calibrationPanel.reportPath
                    color: "white"
                }

                Timer {
                    interval: 250
                    repeat: true
                    running: true
                    onTriggered: {
                        GazeboOpenXR.calibrationUiTick()
                        calibrationPanel.state = GazeboOpenXR.calibrationStatus()
                        calibrationPanel.instruction = GazeboOpenXR.calibrationInstruction()
                        calibrationPanel.phase = GazeboOpenXR.calibrationPhase()
                        calibrationPanel.stepNumber = GazeboOpenXR.calibrationStateNumber()
                        calibrationPanel.seconds = GazeboOpenXR.calibrationSeconds()
                        calibrationPanel.duration = GazeboOpenXR.calibrationDuration()
                        calibrationPanel.reportPath = GazeboOpenXR.calibrationReportPath()
                    }
                }
            }
        }
    }
}
