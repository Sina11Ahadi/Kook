import QtQuick
import QtQuick.Layouts

RowLayout {
    id: root
    property string noteBase: ""
    property string accKey: "natural"
    property int octave: 4
    property bool showOctave: false
    property bool showNatural: false
    property color textColor: "#F2F4F8"
    property int pixelSize: 40

    spacing: Math.max(2, Math.round(pixelSize * 0.08))
    // Keep note name + accidental + octave in a consistent visual reading order
    LayoutMirroring.enabled: false

    Text {
        text: root.noteBase
        color: root.textColor
        font.pixelSize: root.pixelSize
        font.bold: true
        verticalAlignment: Text.AlignVCenter
    }

    AccidentalIcon {
        accKey: root.accKey
        strokeColor: root.textColor
        showNatural: root.showNatural
        Layout.preferredHeight: Math.round(root.pixelSize * 0.92)
        Layout.preferredWidth: (root.accKey === "natural" && !root.showNatural)
                                   ? 0
                                   : Math.round(root.pixelSize * 0.56)
        Layout.alignment: Qt.AlignVCenter
    }

    Text {
        visible: root.showOctave
        text: root.octave
        color: Qt.rgba(root.textColor.r, root.textColor.g, root.textColor.b, 0.65)
        font.pixelSize: Math.max(11, Math.round(root.pixelSize * 0.42))
        Layout.alignment: Qt.AlignBottom
        Layout.bottomMargin: Math.round(root.pixelSize * 0.14)
    }
}
