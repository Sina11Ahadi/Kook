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
        anchors.margins: 12
        spacing: 8

        RowLayout {
            Layout.fillWidth: true
            spacing: 10

            // Family combo
            ColumnLayout {
                spacing: 2
                Text { text: qsTr("Family"); color: "#8C96A8"; font.pixelSize: 11 }
                ComboBox {
                    id: familyCombo
                    Layout.preferredWidth: 130
                    model: [qsTr("Dastgah"), qsTr("Avaz"), qsTr("Western")]
                    currentIndex: TunerController.familyIndex
                    onActivated: function(idx) { TunerController.familyIndex = idx; }
                }
            }

            // Group (dastgah / avaz / scale type)
            ColumnLayout {
                spacing: 2
                Text { text: qsTr("Dastgah / Key"); color: "#8C96A8"; font.pixelSize: 11 }
                ComboBox {
                    id: groupCombo
                    Layout.preferredWidth: 170
                    textRole: "label"
                    valueRole: "groupId"
                    model: TunerController.groupsForFamily
                    onActivated: function(idx) {
                        var item = model[idx];
                        if (item) TunerController.groupId = item.groupId;
                    }
                    Component.onCompleted: syncIndex()
                    onModelChanged: syncIndex()
                    function syncIndex() {
                        for (var i = 0; i < model.length; ++i) {
                            if (model[i].groupId === TunerController.groupId) {
                                currentIndex = i;
                                return;
                            }
                        }
                    }
                }
            }

            // Tonic combo
            ColumnLayout {
                spacing: 2
                Text { text: qsTr("Tonic"); color: "#8C96A8"; font.pixelSize: 11 }
                ComboBox {
                    id: tonicCombo
                    Layout.preferredWidth: 140
                    textRole: "label"
                    valueRole: "presetId"
                    model: TunerController.tonicsForGroup
                    onActivated: function(idx) {
                        var item = model[idx];
                        if (item) TunerController.presetId = item.presetId;
                    }
                    Component.onCompleted: syncIndex()
                    onModelChanged: syncIndex()
                    function syncIndex() {
                        for (var i = 0; i < model.length; ++i) {
                            if (model[i].presetId === TunerController.presetId) {
                                currentIndex = i;
                                return;
                            }
                        }
                    }
                }
            }

            // Confirmed Gusheh combo (shown when available)
            ColumnLayout {
                visible: TunerController.hasGushehs
                spacing: 2
                Text { text: qsTr("Gusheh"); color: "#8C96A8"; font.pixelSize: 11 }
                ComboBox {
                    id: gushehCombo
                    Layout.preferredWidth: 170
                    textRole: "label"
                    valueRole: "gushehId"
                    model: TunerController.gushehsForGroup
                    onActivated: function(idx) {
                        var item = model[idx];
                        if (item) TunerController.gushehId = item.gushehId;
                    }
                    Component.onCompleted: syncIndex()
                    onModelChanged: syncIndex()
                    function syncIndex() {
                        for (var i = 0; i < model.length; ++i) {
                            if (model[i].gushehId === TunerController.gushehId) {
                                currentIndex = i;
                                return;
                            }
                        }
                    }
                }
            }

            Item { Layout.fillWidth: true }

            Button {
                text: qsTr("Clear marks")
                flat: true
                font.pixelSize: 12
                onClicked: TunerController.clearStatuses()
            }
        }

        // Modal roles summary line
        Text {
            Layout.fillWidth: true
            elide: Text.ElideRight
            text: TunerController.modalInfoText
            color: "#D4A359"
            font.pixelSize: 12
        }
    }

    Connections {
        target: TunerController
        function onPresetSelectionChanged() {
            familyCombo.currentIndex = TunerController.familyIndex;
            groupCombo.syncIndex();
            tonicCombo.syncIndex();
            gushehCombo.syncIndex();
        }
    }
}
