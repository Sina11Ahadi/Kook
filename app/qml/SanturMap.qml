import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Kook.Backend 1.0

Rectangle {
    id: root
    radius: 16
    color: "#1C1E26"
    border.color: "#2A2D39"
    border.width: 1

    // Keep physical santur layout (left = high/middle steel bridges, right = low brass bridges)
    LayoutMirroring.enabled: false

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 10

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            Text {
                text: qsTr("Santur Map (9 Bridges)")
                color: "#EAECEF"
                font.pixelSize: 15
                font.bold: true
            }

            Item { Layout.fillWidth: true }

            // Legend chips
            Row {
                spacing: 10
                Repeater {
                    model: [
                        { color: "#2ECC71", label: qsTr("In tune") },
                        { color: "#F39C12", label: qsTr("Near") },
                        { color: "#E74C3C", label: qsTr("Off") }
                    ]
                    Row {
                        spacing: 4
                        Rectangle { width: 8; height: 8; radius: 4; color: modelData.color; anchors.verticalCenter: parent.verticalCenter }
                        Text { text: modelData.label; color: "#9AA3B2"; font.pixelSize: 11 }
                    }
                }
            }
        }

        // Column headers matching physical instrument registers
        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            Text {
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                horizontalAlignment: Text.AlignHCenter
                text: qsTr("High (left of bridge)")
                color: "#90A4AE"
                font.pixelSize: 11
                font.bold: true
            }
            Text {
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                horizontalAlignment: Text.AlignHCenter
                text: qsTr("Middle (white steel)")
                color: "#CFD8DC"
                font.pixelSize: 11
                font.bold: true
            }
            Item { Layout.preferredWidth: 18 }
            Text {
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                horizontalAlignment: Text.AlignHCenter
                text: qsTr("Low (yellow brass)")
                color: "#D4A359"
                font.pixelSize: 11
                font.bold: true
            }
        }

        // Trapezoid frame wrapping the 9 courses
        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: 360

            Canvas {
                anchors.fill: parent
                onWidthChanged: requestPaint()
                onHeightChanged: requestPaint()
                onPaint: {
                    var ctx = getContext("2d");
                    ctx.reset();
                    var w = width;
                    var h = height;
                    var inset = AppSettings.lowAtBottom ? Math.min(28, w * 0.05) : 0;
                    var topInset = AppSettings.lowAtBottom ? Math.min(28, w * 0.05) : 0;
                    var botInset = AppSettings.lowAtBottom ? 0 : Math.min(28, w * 0.05);

                    ctx.beginPath();
                    ctx.moveTo(topInset, 2);
                    ctx.lineTo(w - topInset, 2);
                    ctx.lineTo(w - botInset, h - 2);
                    ctx.lineTo(botInset, h - 2);
                    ctx.closePath();
                    ctx.fillStyle = "#221D18";
                    ctx.fill();
                    ctx.strokeStyle = "#4A3A28";
                    ctx.lineWidth = 2;
                    ctx.stroke();
                }
            }

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 10
                spacing: 6

                Repeater {
                    model: 9
                    delegate: RowLayout {
                        id: courseRow
                        readonly property int courseNum: AppSettings.lowAtBottom ? (9 - index) : (index + 1)
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        spacing: 6

                        // Helper to find item index in SanturModel: L=0..8, M=9..17, H=18..26
                        SanturCell {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            Layout.preferredWidth: 1
                            modelIndex: 18 + (courseRow.courseNum - 1)
                            isBrass: false
                            isHigh: true
                        }

                        // Subtle marker representing the left movable bridge separating High and Middle
                        Rectangle {
                            Layout.preferredWidth: 4
                            Layout.fillHeight: true
                            Layout.topMargin: 3
                            Layout.bottomMargin: 3
                            radius: 2
                            color: "#8D6E45"
                        }

                        SanturCell {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            Layout.preferredWidth: 1
                            modelIndex: 9 + (courseRow.courseNum - 1)
                            isBrass: false
                            isHigh: false
                        }

                        // Center gap with course number
                        Text {
                            Layout.preferredWidth: 16
                            horizontalAlignment: Text.AlignHCenter
                            text: courseRow.courseNum
                            color: "#8C96A8"
                            font.pixelSize: 11
                            font.bold: true
                        }

                        SanturCell {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            Layout.preferredWidth: 1
                            modelIndex: (courseRow.courseNum - 1)
                            isBrass: true
                            isHigh: false
                        }

                        // Right bridge marker
                        Rectangle {
                            Layout.preferredWidth: 4
                            Layout.fillHeight: true
                            Layout.topMargin: 3
                            Layout.bottomMargin: 3
                            radius: 2
                            color: "#B58B47"
                        }
                    }
                }
            }
        }

        Text {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            text: qsTr("Click any position to lock the target. High notes share the Middle string.")
            color: "#7D8698"
            font.pixelSize: 11
        }
    }

    component SanturCell: Rectangle {
        id: cell
        property int modelIndex: 0
        property bool isBrass: false
        property bool isHigh: false

        // Read directly from Repeater bridge (re-evaluates on count change or model reset)
        readonly property var rowObj: (bridgeTracker.rev >= 0 && repeaterBridge.count > modelIndex)
                                      ? repeaterBridge.itemAt(modelIndex) : null
        readonly property string posId: rowObj ? rowObj.posId : ""
        readonly property string noteBase: rowObj ? rowObj.noteBase : ""
        readonly property string accKey: rowObj ? rowObj.accKey : "natural"
        readonly property int octave: rowObj ? rowObj.octave : 4
        readonly property int status: rowObj ? rowObj.status : 0
        readonly property bool isActive: rowObj ? rowObj.isActive : false
        readonly property bool isLocked: rowObj ? rowObj.isLocked : false
        readonly property string roleTag: rowObj ? rowObj.roleTag : ""

        radius: 7
        color: {
            if (isActive) return status === 1 ? "#1D4A33" : (status === 2 ? "#4B3818" : "#4D2322");
            if (status === 1) return "#1B3328";
            if (status === 2) return "#362B19";
            if (status === 3) return "#381F1F";
            return isBrass ? "#2A241C" : (isHigh ? "#1E222C" : "#242834");
        }
        border.width: (isLocked || isActive) ? 2 : 1
        border.color: {
            if (isLocked) return "#D4A359";
            if (isActive) return status === 1 ? "#2ECC71" : (status === 2 ? "#F39C12" : "#E74C3C");
            if (status === 1) return "#2ECC71";
            if (status === 2) return "#B87D1D";
            if (status === 3) return "#B83B32";
            return isBrass ? "#5C492B" : "#373D4F";
        }

        // Role badge dot (Shahed = gold, Ist = cyan, Moteghayer = purple)
        Rectangle {
            visible: cell.roleTag !== ""
            width: 6
            height: 6
            radius: 3
            anchors.top: parent.top
            anchors.right: parent.right
            anchors.margins: 4
            color: cell.roleTag === "shahed" ? "#D4A359"
                 : (cell.roleTag === "ist" ? "#4FC3F7" : "#CE93D8")
        }

        // Faint position id tag
        Text {
            anchors.top: parent.top
            anchors.left: parent.left
            anchors.margins: 3
            text: cell.posId
            color: "#768094"
            font.pixelSize: 9
        }

        NoteLabel {
            anchors.centerIn: parent
            noteBase: cell.noteBase
            accKey: cell.accKey
            octave: cell.octave
            showOctave: false
            textColor: cell.isBrass ? "#F0D298" : "#E8ECF2"
            pixelSize: 15
        }

        MouseArea {
            anchors.fill: parent
            cursorShape: Qt.PointingHandCursor
            onClicked: {
                if (cell.posId !== "") {
                    TunerController.toggleLockPosition(cell.posId);
                }
            }
        }
    }

    QtObject {
        id: bridgeTracker
        property int rev: 0
    }

    Connections {
        target: TunerController.santurModel
        function onModelReset() { bridgeTracker.rev += 1; }
    }

    // Invisible bridge Repeater exposing SanturModel roles cleanly by index
    Item {
        visible: false
        Repeater {
            id: repeaterBridge
            model: TunerController.santurModel
            delegate: Item {
                required property string posId
                required property string noteBase
                required property string accKey
                required property int octave
                required property int status
                required property bool isActive
                required property bool isLocked
                required property string roleTag
            }
        }
    }
}
