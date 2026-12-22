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
    implicitHeight: innerCol.implicitHeight + 24

    readonly property var groupItems: TunerController.groupsForFamily
    readonly property var tonicItems: TunerController.tonicsForGroup
    readonly property var gushehItems: TunerController.gushehsForGroup

    ColumnLayout {
        id: innerCol
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: 12
        spacing: 10

        RowLayout {
            Layout.fillWidth: true
            spacing: 12

            Flow {
                Layout.fillWidth: true
                spacing: 12

                // Family combo
                Column {
                    width: 136
                    spacing: 4
                    Text {
                        width: parent.width
                        horizontalAlignment: (AppSettings.isPersian ? Text.AlignRight : Text.AlignLeft) | Text.AlignAbsolute
                        text: qsTr("Family"); color: "#8C96A8"; font.pixelSize: 11; font.bold: true
                    }
                    ComboBox {
                        id: familyCombo
                        width: parent.width
                        height: 38
                        model: [qsTr("Dastgah"), qsTr("Avaz"), qsTr("Western")]
                        currentIndex: TunerController.familyIndex
                        onActivated: function(idx) { TunerController.familyIndex = idx; }
                        background: Rectangle {
                            radius: 8
                            color: familyCombo.hovered ? "#2B3040" : "#252936"
                            border.color: familyCombo.activeFocus ? "#D4A359" : "#343A4C"
                            border.width: 1
                        }
                    }
                }

                // Group (dastgah / avaz / scale type)
                Column {
                    width: 185
                    spacing: 4
                    Text {
                        width: parent.width
                        horizontalAlignment: (AppSettings.isPersian ? Text.AlignRight : Text.AlignLeft) | Text.AlignAbsolute
                        text: qsTr("Dastgah / Key"); color: "#8C96A8"; font.pixelSize: 11; font.bold: true
                    }
                    ComboBox {
                        id: groupCombo
                        width: parent.width
                        height: 38
                        model: root.groupItems.map(function(it) { return it.label; })
                        onActivated: function(idx) {
                            if (idx >= 0 && idx < root.groupItems.length) {
                                TunerController.groupId = root.groupItems[idx].groupId;
                            }
                        }
                        background: Rectangle {
                            radius: 8
                            color: groupCombo.hovered ? "#2B3040" : "#252936"
                            border.color: groupCombo.activeFocus ? "#D4A359" : "#343A4C"
                            border.width: 1
                        }
                        Component.onCompleted: syncIndex()
                        onModelChanged: syncIndex()
                        function syncIndex() {
                            for (var i = 0; i < root.groupItems.length; ++i) {
                                if (root.groupItems[i].groupId === TunerController.groupId) {
                                    currentIndex = i;
                                    return;
                                }
                            }
                            if (root.groupItems.length > 0) currentIndex = 0;
                        }
                    }
                }

                // Tonic combo
                Column {
                    width: 148
                    spacing: 4
                    Text {
                        width: parent.width
                        horizontalAlignment: (AppSettings.isPersian ? Text.AlignRight : Text.AlignLeft) | Text.AlignAbsolute
                        text: qsTr("Tonic"); color: "#8C96A8"; font.pixelSize: 11; font.bold: true
                    }
                    ComboBox {
                        id: tonicCombo
                        width: parent.width
                        height: 38
                        model: root.tonicItems.map(function(it) { return it.label; })
                        onActivated: function(idx) {
                            if (idx >= 0 && idx < root.tonicItems.length) {
                                TunerController.presetId = root.tonicItems[idx].presetId;
                            }
                        }
                        background: Rectangle {
                            radius: 8
                            color: tonicCombo.hovered ? "#2B3040" : "#252936"
                            border.color: tonicCombo.activeFocus ? "#D4A359" : "#343A4C"
                            border.width: 1
                        }
                        Component.onCompleted: syncIndex()
                        onModelChanged: syncIndex()
                        function syncIndex() {
                            for (var i = 0; i < root.tonicItems.length; ++i) {
                                if (root.tonicItems[i].presetId === TunerController.presetId) {
                                    currentIndex = i;
                                    return;
                                }
                            }
                            if (root.tonicItems.length > 0) currentIndex = 0;
                        }
                    }
                }

                // Confirmed Gusheh combo (shown when available)
                Column {
                    visible: TunerController.hasGushehs
                    width: 176
                    spacing: 4
                    Text {
                        width: parent.width
                        horizontalAlignment: (AppSettings.isPersian ? Text.AlignRight : Text.AlignLeft) | Text.AlignAbsolute
                        text: qsTr("Gusheh"); color: "#8C96A8"; font.pixelSize: 11; font.bold: true
                    }
                    ComboBox {
                        id: gushehCombo
                        width: parent.width
                        height: 38
                        model: root.gushehItems.map(function(it) { return it.label; })
                        onActivated: function(idx) {
                            if (idx >= 0 && idx < root.gushehItems.length) {
                                TunerController.gushehId = root.gushehItems[idx].gushehId;
                            }
                        }
                        background: Rectangle {
                            radius: 8
                            color: gushehCombo.hovered ? "#2B3040" : "#252936"
                            border.color: gushehCombo.activeFocus ? "#D4A359" : "#343A4C"
                            border.width: 1
                        }
                        Component.onCompleted: syncIndex()
                        onModelChanged: syncIndex()
                        function syncIndex() {
                            for (var i = 0; i < root.gushehItems.length; ++i) {
                                if (root.gushehItems[i].gushehId === TunerController.gushehId) {
                                    currentIndex = i;
                                    return;
                                }
                            }
                            if (root.gushehItems.length > 0) currentIndex = 0;
                        }
                    }
                }
            }

            // Clear marks pill button aligned cleanly to the bottom of the selectors
            Rectangle {
                Layout.alignment: Qt.AlignBottom
                Layout.bottomMargin: 2
                implicitWidth: clearLbl.implicitWidth + 24
                implicitHeight: 36
                radius: 8
                color: clearArea.containsMouse ? "#2B3040" : "#222632"
                border.color: "#343A4C"
                border.width: 1

                Text {
                    id: clearLbl
                    anchors.centerIn: parent
                    text: qsTr("Clear marks")
                    color: "#C7CEDB"
                    font.pixelSize: 12
                }
                MouseArea {
                    id: clearArea
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: TunerController.clearStatuses()
                }
            }
        }

        // Modal roles summary line
        Text {
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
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
        function onPresetListsChanged() {
            groupCombo.syncIndex();
            tonicCombo.syncIndex();
            gushehCombo.syncIndex();
        }
    }
}
