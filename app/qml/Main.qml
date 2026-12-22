import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Kook.Backend 1.0

ApplicationWindow {
    id: win
    visible: true
    width: 1220
    height: 860
    minimumWidth: 680
    minimumHeight: 580
    title: qsTr("Kook — Santur Tuner")
    color: "#121318"

    font.family: AppSettings.fontFamily
    LayoutMirroring.enabled: AppSettings.isPersian
    LayoutMirroring.childrenInherit: true

    readonly property bool isWide: width >= 980

    SettingsDialog { id: settingsDialog }

    header: ToolBar {
        id: topBar
        implicitHeight: 58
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
            anchors.leftMargin: 16
            anchors.rightMargin: 16
            spacing: 12

            Image {
                source: "qrc:/qt/qml/Kook/assets/icon/kook.svg"
                sourceSize.width: 30
                sourceSize.height: 30
                Layout.preferredWidth: 30
                Layout.preferredHeight: 30
            }

            Column {
                spacing: 0
                Text {
                    text: qsTr("Kook")
                    color: "#D4A359"
                    font.pixelSize: 16
                    font.bold: true
                }
                Text {
                    text: TunerController.currentPresetTitle
                    color: "#9AA3B2"
                    font.pixelSize: 11
                }
            }

            Item { Layout.fillWidth: true }

            // Crisp non-truncating segmented pill switcher
            Rectangle {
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

            Item { Layout.fillWidth: true }

            // Quick note scheme pill button
            Rectangle {
                implicitWidth: schemeLbl.implicitWidth + 22
                implicitHeight: 34
                radius: 8
                color: schemeArea.containsMouse ? "#2B3040" : "#222632"
                border.color: "#32384A"
                border.width: 1
                Text {
                    id: schemeLbl
                    anchors.centerIn: parent
                    text: AppSettings.noteScheme === 0 ? "Do-Re-Mi" : "C-D-E"
                    color: "#EAECEF"
                    font.pixelSize: 12
                }
                MouseArea {
                    id: schemeArea
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: AppSettings.noteScheme = (AppSettings.noteScheme === 0 ? 1 : 0)
                }
            }

            // Quick language pill button (full label, never clipped)
            Rectangle {
                implicitWidth: langLbl.implicitWidth + 22
                implicitHeight: 34
                radius: 8
                color: langArea.containsMouse ? "#2B3040" : "#222632"
                border.color: "#32384A"
                border.width: 1
                Text {
                    id: langLbl
                    anchors.centerIn: parent
                    text: AppSettings.isPersian ? "English" : "فارسی"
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
                implicitWidth: gearLbl.implicitWidth + 22
                implicitHeight: 34
                radius: 8
                color: gearArea.containsMouse ? "#2B3040" : "#222632"
                border.color: "#32384A"
                border.width: 1
                Text {
                    id: gearLbl
                    anchors.centerIn: parent
                    text: "⚙ " + qsTr("Settings")
                    color: "#EAECEF"
                    font.pixelSize: 12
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

    Flickable {
        id: pageFlick
        anchors.fill: parent
        contentWidth: width
        contentHeight: mainCol.implicitHeight + 28
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

        ColumnLayout {
            id: mainCol
            x: 14
            y: 14
            width: pageFlick.width - 28
            spacing: 12

            // Audio error banner if no microphone or stream failed
            Rectangle {
                visible: TunerController.audioInput.errorMessage !== ""
                Layout.fillWidth: true
                Layout.preferredHeight: errText.implicitHeight + 16
                radius: 10
                color: "#3A1F1F"
                border.color: "#E74C3C"
                border.width: 1

                Text {
                    id: errText
                    anchors.centerIn: parent
                    width: parent.width - 24
                    wrapMode: Text.WordWrap
                    text: TunerController.audioInput.errorMessage
                    color: "#FFD2CC"
                    font.pixelSize: 12
                }
            }

            // Preset selector bar
            PresetPicker {
                Layout.fillWidth: true
            }

            // Guided mode panel
            GuidedPanel {
                visible: TunerController.activeMode === 1
                Layout.fillWidth: true
            }

            // Retune diff panel
            RetunePanel {
                visible: TunerController.activeMode === 2
                Layout.fillWidth: true
            }

            // Main workspace (adaptive wide side-by-side vs narrow stacked)
            GridLayout {
                id: workGrid
                Layout.fillWidth: true
                columns: win.isWide ? 2 : 1
                columnSpacing: 12
                rowSpacing: 12

                TunerGauge {
                    id: gaugeCard
                    Layout.fillWidth: true
                    Layout.fillHeight: win.isWide
                    Layout.preferredWidth: win.isWide ? 460 : -1
                    Layout.minimumHeight: gaugeCard.implicitHeight
                }

                SanturMap {
                    id: mapCard
                    Layout.fillWidth: true
                    Layout.fillHeight: win.isWide
                    Layout.preferredWidth: win.isWide ? 700 : -1
                    Layout.minimumHeight: mapCard.implicitHeight
                }
            }

            // Collapsible live spectrum view
            SpectrumView {
                Layout.fillWidth: true
            }
        }
    }
}
