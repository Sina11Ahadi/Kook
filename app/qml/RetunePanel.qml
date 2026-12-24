import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Kook.Backend 1.0

Rectangle {
    id: root
    property bool compact: false

    radius: 14
    color: "#1C1E26"
    border.color: "#2A2D39"
    border.width: 1
    implicitHeight: innerCol.implicitHeight + (compact ? 22 : 28)

    readonly property var presetChoices: TunerController.allPresetChoices

    ColumnLayout {
        id: innerCol
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: root.compact ? 11 : 14
        spacing: 10

        GridLayout {
            Layout.fillWidth: true
            columns: root.compact ? 1 : 2
            columnSpacing: 10
            rowSpacing: 8

            Text {
                Layout.fillWidth: true
                text: qsTr("Retune Changes (%1)").arg(TunerController.retuneDiffCount)
                color: "#EAECEF"
                font.pixelSize: 14
                font.bold: true
            }

            RowLayout {
                Layout.fillWidth: root.compact
                Layout.alignment: root.compact ? Qt.AlignLeft : Qt.AlignRight
                spacing: 8

                Text {
                    text: qsTr("Compare from:")
                    color: "#8C96A8"
                    font.pixelSize: 12
                }

                ComboBox {
                    id: compareCombo
                    Layout.fillWidth: root.compact
                    Layout.preferredWidth: root.compact ? -1 : 210
                    Layout.preferredHeight: root.compact ? 40 : 38
                    model: root.presetChoices.map(function(it) { return it.label; })
                    background: Rectangle {
                        radius: 8
                        color: compareCombo.hovered ? "#2B3040" : "#252936"
                        border.color: compareCombo.activeFocus ? "#D4A359" : "#343A4C"
                        border.width: 1
                    }
                    onActivated: function(idx) {
                        if (idx >= 0 && idx < root.presetChoices.length) {
                            TunerController.compareFromPresetId = root.presetChoices[idx].presetId;
                        }
                    }
                    Component.onCompleted: syncIndex()
                    onModelChanged: syncIndex()
                    function syncIndex() {
                        for (var i = 0; i < root.presetChoices.length; ++i) {
                            if (root.presetChoices[i].presetId === TunerController.compareFromPresetId) {
                                currentIndex = i;
                                return;
                            }
                        }
                        if (root.presetChoices.length > 0) currentIndex = 0;
                    }
                }
            }
        }

        Text {
            visible: TunerController.retuneDiffCount === 0
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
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
                    height: root.compact ? 38 : 36

                    Row {
                        id: chipRow
                        anchors.centerIn: parent
                        spacing: 6
                        layoutDirection: Qt.LeftToRight

                        Text {
                            text: modelData.posLabel
                            color: "#EAECEF"
                            font.pixelSize: 12
                            font.bold: true
                            anchors.verticalCenter: parent.verticalCenter
                        }
                        NoteLabel {
                            noteBase: modelData.fromBase
                            accKey: modelData.fromAccKey
                            showNatural: true
                            pixelSize: 13
                            textColor: "#9AA3B2"
                            anchors.verticalCenter: parent.verticalCenter
                        }
                        Text {
                            text: modelData.direction > 0 ? "↑" : "↓"
                            color: modelData.direction > 0 ? "#4DA3FF" : "#F39C12"
                            font.pixelSize: 14
                            font.bold: true
                            anchors.verticalCenter: parent.verticalCenter
                        }
                        NoteLabel {
                            noteBase: modelData.toBase
                            accKey: modelData.toAccKey
                            showNatural: true
                            pixelSize: 13
                            textColor: "#F2F4F8"
                            anchors.verticalCenter: parent.verticalCenter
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

    Connections {
        target: TunerController
        function onRetuneDiffChanged() { compareCombo.syncIndex(); }
        function onPresetListsChanged() { compareCombo.syncIndex(); }
    }
}
