import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Kook.Backend 1.0

Rectangle {
    id: root
    property bool expanded: true

    radius: 14
    color: "#1C1E26"
    border.color: "#2A2D39"
    border.width: 1

    Layout.preferredHeight: expanded ? 185 : 42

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
                visible: root.expanded
                text: qsTr("— gold dashed lines = target harmonics")
                color: "#8C96A8"
                font.pixelSize: 11
            }
            Item { Layout.fillWidth: true }
            ToolButton {
                text: root.expanded ? qsTr("Hide") : qsTr("Show")
                onClicked: root.expanded = !root.expanded
                font.pixelSize: 12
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
