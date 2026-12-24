import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Kook.Backend 1.0

Rectangle {
    id: root
    radius: 14
    color: "#1C1E26"
    border.color: "#384152"
    border.width: 1
    implicitHeight: innerCol.implicitHeight + 28
    clip: true

    ColumnLayout {
        id: innerCol
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: 14
        spacing: 10

        RowLayout {
            Layout.fillWidth: true
            spacing: 10

            Text {
                text: qsTr("Guided Tuning — %1 / %2")
                    .arg(TunerController.guidedStepIndex + 1)
                    .arg(TunerController.guidedTotalSteps)
                color: "#D4A359"
                font.pixelSize: 14
                font.bold: true
            }

            Text {
                Layout.fillWidth: true
                elide: Text.ElideRight
                text: TunerController.guidedPhaseLabel
                color: "#9AA3B2"
                font.pixelSize: 12
            }

            Row {
                spacing: 6
                Rectangle {
                    implicitWidth: prevLbl.implicitWidth + 22
                    implicitHeight: 32
                    radius: 7
                    color: prevArea.containsMouse ? "#2E3342" : "#222632"
                    border.color: "#363C4E"
                    border.width: 1
                    Text { id: prevLbl; anchors.centerIn: parent; text: qsTr("Prev"); color: "#EAECEF"; font.pixelSize: 12 }
                    MouseArea { id: prevArea; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor; onClicked: TunerController.guidedPrev() }
                }
                Rectangle {
                    implicitWidth: nextLbl.implicitWidth + 22
                    implicitHeight: 32
                    radius: 7
                    color: nextArea.containsMouse ? "#3C311E" : "#2D2518"
                    border.color: "#D4A359"
                    border.width: 1
                    Text { id: nextLbl; anchors.centerIn: parent; text: qsTr("Next"); color: "#F5C469"; font.pixelSize: 12; font.bold: true }
                    MouseArea { id: nextArea; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor; onClicked: TunerController.guidedNext() }
                }
                Rectangle {
                    implicitWidth: restartLbl.implicitWidth + 22
                    implicitHeight: 32
                    radius: 7
                    color: restartArea.containsMouse ? "#2E3342" : "transparent"
                    border.color: "#363C4E"
                    border.width: 1
                    Text { id: restartLbl; anchors.centerIn: parent; text: qsTr("Restart"); color: "#9AA3B2"; font.pixelSize: 12 }
                    MouseArea { id: restartArea; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor; onClicked: TunerController.guidedRestart() }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 14

            Rectangle {
                radius: 10
                color: "#252936"
                border.color: "#D4A359"
                border.width: 1
                Layout.preferredHeight: 52
                Layout.preferredWidth: Math.max(120, targetRow.implicitWidth + 28)

                Row {
                    id: targetRow
                    anchors.centerIn: parent
                    spacing: 12
                    Text {
                        text: TunerController.guidedPosLabel
                        color: "#F2F4F8"
                        font.pixelSize: 15
                        font.bold: true
                        anchors.verticalCenter: parent.verticalCenter
                    }
                    NoteLabel {
                        noteBase: TunerController.guidedNoteBase
                        accKey: TunerController.guidedNoteAccKey
                        octave: TunerController.guidedNoteOctave
                        showOctave: true
                        pixelSize: 22
                        textColor: "#D4A359"
                        anchors.verticalCenter: parent.verticalCenter
                    }
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 6

                ProgressBar {
                    Layout.fillWidth: true
                    from: 0
                    to: 1
                    value: TunerController.guidedHoldProgress
                }

                Text {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    text: TunerController.guidedIsBridgeCheck
                          ? TunerController.bridgeAdviceText
                          : qsTr("Hold the note within ±3 ¢ for 1 second to auto-advance.")
                    color: {
                        if (!TunerController.guidedIsBridgeCheck) return "#9AA3B2";
                        if (TunerController.bridgeAdviceCode === 1) return "#2ECC71";
                        if (TunerController.bridgeAdviceCode === 2 || TunerController.bridgeAdviceCode === 3) return "#F39C12";
                        return "#9AA3B2";
                    }
                    font.pixelSize: 12
                }
            }
        }

        // Persistent checkpoint bar
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: cpRow.implicitHeight + 14
            radius: 9
            color: "#15171E"
            border.color: TunerController.hasGuidedCheckpoint ? "#4A3E25" : "#262A36"
            border.width: 1

            RowLayout {
                id: cpRow
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                anchors.leftMargin: 12
                anchors.rightMargin: 10
                spacing: 8

                Rectangle {
                    width: 8
                    height: 8
                    radius: 4
                    color: TunerController.hasGuidedCheckpoint ? "#D4A359" : "#4A5062"
                }

                Text {
                    Layout.fillWidth: true
                    elide: Text.ElideRight
                    text: TunerController.hasGuidedCheckpoint
                          ? qsTr("Checkpoint: %1").arg(TunerController.guidedCheckpointSummary)
                          : qsTr("Checkpoint: auto-saves as you advance")
                    color: TunerController.hasGuidedCheckpoint ? "#E3CFA2" : "#8C96A8"
                    font.pixelSize: 12
                }

                Rectangle {
                    visible: TunerController.canResumeGuidedCheckpoint
                    implicitWidth: resumeLbl.implicitWidth + 20
                    implicitHeight: 28
                    radius: 6
                    color: resumeArea.containsMouse ? "#3C311E" : "#2D2518"
                    border.color: "#D4A359"
                    border.width: 1
                    Text { id: resumeLbl; anchors.centerIn: parent; text: qsTr("Resume"); color: "#F5C469"; font.pixelSize: 11; font.bold: true }
                    MouseArea { id: resumeArea; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor; onClicked: TunerController.resumeGuidedCheckpoint() }
                }

                Rectangle {
                    implicitWidth: saveLbl.implicitWidth + 20
                    implicitHeight: 28
                    radius: 6
                    color: saveArea.containsMouse ? "#2E3342" : "#222632"
                    border.color: "#363C4E"
                    border.width: 1
                    Text { id: saveLbl; anchors.centerIn: parent; text: qsTr("Save checkpoint"); color: "#EAECEF"; font.pixelSize: 11 }
                    MouseArea { id: saveArea; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor; onClicked: TunerController.saveGuidedCheckpoint() }
                }
            }
        }
    }
}
