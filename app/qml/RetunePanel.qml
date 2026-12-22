import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Kook.Backend 1.0

Rectangle {
    id: root
    radius: 14
    color: "#1C1E26"
    border.color: "#2A2D39"
    border.width: 1

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 14
        spacing: 10

        RowLayout {
            Layout.fillWidth: true
            spacing: 10

            Text {
                text: qsTr("Retune Changes (%1)").arg(TunerController.retuneDiffCount)
                color: "#EAECEF"
                font.pixelSize: 14
                font.bold: true
            }

            Item { Layout.fillWidth: true }

            Text {
                text: qsTr("Compare from:")
                color: "#8C96A8"
                font.pixelSize: 12
            }

            ComboBox {
                id: compareCombo
                Layout.preferredWidth: 190
                textRole: "label"
                valueRole: "presetId"
                model: TunerController.allPresetChoices
                onActivated: function(idx) {
                    var item = model[idx];
                    if (item) TunerController.compareFromPresetId = item.presetId;
                }
                Component.onCompleted: syncIndex()
                onModelChanged: syncIndex()
                function syncIndex() {
                    for (var i = 0; i < model.length; ++i) {
                        if (model[i].presetId === TunerController.compareFromPresetId) {
                            currentIndex = i;
                            return;
                        }
                    }
                }
            }
        }

        Text {
            visible: TunerController.retuneDiffCount === 0
            text: qsTr("No retuning needed — all courses match the previous tuning.")
            color: "#2ECC71"
            font.pixelSize: 13
        }

        Flow {
            Layout.fillWidth: true
            spacing: 8
            visible: TunerController.retuneDiffCount > 0

            Repeater {
                model: TunerController.retuneDiffList
                delegate: Rectangle {
                    required property var modelData
                    radius: 8
                    color: "#252936"
                    border.color: modelData.direction > 0 ? "#4DA3FF" : "#F39C12"
                    border.width: 1
                    width: chipRow.implicitWidth + 18
                    height: 36

                    RowLayout {
                        id: chipRow
                        anchors.centerIn: parent
                        spacing: 6

                        Text {
                            text: modelData.posLabel
                            color: "#EAECEF"
                            font.pixelSize: 12
                            font.bold: true
                        }
                        NoteLabel {
                            noteBase: modelData.fromBase
                            accKey: modelData.fromAccKey
                            showNatural: true
                            pixelSize: 13
                            textColor: "#9AA3B2"
                        }
                        Text {
                            text: modelData.direction > 0 ? "↑" : "↓"
                            color: modelData.direction > 0 ? "#4DA3FF" : "#F39C12"
                            font.pixelSize: 14
                            font.bold: true
                        }
                        NoteLabel {
                            noteBase: modelData.toBase
                            accKey: modelData.toAccKey
                            showNatural: true
                            pixelSize: 13
                            textColor: "#F2F4F8"
                        }
                    }

                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: TunerController.toggleLockPosition(modelData.posId)
                    }
                }
            }
        }
    }
}
