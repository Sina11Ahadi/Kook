import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Kook.Backend 1.0

Rectangle {
    id: root
    property bool compact: false
    property bool expanded: true
    signal userToggled()

    radius: 14
    color: "#1C1E26"
    border.color: "#2A2D39"
    border.width: 1
    implicitHeight: innerCol.implicitHeight + (compact ? 20 : 24)

    readonly property var groupItems: TunerController.groupsForFamily
    readonly property var tonicItems: TunerController.tonicsForGroup
    readonly property var gushehItems: TunerController.gushehsForGroup

    ColumnLayout {
        id: innerCol
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: root.compact ? 10 : 12
        spacing: root.compact ? 8 : 10

        // Compact mobile summary bar (tapping expands/collapses the 2-column selector grid)
        RowLayout {
            visible: root.compact
            Layout.fillWidth: true
            spacing: 8

            Column {
                Layout.fillWidth: true
                spacing: 1
                Text {
                    width: parent.width
                    elide: Text.ElideRight
                    text: TunerController.currentPresetTitle
                    color: "#F2F4F8"
                    font.pixelSize: 13
                    font.bold: true
                }
                Text {
                    width: parent.width
                    elide: Text.ElideRight
                    text: TunerController.modalInfoText
                    color: "#D4A359"
                    font.pixelSize: 11
                }
            }

            Rectangle {
                implicitWidth: togglePresetLbl.implicitWidth + 20
                implicitHeight: 32
                radius: 8
                color: root.expanded ? "#2D2518" : "#252936"
                border.color: root.expanded ? "#D4A359" : "#343A4C"
                border.width: 1
                Text {
                    id: togglePresetLbl
                    anchors.centerIn: parent
                    text: root.expanded ? qsTr("Done") : qsTr("Change")
                    color: root.expanded ? "#F5C469" : "#EAECEF"
                    font.pixelSize: 12
                    font.bold: true
                }
                MouseArea {
                    anchors.fill: parent
                    onClicked: {
                        root.userToggled();
                        root.expanded = !root.expanded;
                    }
                }
            }
        }

        // Desktop full horizontal Flow layout
        RowLayout {
            visible: !root.compact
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

                // Confirmed Gusheh combo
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

        // Mobile 2-column responsive selector grid (shown when compact & expanded)
        ColumnLayout {
            visible: root.compact && root.expanded
            Layout.fillWidth: true
            spacing: 8

            GridLayout {
                Layout.fillWidth: true
                columns: 2
                columnSpacing: 8
                rowSpacing: 8

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 3
                    Text {
                        Layout.fillWidth: true
                        horizontalAlignment: (AppSettings.isPersian ? Text.AlignRight : Text.AlignLeft) | Text.AlignAbsolute
                        text: qsTr("Family"); color: "#8C96A8"; font.pixelSize: 11; font.bold: true
                    }
                    ComboBox {
                        id: mFamilyCombo
                        Layout.fillWidth: true
                        Layout.preferredHeight: 40
                        model: [qsTr("Dastgah"), qsTr("Avaz"), qsTr("Western")]
                        currentIndex: TunerController.familyIndex
                        onActivated: function(idx) { TunerController.familyIndex = idx; }
                        background: Rectangle {
                            radius: 8
                            color: mFamilyCombo.pressed ? "#2B3040" : "#252936"
                            border.color: mFamilyCombo.activeFocus ? "#D4A359" : "#343A4C"
                            border.width: 1
                        }
                    }
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 3
                    Text {
                        Layout.fillWidth: true
                        horizontalAlignment: (AppSettings.isPersian ? Text.AlignRight : Text.AlignLeft) | Text.AlignAbsolute
                        text: qsTr("Dastgah / Key"); color: "#8C96A8"; font.pixelSize: 11; font.bold: true
                    }
                    ComboBox {
                        id: mGroupCombo
                        Layout.fillWidth: true
                        Layout.preferredHeight: 40
                        model: root.groupItems.map(function(it) { return it.label; })
                        onActivated: function(idx) {
                            if (idx >= 0 && idx < root.groupItems.length) {
                                TunerController.groupId = root.groupItems[idx].groupId;
                            }
                        }
                        background: Rectangle {
                            radius: 8
                            color: mGroupCombo.pressed ? "#2B3040" : "#252936"
                            border.color: mGroupCombo.activeFocus ? "#D4A359" : "#343A4C"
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

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 3
                    Text {
                        Layout.fillWidth: true
                        horizontalAlignment: (AppSettings.isPersian ? Text.AlignRight : Text.AlignLeft) | Text.AlignAbsolute
                        text: qsTr("Tonic"); color: "#8C96A8"; font.pixelSize: 11; font.bold: true
                    }
                    ComboBox {
                        id: mTonicCombo
                        Layout.fillWidth: true
                        Layout.preferredHeight: 40
                        model: root.tonicItems.map(function(it) { return it.label; })
                        onActivated: function(idx) {
                            if (idx >= 0 && idx < root.tonicItems.length) {
                                TunerController.presetId = root.tonicItems[idx].presetId;
                            }
                        }
                        background: Rectangle {
                            radius: 8
                            color: mTonicCombo.pressed ? "#2B3040" : "#252936"
                            border.color: mTonicCombo.activeFocus ? "#D4A359" : "#343A4C"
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

                ColumnLayout {
                    visible: TunerController.hasGushehs
                    Layout.fillWidth: true
                    spacing: 3
                    Text {
                        Layout.fillWidth: true
                        horizontalAlignment: (AppSettings.isPersian ? Text.AlignRight : Text.AlignLeft) | Text.AlignAbsolute
                        text: qsTr("Gusheh"); color: "#8C96A8"; font.pixelSize: 11; font.bold: true
                    }
                    ComboBox {
                        id: mGushehCombo
                        Layout.fillWidth: true
                        Layout.preferredHeight: 40
                        model: root.gushehItems.map(function(it) { return it.label; })
                        onActivated: function(idx) {
                            if (idx >= 0 && idx < root.gushehItems.length) {
                                TunerController.gushehId = root.gushehItems[idx].gushehId;
                            }
                        }
                        background: Rectangle {
                            radius: 8
                            color: mGushehCombo.pressed ? "#2B3040" : "#252936"
                            border.color: mGushehCombo.activeFocus ? "#D4A359" : "#343A4C"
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

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 36
                radius: 8
                color: "#222632"
                border.color: "#343A4C"
                border.width: 1
                Text {
                    anchors.centerIn: parent
                    text: qsTr("Clear marks")
                    color: "#C7CEDB"
                    font.pixelSize: 12
                }
                MouseArea {
                    anchors.fill: parent
                    onClicked: TunerController.clearStatuses()
                }
            }
        }

        // Modal roles summary line (desktop)
        Text {
            visible: !root.compact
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
            mFamilyCombo.currentIndex = TunerController.familyIndex;
            groupCombo.syncIndex();
            mGroupCombo.syncIndex();
            tonicCombo.syncIndex();
            mTonicCombo.syncIndex();
            gushehCombo.syncIndex();
            mGushehCombo.syncIndex();
        }
        function onPresetListsChanged() {
            groupCombo.syncIndex();
            mGroupCombo.syncIndex();
            tonicCombo.syncIndex();
            mTonicCombo.syncIndex();
            gushehCombo.syncIndex();
            mGushehCombo.syncIndex();
        }
    }
}
