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

    ColumnLayout {
        anchors.fill: parent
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
                text: TunerController.guidedPhaseLabel
                color: "#9AA3B2"
                font.pixelSize: 12
            }

            Item { Layout.fillWidth: true }

            Button { text: qsTr("Prev"); onClicked: TunerController.guidedPrev() }
            Button { text: qsTr("Next"); onClicked: TunerController.guidedNext() }
            Button { text: qsTr("Restart"); flat: true; onClicked: TunerController.guidedRestart() }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 14

            Rectangle {
                radius: 10
                color: "#252936"
                border.color: "#D4A359"
                border.width: 1
                Layout.preferredHeight: 50
                Layout.preferredWidth: targetRow.implicitWidth + 24

                RowLayout {
                    id: targetRow
                    anchors.centerIn: parent
                    spacing: 10
                    Text {
                        text: TunerController.guidedPosLabel
                        color: "#F2F4F8"
                        font.pixelSize: 15
                        font.bold: true
                    }
                    NoteLabel {
                        noteBase: TunerController.guidedNoteBase
                        accKey: TunerController.guidedNoteAccKey
                        octave: TunerController.guidedNoteOctave
                        showOctave: true
                        pixelSize: 22
                        textColor: "#D4A359"
                    }
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 4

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
    }
}
