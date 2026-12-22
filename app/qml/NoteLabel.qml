import QtQuick
import Kook.Backend 1.0

Item {
    id: root
    property string noteBase: ""
    property string accKey: "natural"
    property int octave: 4
    property bool showOctave: false
    property bool showNatural: false
    property color textColor: "#F2F4F8"
    property int pixelSize: 40

    implicitWidth: innerRow.implicitWidth
    implicitHeight: Math.max(innerRow.implicitHeight, Math.round(pixelSize * 1.1))
    LayoutMirroring.enabled: false
    LayoutMirroring.childrenInherit: true

    Row {
        id: innerRow
        anchors.centerIn: parent
        spacing: Math.max(3, Math.round(root.pixelSize * 0.12))
        // For Persian solfège (دو ر می), read right-to-left (note then accidental).
        layoutDirection: (AppSettings.isPersian && AppSettings.noteScheme === 0)
                             ? Qt.RightToLeft : Qt.LeftToRight

        Text {
            text: root.noteBase
            color: root.textColor
            font.pixelSize: root.pixelSize
            font.bold: true
            anchors.verticalCenter: parent.verticalCenter
        }

        AccidentalIcon {
            accKey: root.accKey
            strokeColor: root.textColor
            showNatural: root.showNatural
            height: Math.round(root.pixelSize * 0.90)
            width: (root.accKey === "natural" && !root.showNatural)
                       ? 0
                       : Math.round(root.pixelSize * 0.54)
            anchors.verticalCenter: parent.verticalCenter
        }

        Text {
            visible: root.showOctave
            text: root.octave
            color: Qt.rgba(root.textColor.r, root.textColor.g, root.textColor.b, 0.65)
            font.pixelSize: Math.max(11, Math.round(root.pixelSize * 0.40))
            anchors.baseline: undefined
            anchors.bottom: parent.bottom
            anchors.bottomMargin: Math.round(root.pixelSize * 0.12)
        }
    }
}
