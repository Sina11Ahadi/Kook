import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Kook.Backend 1.0

ApplicationWindow {
    id: win
    visible: true
    width: 1220
    height: 860
    minimumWidth: Qt.platform.os === "android" ? 0 : 360
    minimumHeight: Qt.platform.os === "android" ? 0 : 540
    title: qsTr("Kook — Santur Tuner")
    color: "#121318"

    font.family: AppSettings.fontFamily
    LayoutMirroring.enabled: AppSettings.isPersian
    LayoutMirroring.childrenInherit: true

    readonly property bool isWide: width >= 980
    readonly property bool isCompact: width < 720

    // Keep PresetPicker & SpectrumView collapsed by default on mobile so gauge + map fit above the fold
    property bool userToggledPreset: false
    property bool userToggledSpectrum: false

    SettingsDialog { id: settingsDialog }

    header: ToolBar {
        id: topBar
        implicitHeight: win.isCompact ? 54 : 58
        background: Rectangle {
            color: "#181A22"
            Rectangle {
                anchors.bottom: parent.bottom
                width: parent.width
                height: 1
                color: "#2A2D39"
            }
        }

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: win.isCompact ? 10 : 16
            anchors.rightMargin: win.isCompact ? 10 : 16
            spacing: win.isCompact ? 6 : 12

            Image {
                source: "qrc:/qt/qml/Kook/assets/icon/kook.svg"
                sourceSize.width: win.isCompact ? 26 : 30
                sourceSize.height: win.isCompact ? 26 : 30
                Layout.preferredWidth: win.isCompact ? 26 : 30
                Layout.preferredHeight: win.isCompact ? 26 : 30
            }

            ColumnLayout {
                spacing: 0
                Layout.maximumWidth: win.isCompact ? 150 : 260
                Text {
                    text: qsTr("Kook")
                    color: "#D4A359"
                    font.pixelSize: win.isCompact ? 15 : 16
                    font.bold: true
                }
                Text {
                    Layout.fillWidth: true
                    elide: Text.ElideRight
                    text: TunerController.currentPresetTitle
                    color: "#9AA3B2"
                    font.pixelSize: win.isCompact ? 10 : 11
                }
            }

            Item { Layout.fillWidth: true }

            // Desktop segmented pill switcher (mobile uses the bottom navigation bar)
            Rectangle {
                visible: !win.isCompact
                radius: 10
                color: "#12141C"
                border.color: "#2A2D39"
                border.width: 1
                implicitHeight: 38
                implicitWidth: segRow.implicitWidth + 8

                Row {
                    id: segRow
                    anchors.centerIn: parent
                    spacing: 4

                    Repeater {
                        model: [qsTr("Free Tuning"), qsTr("Guided Tuning"), qsTr("Retune Diff")]
                        delegate: Rectangle {
                            required property int index
                            required property string modelData
                            readonly property bool selected: TunerController.activeMode === index

                            height: 30
                            width: segLbl.implicitWidth + 28
                            radius: 7
                            color: selected ? "#2D2518" : (segArea.containsMouse ? "#1E222D" : "transparent")
                            border.width: selected ? 1 : 0
                            border.color: "#D4A359"

                            Text {
                                id: segLbl
                                anchors.centerIn: parent
                                text: modelData
                                color: selected ? "#F5C469" : "#A4AEBF"
                                font.pixelSize: 13
                                font.bold: selected
                            }

                            MouseArea {
                                id: segArea
                                anchors.fill: parent
                                hoverEnabled: true
                                cursorShape: Qt.PointingHandCursor
                                onClicked: TunerController.activeMode = index
                            }
                        }
                    }
                }
            }

            Item { visible: !win.isCompact; Layout.fillWidth: true }

            // Quick note scheme pill button
            Rectangle {
                implicitWidth: schemeLbl.implicitWidth + (win.isCompact ? 16 : 22)
                implicitHeight: 34
                radius: 8
                color: schemeArea.containsMouse ? "#2B3040" : "#222632"
                border.color: "#32384A"
                border.width: 1
                Text {
                    id: schemeLbl
                    anchors.centerIn: parent
                    text: win.isCompact
                          ? (AppSettings.noteScheme === 0 ? "Do" : "C")
                          : (AppSettings.noteScheme === 0 ? "Do-Re-Mi" : "C-D-E")
                    color: "#EAECEF"
                    font.pixelSize: 12
                    font.bold: win.isCompact
                }
                MouseArea {
                    id: schemeArea
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: AppSettings.noteScheme = (AppSettings.noteScheme === 0 ? 1 : 0)
                }
            }

            // Quick language pill button
            Rectangle {
                implicitWidth: langLbl.implicitWidth + (win.isCompact ? 16 : 22)
                implicitHeight: 34
                radius: 8
                color: langArea.containsMouse ? "#2B3040" : "#222632"
                border.color: "#32384A"
                border.width: 1
                Text {
                    id: langLbl
                    anchors.centerIn: parent
                    text: win.isCompact
                          ? (AppSettings.isPersian ? "EN" : "فا")
                          : (AppSettings.isPersian ? "English" : "فارسی")
                    color: "#EAECEF"
                    font.pixelSize: 12
                }
                MouseArea {
                    id: langArea
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: AppSettings.language = AppSettings.isPersian ? "en" : "fa"
                }
            }

            // Settings pill button
            Rectangle {
                implicitWidth: gearLbl.implicitWidth + (win.isCompact ? 18 : 22)
                implicitHeight: 34
                radius: 8
                color: gearArea.containsMouse ? "#2B3040" : "#222632"
                border.color: "#32384A"
                border.width: 1
                Text {
                    id: gearLbl
                    anchors.centerIn: parent
                    text: win.isCompact ? "⚙" : ("⚙ " + qsTr("Settings"))
                    color: "#EAECEF"
                    font.pixelSize: win.isCompact ? 16 : 12
                }
                MouseArea {
                    id: gearArea
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: settingsDialog.open()
                }
            }
        }
    }

    // Mobile bottom navigation bar (shown on compact / phone screens)
    footer: Rectangle {
        visible: win.isCompact
        implicitHeight: win.isCompact ? 60 : 0
        color: "#181A22"

        Rectangle {
            anchors.top: parent.top
            width: parent.width
            height: 1
            color: "#2A2D39"
        }

        RowLayout {
            anchors.fill: parent
            spacing: 0

            Repeater {
                model: [
                    { icon: "◎", label: qsTr("Free") },
                    { icon: "▸", label: qsTr("Guided") },
                    { icon: "⇅", label: qsTr("Retune") }
                ]
                delegate: Item {
                    required property int index
                    required property var modelData
                    readonly property bool selected: TunerController.activeMode === index

                    Layout.fillWidth: true
                    Layout.fillHeight: true

                    // Active gold bar along top edge
                    Rectangle {
                        visible: selected
                        anchors.top: parent.top
                        anchors.horizontalCenter: parent.horizontalCenter
                        width: Math.min(parent.width * 0.65, 64)
                        height: 3
                        radius: 1.5
                        color: "#D4A359"
                    }

                    Column {
                        anchors.centerIn: parent
                        spacing: 2
                        Text {
                            anchors.horizontalCenter: parent.horizontalCenter
                            text: modelData.icon
                            color: selected ? "#F5C469" : "#8C96A8"
                            font.pixelSize: 17
                            font.bold: selected
                        }
                        Text {
                            anchors.horizontalCenter: parent.horizontalCenter
                            text: modelData.label
                            color: selected ? "#F5C469" : "#9AA3B2"
                            font.pixelSize: 11
                            font.bold: selected
                        }
                    }

                    MouseArea {
                        anchors.fill: parent
                        onClicked: TunerController.activeMode = index
                    }
                }
            }
        }
    }

    Flickable {
        id: pageFlick
        anchors.fill: parent
        contentWidth: width
        contentHeight: mainCol.implicitHeight + (win.isCompact ? 20 : 28)
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

        ColumnLayout {
            id: mainCol
            x: win.isCompact ? 8 : 14
            y: win.isCompact ? 8 : 14
            width: pageFlick.width - (win.isCompact ? 16 : 28)
            spacing: win.isCompact ? 10 : 12

            // Audio error / Android permission banner
            Rectangle {
                visible: TunerController.audioInput.errorMessage !== ""
                Layout.fillWidth: true
                implicitHeight: errRow.implicitHeight + 16
                radius: 10
                color: "#3A1F1F"
                border.color: "#E74C3C"
                border.width: 1

                RowLayout {
                    id: errRow
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    anchors.margins: 10
                    spacing: 10

                    Text {
                        Layout.fillWidth: true
                        wrapMode: Text.WordWrap
                        text: TunerController.audioInput.errorMessage
                        color: "#FFD2CC"
                        font.pixelSize: 12
                    }

                    Rectangle {
                        visible: TunerController.audioInput.permissionDenied
                        implicitWidth: permLbl.implicitWidth + 20
                        implicitHeight: 34
                        radius: 8
                        color: "#D4A359"
                        Text {
                            id: permLbl
                            anchors.centerIn: parent
                            text: qsTr("Allow Mic")
                            color: "#121318"
                            font.pixelSize: 12
                            font.bold: true
                        }
                        MouseArea {
                            anchors.fill: parent
                            onClicked: TunerController.retryAudioPermission()
                        }
                    }
                }
            }

            // Preset selector bar (collapsible on mobile)
            PresetPicker {
                id: presetPicker
                compact: win.isCompact
                expanded: win.userToggledPreset ? presetPicker.expanded : !win.isCompact
                onUserToggled: win.userToggledPreset = true
                Layout.fillWidth: true
            }

            // Guided mode panel
            GuidedPanel {
                compact: win.isCompact
                visible: TunerController.activeMode === 1
                Layout.fillWidth: true
            }

            // Retune diff panel
            RetunePanel {
                compact: win.isCompact
                visible: TunerController.activeMode === 2
                Layout.fillWidth: true
            }

            // Main workspace (adaptive wide side-by-side vs mobile stacked)
            GridLayout {
                id: workGrid
                Layout.fillWidth: true
                columns: win.isWide ? 2 : 1
                columnSpacing: 12
                rowSpacing: win.isCompact ? 10 : 12

                TunerGauge {
                    id: gaugeCard
                    compact: win.isCompact
                    Layout.fillWidth: true
                    Layout.fillHeight: win.isWide
                    Layout.preferredWidth: win.isWide ? 460 : -1
                    Layout.minimumHeight: gaugeCard.implicitHeight
                }

                SanturMap {
                    id: mapCard
                    compact: win.isCompact
                    Layout.fillWidth: true
                    Layout.fillHeight: win.isWide
                    Layout.preferredWidth: win.isWide ? 700 : -1
                    Layout.minimumHeight: mapCard.implicitHeight
                }
            }

            // Collapsible live spectrum view (collapsed by default on mobile)
            SpectrumView {
                id: specView
                expanded: win.userToggledSpectrum ? specView.expanded : !win.isCompact
                onUserToggled: win.userToggledSpectrum = true
                Layout.fillWidth: true
            }
        }
    }

    // Launch "Start Tuning" overlay (keeps header/footer accessible so mode/preset/language can be inspected)
    Item {
        id: launchOverlay
        anchors.fill: parent
        z: 100
        visible: !TunerController.tuningStarted
        focus: !TunerController.tuningStarted

        Keys.onReturnPressed: if (!TunerController.tuningStarted) TunerController.startAudio()
        Keys.onEnterPressed: if (!TunerController.tuningStarted) TunerController.startAudio()

        Rectangle {
            anchors.fill: parent
            color: "#D80E1016"

            MouseArea {
                anchors.fill: parent
                hoverEnabled: true
            }
        }

        Rectangle {
            id: launchCard
            width: Math.min(parent.width - (win.isCompact ? 28 : 48), 430)
            implicitHeight: launchCol.implicitHeight + (win.isCompact ? 32 : 40)
            anchors.centerIn: parent
            radius: 16
            color: "#1C1E26"
            border.color: "#D4A359"
            border.width: 1

            ColumnLayout {
                id: launchCol
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                anchors.margins: win.isCompact ? 16 : 20
                spacing: 12

                Image {
                    Layout.alignment: Qt.AlignHCenter
                    source: "qrc:/qt/qml/Kook/assets/icon/kook.svg"
                    sourceSize.width: 38
                    sourceSize.height: 38
                    Layout.preferredWidth: 38
                    Layout.preferredHeight: 38
                }

                Text {
                    Layout.fillWidth: true
                    horizontalAlignment: Text.AlignHCenter
                    text: TunerController.isResumingSession ? qsTr("Continue Tuning?") : qsTr("Ready to Tune")
                    color: "#F5C469"
                    font.pixelSize: 18
                    font.bold: true
                }

                Text {
                    Layout.fillWidth: true
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                    text: TunerController.isResumingSession
                          ? qsTr("Tuning was paused in the background. Tap Continue Tuning when ready.")
                          : qsTr("Place your microphone near the santur and press Start Tuning when ready.")
                    color: "#9AA3B2"
                    font.pixelSize: 12
                }

                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: summaryCol.implicitHeight + 18
                    radius: 10
                    color: "#14161D"
                    border.color: "#2A2D39"
                    border.width: 1

                    ColumnLayout {
                        id: summaryCol
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.verticalCenter: parent.verticalCenter
                        anchors.leftMargin: 12
                        anchors.rightMargin: 12
                        spacing: 4

                        Text {
                            Layout.fillWidth: true
                            horizontalAlignment: Text.AlignHCenter
                            text: qsTr("Mode: %1").arg(
                                TunerController.activeMode === 1
                                    ? qsTr("Guided Tuning")
                                    : (TunerController.activeMode === 2
                                           ? qsTr("Retune Diff")
                                           : qsTr("Free Tuning")))
                            color: "#D4A359"
                            font.pixelSize: 12
                            font.bold: true
                        }

                        Text {
                            Layout.fillWidth: true
                            horizontalAlignment: Text.AlignHCenter
                            wrapMode: Text.WordWrap
                            text: TunerController.currentPresetTitle
                            color: "#EAECEF"
                            font.pixelSize: 13
                            font.bold: true
                        }

                        Text {
                            visible: TunerController.activeMode === 1 && TunerController.hasGuidedCheckpoint
                            Layout.fillWidth: true
                            horizontalAlignment: Text.AlignHCenter
                            wrapMode: Text.WordWrap
                            text: qsTr("Checkpoint: %1").arg(TunerController.guidedCheckpointSummary)
                            color: "#E3CFA2"
                            font.pixelSize: 11
                        }
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: 42
                    radius: 10
                    color: startArea.pressed ? "#B88940" : (startArea.containsMouse ? "#E0B36B" : "#D4A359")

                    Text {
                        anchors.centerIn: parent
                        text: TunerController.isResumingSession ? qsTr("Continue Tuning") : qsTr("Start Tuning")
                        color: "#121318"
                        font.pixelSize: 14
                        font.bold: true
                    }

                    MouseArea {
                        id: startArea
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: TunerController.startAudio()
                    }
                }

                Rectangle {
                    visible: TunerController.activeMode === 1 &&
                             TunerController.hasGuidedCheckpoint &&
                             TunerController.guidedStepIndex > 0
                    Layout.fillWidth: true
                    implicitHeight: 36
                    radius: 8
                    color: restartLaunchArea.containsMouse ? "#2E3342" : "#222632"
                    border.color: "#363C4E"
                    border.width: 1

                    Text {
                        anchors.centerIn: parent
                        text: qsTr("Start from Step 1")
                        color: "#EAECEF"
                        font.pixelSize: 12
                    }

                    MouseArea {
                        id: restartLaunchArea
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            TunerController.guidedRestart();
                            TunerController.startAudio();
                        }
                    }
                }
            }
        }
    }
}
