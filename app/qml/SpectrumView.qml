import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Kook.Backend 1.0

Rectangle {
    id: root
    property bool expanded: true
    signal userToggled()

    radius: 14
    color: "#1C1E26"
    border.color: "#2A2D39"
    border.width: 1
    implicitHeight: expanded ? 185 : 46
    clip: true

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 10
        spacing: 6

        RowLayout {
            Layout.fillWidth: true
            Text {
                text: qsTr("Live Spectrum (100 Hz – 5 kHz)")
                color: "#EAECEF"
                font.pixelSize: 13
                font.bold: true
            }
            Text {
                visible: root.expanded && root.width >= 600
                Layout.fillWidth: true
                elide: Text.ElideRight
                text: qsTr("— gold dashed lines = target harmonics")
                color: "#8C96A8"
                font.pixelSize: 11
            }
            Item { Layout.fillWidth: true }
            Rectangle {
                implicitWidth: toggleLbl.implicitWidth + 20
                implicitHeight: 28
                radius: 6
                color: toggleArea.containsMouse ? "#2B3040" : "#222632"
                border.color: "#32384A"
                border.width: 1
                Text {
                    id: toggleLbl
                    anchors.centerIn: parent
                    text: root.expanded ? qsTr("Hide") : qsTr("Show")
                    color: "#C7CEDB"
                    font.pixelSize: 11
                }
                MouseArea {
                    id: toggleArea
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: {
                        root.userToggled();
                        root.expanded = !root.expanded;
                    }
                }
            }
        }

        SpectrumItem {
            id: spectrumItem
            visible: root.expanded
            Layout.fillWidth: true
            Layout.fillHeight: true
            Component.onCompleted: TunerController.setSpectrumItem(spectrumItem)
        }
    }
}
