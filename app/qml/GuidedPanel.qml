import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Kook.Backend 1.0

Rectangle {
    id: root
    property bool compact: false

    radius: 14
    color: "#1C1E26"
    border.color: "#384152"
    border.width: 1
    implicitHeight: innerCol.implicitHeight + (compact ? 22 : 28)
    clip: true

    ColumnLayout {
        id: innerCol
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: root.compact ? 11 : 14
        spacing: root.compact ? 8 : 10

        Flow {
            Layout.fillWidth: true
            spacing: 8

            Column {
                spacing: 2
                Text {
                    text: qsTr("Guided Tuning — %1 / %2")
                        .arg(TunerController.guidedStepIndex + 1)
                        .arg(TunerController.guidedTotalSteps)
                    color: "#D4A359"
                    font.pixelSize: root.compact ? 13 : 14
                    font.bold: true
                }
                Text {
                    text: TunerController.guidedPhaseLabel
                    color: "#9AA3B2"
                    font.pixelSize: 11
                }
            }

            Row {
                spacing: 6
                Rectangle {
                    implicitWidth: prevLbl.implicitWidth + (root.compact ? 18 : 22)
                    implicitHeight: root.compact ? 34 : 32
                    radius: 7
                    color: prevArea.containsMouse ? "#2E3342" : "#222632"
                    border.color: "#363C4E"
                    border.width: 1
                    Text { id: prevLbl; anchors.centerIn: parent; text: qsTr("Prev"); color: "#EAECEF"; font.pixelSize: 12 }
                    MouseArea { id: prevArea; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor; onClicked: TunerController.guidedPrev() }
                }
                Rectangle {
                    implicitWidth: nextLbl.implicitWidth + (root.compact ? 18 : 22)
                    implicitHeight: root.compact ? 34 : 32
                    radius: 7
                    color: nextArea.containsMouse ? "#3C311E" : "#2D2518"
                    border.color: "#D4A359"
                    border.width: 1
                    Text { id: nextLbl; anchors.centerIn: parent; text: qsTr("Next"); color: "#F5C469"; font.pixelSize: 12; font.bold: true }
                    MouseArea { id: nextArea; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor; onClicked: TunerController.guidedNext() }
                }
                Rectangle {
                    implicitWidth: restartLbl.implicitWidth + (root.compact ? 16 : 22)
                    implicitHeight: root.compact ? 34 : 32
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
            spacing: root.compact ? 10 : 14

            Rectangle {
                radius: 10
                color: "#252936"
                border.color: "#D4A359"
                border.width: 1
                Layout.preferredHeight: root.compact ? 48 : 52
                Layout.preferredWidth: Math.max(root.compact ? 100 : 120, targetRow.implicitWidth + 24)

                Row {
                    id: targetRow
                    anchors.centerIn: parent
                    spacing: root.compact ? 8 : 12
                    Text {
                        text: TunerController.guidedPosLabel
                        color: "#F2F4F8"
                        font.pixelSize: root.compact ? 13 : 15
                        font.bold: true
                        anchors.verticalCenter: parent.verticalCenter
                    }
                    NoteLabel {
                        noteBase: TunerController.guidedNoteBase
                        accKey: TunerController.guidedNoteAccKey
                        octave: TunerController.guidedNoteOctave
                        showOctave: true
                        pixelSize: root.compact ? 19 : 22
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
                          : qsTr("Accumulate ~1 s within ±3 ¢ (across one or more strikes) to auto-advance.")
                    color: {
                        if (!TunerController.guidedIsBridgeCheck) return "#9AA3B2";
                        if (TunerController.bridgeAdviceCode === 1) return "#2ECC71";
                        if (TunerController.bridgeAdviceCode === 2 || TunerController.bridgeAdviceCode === 3) return "#F39C12";
                        return "#9AA3B2";
                    }
                    font.pixelSize: root.compact ? 11 : 12
                }
            }
        }

        // Persistent checkpoint bar (wraps cleanly on mobile)
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: cpCol.implicitHeight + 14
            radius: 9
            color: "#15171E"
            border.color: TunerController.hasGuidedCheckpoint ? "#4A3E25" : "#262A36"
            border.width: 1

            GridLayout {
                id: cpCol
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                anchors.leftMargin: 10
                anchors.rightMargin: 10
                columns: root.compact ? 1 : 2
                columnSpacing: 8
                rowSpacing: 6

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8

                    Rectangle {
                        width: 8
                        height: 8
                        radius: 4
                        color: TunerController.hasGuidedCheckpoint ? "#D4A359" : "#4A5062"
                    }

                    Text {
                        Layout.fillWidth: true
                        elide: root.compact ? Text.ElideNone : Text.ElideRight
                        wrapMode: root.compact ? Text.WordWrap : Text.NoWrap
                        text: TunerController.hasGuidedCheckpoint
                              ? qsTr("Checkpoint: %1").arg(TunerController.guidedCheckpointSummary)
                              : qsTr("Checkpoint: auto-saves as you advance")
                        color: TunerController.hasGuidedCheckpoint ? "#E3CFA2" : "#8C96A8"
                        font.pixelSize: root.compact ? 11 : 12
                    }
                }

                Row {
                    Layout.alignment: root.compact ? Qt.AlignLeft : Qt.AlignRight
                    spacing: 6

                    Rectangle {
                        visible: TunerController.canResumeGuidedCheckpoint
                        implicitWidth: resumeLbl.implicitWidth + 18
                        implicitHeight: root.compact ? 32 : 28
                        radius: 6
                        color: resumeArea.containsMouse ? "#3C311E" : "#2D2518"
                        border.color: "#D4A359"
                        border.width: 1
                        Text { id: resumeLbl; anchors.centerIn: parent; text: qsTr("Resume"); color: "#F5C469"; font.pixelSize: 11; font.bold: true }
                        MouseArea { id: resumeArea; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor; onClicked: TunerController.resumeGuidedCheckpoint() }
                    }

                    Rectangle {
                        implicitWidth: saveLbl.implicitWidth + 18
                        implicitHeight: root.compact ? 32 : 28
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
}
