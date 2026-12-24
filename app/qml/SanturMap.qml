import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Kook.Backend 1.0

Rectangle {
    id: root
    property bool compact: false
    property int selectedBridgeCourse: 0

    radius: 16
    color: "#1C1E26"
    border.color: "#2A2D39"
    border.width: 1
    implicitHeight: mapCol.implicitHeight + (compact ? 22 : 32)
    clip: true

    // Keep physical santur layout (left = high/middle steel bridges, right = low brass bridges)
    // and inherit to all children so ←/→ bridge directions always match the real instrument.
    LayoutMirroring.enabled: false
    LayoutMirroring.childrenInherit: true

    ColumnLayout {
        id: mapCol
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: root.compact ? 10 : 16
        spacing: root.compact ? 8 : 10

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            Text {
                text: root.compact ? qsTr("Santur Map") : qsTr("Santur Map (9 Bridges)")
                color: "#EAECEF"
                font.pixelSize: root.compact ? 14 : 15
                font.bold: true
            }

            Item { Layout.fillWidth: true }

            // Tuning status chips
            Row {
                spacing: root.compact ? 8 : 10
                Repeater {
                    model: [
                        { color: "#2ECC71", label: qsTr("In tune") },
                        { color: "#F39C12", label: qsTr("Near") },
                        { color: "#E74C3C", label: qsTr("Off") }
                    ]
                    Row {
                        spacing: 4
                        Rectangle { width: 8; height: 8; radius: 4; color: modelData.color; anchors.verticalCenter: parent.verticalCenter }
                        Text { text: modelData.label; color: "#9AA3B2"; font.pixelSize: root.compact ? 10 : 11 }
                    }
                }
            }
        }

        // Complete guide bar explaining tuning arrows, left/right bridge movement, and modal role dots
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: guideCol.implicitHeight + 12
            radius: 9
            color: "#15171E"
            border.color: "#262A36"
            border.width: 1

            ColumnLayout {
                id: guideCol
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.margins: 6
                spacing: 4

                Flow {
                    Layout.fillWidth: true
                    spacing: root.compact ? 10 : 14

                    Row {
                        spacing: 4
                        Rectangle { width: 7; height: 7; radius: 3.5; color: "#2ECC71"; anchors.verticalCenter: parent.verticalCenter }
                        Text { text: qsTr("✓ In tune (±3¢)"); color: "#AEB7C6"; font.pixelSize: root.compact ? 10 : 11 }
                    }
                    Text { text: qsTr("↑ Flat (tighten)  ↓ Sharp (loosen)"); color: "#F5C469"; font.pixelSize: root.compact ? 10 : 11 }
                    Text { text: qsTr("Bridge: ← move left  → move right"); color: "#CFD8DC"; font.pixelSize: root.compact ? 10 : 11 }
                }

                Flow {
                    visible: TunerController.familyIndex !== 2
                    Layout.fillWidth: true
                    spacing: root.compact ? 10 : 14

                    Text { text: qsTr("Dots:"); color: "#7D8698"; font.pixelSize: root.compact ? 10 : 11; font.bold: true }
                    Row {
                        spacing: 4
                        Rectangle { width: 8; height: 8; radius: 4; color: "#D4A359"; anchors.verticalCenter: parent.verticalCenter }
                        Text { text: qsTr("Shahed"); color: "#D4A359"; font.pixelSize: root.compact ? 10 : 11 }
                    }
                    Row {
                        spacing: 4
                        Rectangle { width: 8; height: 8; radius: 4; color: "#4FC3F7"; anchors.verticalCenter: parent.verticalCenter }
                        Text { text: qsTr("Ist / Tonic"); color: "#4FC3F7"; font.pixelSize: root.compact ? 10 : 11 }
                    }
                    Row {
                        spacing: 4
                        Rectangle { width: 8; height: 8; radius: 4; color: "#CE93D8"; anchors.verticalCenter: parent.verticalCenter }
                        Text { text: qsTr("Moteghayer"); color: "#CE93D8"; font.pixelSize: root.compact ? 10 : 11 }
                    }
                }
            }
        }

        // Column headers matching physical instrument registers
        RowLayout {
            Layout.fillWidth: true
            layoutDirection: Qt.LeftToRight
            spacing: root.compact ? 4 : 6

            Text {
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                horizontalAlignment: Text.AlignHCenter
                text: root.compact ? qsTr("High") : qsTr("High (left of bridge)")
                color: "#90A4AE"
                font.pixelSize: root.compact ? 10 : 11
                font.bold: true
            }
            Text {
                Layout.preferredWidth: root.compact ? 22 : 26
                horizontalAlignment: Text.AlignHCenter
                text: "↔"
                color: "#8D6E45"
                font.pixelSize: 12
                font.bold: true
            }
            Text {
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                horizontalAlignment: Text.AlignHCenter
                text: root.compact ? qsTr("Middle") : qsTr("Middle (white steel)")
                color: "#CFD8DC"
                font.pixelSize: root.compact ? 10 : 11
                font.bold: true
            }
            Item { Layout.preferredWidth: root.compact ? 14 : 18 }
            Text {
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                horizontalAlignment: Text.AlignHCenter
                text: root.compact ? qsTr("Low") : qsTr("Low (yellow brass)")
                color: "#D4A359"
                font.pixelSize: root.compact ? 10 : 11
                font.bold: true
            }
            Item { Layout.preferredWidth: root.compact ? 4 : 6 }
        }

        // Trapezoid frame wrapping the 9 courses
        Item {
            Layout.fillWidth: true
            implicitHeight: coursesCol.implicitHeight + (root.compact ? 14 : 20)

            Canvas {
                anchors.fill: parent
                onWidthChanged: requestPaint()
                onHeightChanged: requestPaint()
                onPaint: {
                    var ctx = getContext("2d");
                    ctx.reset();
                    var w = width;
                    var h = height;
                    var topInset = AppSettings.lowAtBottom ? Math.min(18, w * 0.03) : 0;
                    var botInset = AppSettings.lowAtBottom ? 0 : Math.min(18, w * 0.03);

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
                id: coursesCol
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.margins: root.compact ? 7 : 10
                spacing: root.compact ? 4 : 5

                Repeater {
                    model: 9
                    delegate: RowLayout {
                        id: courseRow
                        readonly property int courseNum: AppSettings.lowAtBottom ? (9 - index) : (index + 1)
                        Layout.fillWidth: true
                        Layout.preferredHeight: root.compact ? 42 : 38
                        layoutDirection: Qt.LeftToRight
                        spacing: root.compact ? 4 : 6

                        // High register (left of left bridge): modelIndex 18..26
                        SanturCell {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            Layout.preferredWidth: 1
                            modelIndex: 18 + (courseRow.courseNum - 1)
                            isBrass: false
                            isHigh: true
                        }

                        // Movable left bridge (kharak) badge — hover tooltip on desktop, tap strip on mobile
                        Rectangle {
                            id: bridgeBadge
                            readonly property int advice: (bridgeTracker.rev >= 0)
                                                          ? TunerController.santurModel.bridgeAdviceForCourse(courseRow.courseNum)
                                                          : 0
                            readonly property double errCents: (bridgeTracker.rev >= 0)
                                                               ? TunerController.santurModel.bridgeErrorForCourse(courseRow.courseNum)
                                                               : 0.0
                            readonly property string message: {
                                if (advice === 1) {
                                    return qsTr("Bridge %1: octave accurate (%2 ¢)")
                                        .arg(courseRow.courseNum)
                                        .arg((errCents >= 0 ? "+" : "") + errCents.toFixed(1));
                                }
                                if (advice === 2) {
                                    return qsTr("Bridge %1: move RIGHT (toward center) — high is sharp (+%2 ¢)")
                                        .arg(courseRow.courseNum)
                                        .arg(errCents.toFixed(1));
                                }
                                if (advice === 3) {
                                    return qsTr("Bridge %1: move LEFT (toward edge) — high is flat (%2 ¢)")
                                        .arg(courseRow.courseNum)
                                        .arg(errCents.toFixed(1));
                                }
                                return qsTr("Bridge %1: strike Middle and High to check placement").arg(courseRow.courseNum);
                            }

                            Layout.preferredWidth: root.compact ? 22 : 26
                            Layout.fillHeight: true
                            Layout.topMargin: 2
                            Layout.bottomMargin: 2
                            radius: 5
                            color: advice === 1 ? "#1E4631"
                                 : (advice === 2 || advice === 3) ? "#4A3516"
                                 : "#362B1F"
                            border.width: root.selectedBridgeCourse === courseRow.courseNum ? 2 : 1
                            border.color: root.selectedBridgeCourse === courseRow.courseNum ? "#D4A359"
                                        : (advice === 1 ? "#2ECC71"
                                        : (advice === 2 || advice === 3) ? "#F39C12"
                                        : "#755C3B")

                            Rectangle {
                                visible: bridgeBadge.advice === 0
                                width: 2
                                height: parent.height - 8
                                radius: 1
                                anchors.centerIn: parent
                                color: "#8D6E45"
                            }

                            Text {
                                visible: bridgeBadge.advice !== 0
                                anchors.centerIn: parent
                                text: bridgeBadge.advice === 1 ? "✓"
                                    : (bridgeBadge.advice === 2 ? "→" : "←")
                                color: bridgeBadge.advice === 1 ? "#2ECC71" : "#F5C469"
                                font.pixelSize: root.compact ? 11 : 13
                                font.bold: true
                            }

                            MouseArea {
                                id: bridgeHover
                                anchors.fill: parent
                                hoverEnabled: true
                                cursorShape: Qt.PointingHandCursor
                                onClicked: {
                                    root.selectedBridgeCourse =
                                        (root.selectedBridgeCourse === courseRow.courseNum) ? 0 : courseRow.courseNum;
                                }
                            }

                            ToolTip.visible: !root.compact && bridgeHover.containsMouse
                            ToolTip.delay: 300
                            ToolTip.text: bridgeBadge.message
                        }

                        // Middle register (white steel): modelIndex 9..17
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
                            Layout.preferredWidth: root.compact ? 14 : 18
                            horizontalAlignment: Text.AlignHCenter
                            text: courseRow.courseNum
                            color: "#8C96A8"
                            font.pixelSize: root.compact ? 10 : 11
                            font.bold: true
                        }

                        // Low register (yellow brass): modelIndex 0..8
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
                            Layout.preferredWidth: root.compact ? 4 : 6
                            Layout.fillHeight: true
                            Layout.topMargin: 2
                            Layout.bottomMargin: 2
                            radius: 3
                            color: "#B58B47"
                        }
                    }
                }
            }
        }

        // Tap-friendly inline bridge status strip (shown when a user taps any ↔ bridge badge)
        Rectangle {
            visible: root.selectedBridgeCourse > 0
            Layout.fillWidth: true
            implicitHeight: bridgeStripText.implicitHeight + 12
            radius: 8
            color: "#15171E"
            border.color: "#D4A359"
            border.width: 1

            Text {
                id: bridgeStripText
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                anchors.margins: 10
                wrapMode: Text.WordWrap
                horizontalAlignment: AppSettings.isPersian ? Text.AlignRight : Text.AlignLeft
                color: "#F5C469"
                font.pixelSize: 12
                text: {
                    var c = root.selectedBridgeCourse;
                    if (c < 1 || c > 9) return "";
                    var adv = (bridgeTracker.rev >= 0) ? TunerController.santurModel.bridgeAdviceForCourse(c) : 0;
                    var err = (bridgeTracker.rev >= 0) ? TunerController.santurModel.bridgeErrorForCourse(c) : 0.0;
                    if (adv === 1) return qsTr("Bridge %1: octave accurate (%2 ¢)").arg(c).arg((err >= 0 ? "+" : "") + err.toFixed(1));
                    if (adv === 2) return qsTr("Bridge %1: move RIGHT (toward center) — high is sharp (+%2 ¢)").arg(c).arg(err.toFixed(1));
                    if (adv === 3) return qsTr("Bridge %1: move LEFT (toward edge) — high is flat (%2 ¢)").arg(c).arg(err.toFixed(1));
                    return qsTr("Bridge %1: strike Middle and High to check placement").arg(c);
                }
            }
        }

        Text {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
            text: root.compact
                  ? qsTr("Tap a position to lock. Tap ↔ to inspect a bridge.")
                  : qsTr("Click any position to lock the target. High notes share the Middle string.")
            color: "#7D8698"
            font.pixelSize: root.compact ? 10 : 11
        }
    }

    component SanturCell: Rectangle {
        id: cell
        property int modelIndex: 0
        property bool isBrass: false
        property bool isHigh: false

        readonly property var rowObj: (bridgeTracker.rev >= 0 && repeaterBridge.count > modelIndex)
                                      ? repeaterBridge.itemAt(modelIndex) : null
        readonly property string posId: rowObj ? rowObj.posId : ""
        readonly property string noteBase: rowObj ? rowObj.noteBase : ""
        readonly property string accKey: rowObj ? rowObj.accKey : "natural"
        readonly property int octave: rowObj ? rowObj.octave : 4
        readonly property int status: rowObj ? rowObj.status : 0
        readonly property double lastCents: rowObj ? rowObj.lastCents : 0.0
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

        // Modal role badge dot (Shahed = gold, Ist = cyan, Moteghayer = purple)
        Rectangle {
            visible: cell.roleTag !== ""
            width: root.compact ? 6 : 7
            height: root.compact ? 6 : 7
            radius: 3.5
            anchors.top: parent.top
            anchors.right: parent.right
            anchors.margins: 3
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
            font.pixelSize: root.compact ? 8 : 9
        }

        NoteLabel {
            anchors.centerIn: parent
            noteBase: cell.noteBase
            accKey: cell.accKey
            octave: cell.octave
            showOctave: false
            textColor: cell.isBrass ? "#F0D298" : "#E8ECF2"
            pixelSize: root.compact ? 13 : 15
        }

        // Tuning direction badge on tested cells (↑ flat / ↓ sharp / ✓ in tune)
        Text {
            visible: cell.status > 0
            anchors.bottom: parent.bottom
            anchors.right: parent.right
            anchors.margins: 2
            text: cell.status === 1 ? "✓" : (cell.lastCents < 0 ? "↑" : "↓")
            color: cell.status === 1 ? "#2ECC71" : (cell.status === 2 ? "#F5C469" : "#FF7675")
            font.pixelSize: root.compact ? 10 : 11
            font.bold: true
        }

        MouseArea {
            id: cellArea
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: {
                if (cell.posId !== "") {
                    TunerController.toggleLockPosition(cell.posId);
                }
            }
        }

        ToolTip.visible: !root.compact && cellArea.containsMouse && cell.posId !== ""
        ToolTip.delay: 350
        ToolTip.text: {
            var parts = [cell.posId + ": " + cell.noteBase + cell.octave];
            if (cell.roleTag === "shahed") parts.push(qsTr("Shahed"));
            else if (cell.roleTag === "ist") parts.push(qsTr("Ist / Tonic"));
            else if (cell.roleTag === "moteghayer") parts.push(qsTr("Moteghayer"));

            if (cell.status === 1) parts.push(qsTr("✓ In tune"));
            else if (cell.status > 1) {
                var c = (cell.lastCents >= 0 ? "+" : "") + cell.lastCents.toFixed(1) + " ¢";
                parts.push(c + (cell.lastCents < 0 ? " ↑" : " ↓"));
            }
            return parts.join("  •  ");
        }
    }

    QtObject {
        id: bridgeTracker
        property int rev: 0
    }

    Connections {
        target: TunerController.santurModel
        function onModelReset() { bridgeTracker.rev += 1; }
        function onBridgeStatusChanged() { bridgeTracker.rev += 1; }
    }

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
                required property double lastCents
                required property bool isActive
                required property bool isLocked
                required property string roleTag
            }
        }
    }
}
