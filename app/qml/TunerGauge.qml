import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Kook.Backend 1.0

Rectangle {
    id: root
    property bool compact: false

    radius: 16
    color: "#1C1E26"
    border.color: statusBorderColor
    border.width: TunerController.hasSignal ? 1.5 : 1
    implicitHeight: gaugeCol.implicitHeight + (compact ? 24 : 36)
    clip: true

    readonly property color accentColor: {
        if (!TunerController.hasSignal) return "#D4A359";
        if (TunerController.tuningState === 1) return "#2ECC71";
        if (TunerController.tuningState === 2) return "#F39C12";
        return "#E74C3C";
    }
    readonly property color statusBorderColor: TunerController.hasSignal
                                               ? Qt.rgba(accentColor.r, accentColor.g, accentColor.b, 0.55)
                                               : "#2A2D39"

    ColumnLayout {
        id: gaugeCol
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: root.compact ? 12 : 18
        spacing: root.compact ? 8 : 12

        // Position badge + Lock indicator + Reference tone controls
        RowLayout {
            Layout.fillWidth: true
            spacing: 6

            Rectangle {
                radius: 8
                color: TunerController.hasSignal ? "#252936" : "#222530"
                border.color: TunerController.isAmbiguous ? "#F39C12" : "#303444"
                border.width: 1
                Layout.preferredHeight: 32
                Layout.preferredWidth: posRow.implicitWidth + (root.compact ? 14 : 20)

                Row {
                    id: posRow
                    anchors.centerIn: parent
                    spacing: 5
                    Text {
                        text: {
                            if (TunerController.lockedPosId !== "") {
                                return qsTr("Locked: %1").arg(TunerController.lockedPosLabel);
                            }
                            if (TunerController.hasSignal && TunerController.matchedPosLabel !== "") {
                                return TunerController.matchedPosLabel;
                            }
                            return qsTr("Strike a string");
                        }
                        color: TunerController.hasSignal ? "#F2F4F8" : "#9AA3B2"
                        font.pixelSize: root.compact ? 12 : 13
                        font.bold: true
                    }
                    Text {
                        visible: TunerController.isHolding
                        text: qsTr("(hold)")
                        color: "#9AA3B2"
                        font.pixelSize: 11
                        anchors.verticalCenter: parent.verticalCenter
                    }
                }
            }

            Rectangle {
                visible: TunerController.lockedPosId !== "" && TunerController.activeMode !== 1
                implicitWidth: unlockLbl.implicitWidth + 14
                implicitHeight: 30
                radius: 7
                color: unlockArea.containsMouse ? "#32384A" : "#252936"
                border.color: "#3A4052"
                border.width: 1
                Text { id: unlockLbl; anchors.centerIn: parent; text: qsTr("Unlock"); color: "#EAECEF"; font.pixelSize: 11 }
                MouseArea { id: unlockArea; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor; onClicked: TunerController.clearLock() }
            }

            Item { Layout.fillWidth: true }

            // Reference pluck button
            Rectangle {
                implicitWidth: refLbl.implicitWidth + (root.compact ? 14 : 22)
                implicitHeight: 32
                radius: 8
                color: ToneGenerator.playing ? "#3C311E" : (refArea.containsMouse ? "#2B3040" : "#222632")
                border.color: ToneGenerator.playing ? "#D4A359" : "#343A4C"
                border.width: 1
                Text {
                    id: refLbl
                    anchors.centerIn: parent
                    text: ToneGenerator.playing
                          ? qsTr("■ Stop")
                          : (root.compact ? qsTr("♪ Ref") : qsTr("♪ Reference"))
                    color: ToneGenerator.playing ? "#F5C469" : "#EAECEF"
                    font.pixelSize: 12
                    font.bold: ToneGenerator.playing
                }
                MouseArea {
                    id: refArea
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: ToneGenerator.toggleFrequency(TunerController.referenceTargetHz)
                }
            }

            CheckBox {
                text: qsTr("Loop")
                checked: ToneGenerator.autoRepeat
                onToggled: ToneGenerator.autoRepeat = checked
                font.pixelSize: root.compact ? 11 : 12
                leftPadding: root.compact ? 2 : 6
                rightPadding: root.compact ? 2 : 6
            }
        }

        // Main semi-circular cents gauge (always flat left, sharp right)
        Item {
            Layout.fillWidth: true
            Layout.preferredHeight: root.compact ? 155 : 185
            Layout.alignment: Qt.AlignHCenter
            LayoutMirroring.enabled: false

            Canvas {
                id: gaugeCanvas
                anchors.fill: parent
                antialiasing: true

                property real displayCents: 0
                Behavior on displayCents {
                    NumberAnimation { duration: 90; easing.type: Easing.OutCubic }
                }

                Connections {
                    target: TunerController
                    function onReadingChanged() {
                        var clamped = Math.max(-50, Math.min(50, TunerController.cents));
                        gaugeCanvas.displayCents = TunerController.hasSignal ? clamped : 0;
                        gaugeCanvas.requestPaint();
                    }
                }
                onDisplayCentsChanged: requestPaint()
                onWidthChanged: requestPaint()
                onHeightChanged: requestPaint()

                onPaint: {
                    var ctx = getContext("2d");
                    ctx.reset();
                    var cx = width / 2;
                    var cy = height - 18;
                    var r = Math.min(width * 0.40, height - 38);
                    if (r < 30) return;

                    var startAng = Math.PI * 1.12;
                    var endAng = Math.PI * 1.88;
                    var span = endAng - startAng;

                    function cToAng(c) {
                        return startAng + ((c + 50) / 100) * span;
                    }

                    ctx.lineWidth = root.compact ? 8 : 10;
                    ctx.lineCap = "round";
                    ctx.strokeStyle = "#2A2D39";
                    ctx.beginPath();
                    ctx.arc(cx, cy, r, startAng, endAng);
                    ctx.stroke();

                    function drawZone(c0, c1, col, lw) {
                        ctx.lineWidth = lw;
                        ctx.lineCap = "butt";
                        ctx.strokeStyle = col;
                        ctx.beginPath();
                        ctx.arc(cx, cy, r, cToAng(c0), cToAng(c1));
                        ctx.stroke();
                    }
                    var zw = root.compact ? 8 : 10;
                    drawZone(-50, -10, "rgba(231,76,60,0.40)", zw);
                    drawZone(-10, -3,  "rgba(243,156,18,0.55)", zw);
                    drawZone(-3,   3,  "rgba(46,204,113,0.95)", zw + 2);
                    drawZone( 3,  10,  "rgba(243,156,18,0.55)", zw);
                    drawZone( 10, 50,  "rgba(231,76,60,0.40)", zw);

                    for (var c = -50; c <= 50; c += 5) {
                        var ang = cToAng(c);
                        var isMajor = (c % 25 === 0) || (c % 10 === 0);
                        var rIn = r - (isMajor ? (root.compact ? 15 : 18) : (root.compact ? 9 : 11));
                        var rOut = r - 4;
                        ctx.lineWidth = (c === 0) ? 2.5 : (isMajor ? 1.8 : 1.0);
                        ctx.strokeStyle = (c === 0) ? "#2ECC71" : (isMajor ? "#B0B8C8" : "#626A7A");
                        ctx.beginPath();
                        ctx.moveTo(cx + Math.cos(ang) * rIn, cy + Math.sin(ang) * rIn);
                        ctx.lineTo(cx + Math.cos(ang) * rOut, cy + Math.sin(ang) * rOut);
                        ctx.stroke();
                    }

                    ctx.fillStyle = "#8C96A8";
                    ctx.font = (root.compact ? "10px" : "11px") + " sans-serif";
                    ctx.textAlign = "center";
                    ctx.textBaseline = "middle";
                    var lbls = [-50, -25, 0, 25, 50];
                    for (var i = 0; i < lbls.length; ++i) {
                        var lc = lbls[i];
                        var la = cToAng(lc);
                        var lr = r + (root.compact ? 15 : 18);
                        var txt = lc > 0 ? ("+" + lc) : ("" + lc);
                        ctx.fillText(txt, cx + Math.cos(la) * lr, cy + Math.sin(la) * lr);
                    }

                    if (TunerController.hasSignal) {
                        var na = cToAng(displayCents);
                        ctx.lineWidth = 3.5;
                        ctx.lineCap = "round";
                        ctx.strokeStyle = root.accentColor;
                        ctx.beginPath();
                        ctx.moveTo(cx, cy);
                        ctx.lineTo(cx + Math.cos(na) * (r - 6), cy + Math.sin(na) * (r - 6));
                        ctx.stroke();
                    }

                    ctx.fillStyle = TunerController.hasSignal ? root.accentColor : "#4A5062";
                    ctx.beginPath();
                    ctx.arc(cx, cy, root.compact ? 7 : 8, 0, Math.PI * 2);
                    ctx.fill();
                }
            }
        }

        // Centered large note label, numeric readout, and tuning action hint
        ColumnLayout {
            Layout.fillWidth: true
            spacing: root.compact ? 4 : 6

            NoteLabel {
                Layout.alignment: Qt.AlignHCenter
                noteBase: TunerController.noteBase !== "" ? TunerController.noteBase : "—"
                accKey: TunerController.noteAccKey
                octave: TunerController.noteOctave
                showOctave: TunerController.noteBase !== ""
                textColor: TunerController.hasSignal ? root.accentColor : "#C7CEDB"
                pixelSize: root.compact ? 44 : 52
            }

            Item {
                Layout.fillWidth: true
                implicitHeight: metricsRow.implicitHeight
                LayoutMirroring.enabled: false

                Row {
                    id: metricsRow
                    anchors.horizontalCenter: parent.horizontalCenter
                    layoutDirection: Qt.LeftToRight
                    spacing: root.compact ? 12 : 18

                    Text {
                        text: {
                            if (!TunerController.hasSignal) return "— ¢";
                            var c = TunerController.cents;
                            return (c >= 0 ? "+" : "") + c.toFixed(1) + " ¢";
                        }
                        color: TunerController.hasSignal ? root.accentColor : "#7D8698"
                        font.pixelSize: root.compact ? 18 : 20
                        font.bold: true
                        anchors.verticalCenter: parent.verticalCenter
                    }

                    Text {
                        text: TunerController.hasSignal
                              ? (TunerController.measuredHz.toFixed(1) + " Hz")
                              : "— Hz"
                        color: "#C7CEDB"
                        font.pixelSize: root.compact ? 14 : 16
                        anchors.verticalCenter: parent.verticalCenter
                    }

                    Text {
                        text: TunerController.targetHz > 10
                              ? qsTr("Target: %1 Hz").arg(TunerController.targetHz.toFixed(1))
                              : ""
                        color: "#8C96A8"
                        font.pixelSize: root.compact ? 12 : 13
                        anchors.verticalCenter: parent.verticalCenter
                    }
                }
            }

            Text {
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
                text: {
                    if (!TunerController.hasSignal) return " ";
                    if (TunerController.tuningState === 1) return qsTr("✓ In tune");
                    if (TunerController.cents < -3) return qsTr("↑ Flat — tighten peg to raise pitch");
                    return qsTr("↓ Sharp — loosen peg to lower pitch");
                }
                color: TunerController.hasSignal ? root.accentColor : "transparent"
                font.pixelSize: root.compact ? 12 : 13
                font.bold: true
            }
        }

        // Unison beat meter (santur 4-string courses)
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 36
            radius: 10
            color: "#15171E"
            border.color: TunerController.hasBeat ? "#5E4B28" : "#262934"
            border.width: 1

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 10
                anchors.rightMargin: 10
                spacing: 8

                Rectangle {
                    width: 8
                    height: 8
                    radius: 4
                    color: TunerController.hasBeat ? "#F39C12" : (TunerController.hasSignal ? "#2ECC71" : "#4A5062")
                }

                Text {
                    Layout.fillWidth: true
                    elide: Text.ElideRight
                    text: {
                        if (!TunerController.hasSignal) {
                            return qsTr("Unison meter: waiting for sustained note…");
                        }
                        if (TunerController.hasBeat) {
                            return qsTr("4-string spread ≈ %1 ¢  •  beating %2 Hz")
                                .arg(TunerController.beatSpreadCents.toFixed(1))
                                .arg(TunerController.beatHz.toFixed(1));
                        }
                        return qsTr("Unison clean (no strong beating detected)");
                    }
                    color: TunerController.hasBeat ? "#F5C469" : "#9AA3B2"
                    font.pixelSize: root.compact ? 11 : 12
                }
            }
        }

        // Signal level bar (RMS dB)
        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            Text {
                text: qsTr("Mic")
                color: "#7D8698"
                font.pixelSize: 11
            }

            Rectangle {
                Layout.fillWidth: true
                height: 6
                radius: 3
                color: "#252936"
                clip: true

                Rectangle {
                    height: parent.height
                    radius: 3
                    width: {
                        var norm = Math.max(0, Math.min(1, (TunerController.rmsDb + 70) / 60));
                        return parent.width * norm;
                    }
                    color: TunerController.rmsDb >= AppSettings.gateDb ? "#D4A359" : "#4A5062"
                    Behavior on width { NumberAnimation { duration: 60 } }
                }
            }

            Text {
                text: TunerController.rmsDb > -100 ? (TunerController.rmsDb.toFixed(0) + " dB") : "—"
                color: "#7D8698"
                font.pixelSize: 11
                Layout.preferredWidth: 44
                horizontalAlignment: Text.AlignRight
            }
        }
    }
}
