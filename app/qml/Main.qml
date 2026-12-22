import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Kook.Backend 1.0

ApplicationWindow {
    id: win
    visible: true
    width: 1180
    height: 790
    minimumWidth: 640
    minimumHeight: 560
    title: qsTr("Kook — Santur Tuner")
    color: "#121318"

    font.family: AppSettings.fontFamily
    LayoutMirroring.enabled: AppSettings.isPersian
    LayoutMirroring.childrenInherit: true

    readonly property bool isWide: width >= 960

    SettingsDialog { id: settingsDialog }

    header: ToolBar {
        id: topBar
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
            anchors.leftMargin: 14
            anchors.rightMargin: 14
            spacing: 10

            Image {
                source: "qrc:/qt/qml/Kook/assets/icon/kook.svg"
                sourceSize.width: 28
                sourceSize.height: 28
                Layout.preferredWidth: 28
                Layout.preferredHeight: 28
            }

            ColumnLayout {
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

            // Mode selector
            TabBar {
                id: modeBar
                background: Rectangle { color: "transparent" }
                currentIndex: TunerController.activeMode
                onCurrentIndexChanged: TunerController.activeMode = currentIndex

                TabButton { text: qsTr("Free") }
                TabButton { text: qsTr("Guided") }
                TabButton { text: qsTr("Retune") }
            }

            Item { Layout.fillWidth: true }

            // Quick note scheme toggle
            Button {
                text: AppSettings.noteScheme === 0 ? "Do-Re-Mi" : "C-D-E"
                flat: true
                onClicked: AppSettings.noteScheme = (AppSettings.noteScheme === 0 ? 1 : 0)
            }

            // Quick language toggle
            Button {
                text: AppSettings.isPersian ? "EN" : "فا"
                flat: true
                onClicked: AppSettings.language = AppSettings.isPersian ? "en" : "fa"
            }

            // Settings button
            ToolButton {
                text: "⚙"
                font.pixelSize: 18
                onClicked: settingsDialog.open()
            }
        }
    }

    ScrollView {
        anchors.fill: parent
        contentWidth: availableWidth
        clip: true

        ColumnLayout {
            width: parent.width - 28
            x: 14
            y: 12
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
                Layout.fillWidth: true
                columns: win.isWide ? 2 : 1
                columnSpacing: 12
                rowSpacing: 12

                TunerGauge {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.preferredWidth: win.isWide ? 440 : -1
                    Layout.minimumHeight: 410
                }

                SanturMap {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.preferredWidth: win.isWide ? 680 : -1
                    Layout.minimumHeight: 410
                }
            }

            // Collapsible live spectrum view
            SpectrumView {
                Layout.fillWidth: true
            }

            Item { Layout.preferredHeight: 8 }
        }
    }
}
