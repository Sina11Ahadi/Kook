import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Kook.Backend 1.0

Dialog {
    id: root
    title: qsTr("Settings")
    modal: true
    anchors.centerIn: Overlay.overlay
    width: Math.min(480, parent ? parent.width - 24 : 480)
    height: Math.min(contentCol.implicitHeight + 130, parent ? parent.height - 32 : 560)
    standardButtons: Dialog.Close

    readonly property var deviceItems: TunerController.audioInput.inputDevices

    Flickable {
        anchors.fill: parent
        contentWidth: width
        contentHeight: contentCol.implicitHeight
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

        ColumnLayout {
            id: contentCol
            width: parent.width
            spacing: 14

            // Language
            RowLayout {
                Layout.fillWidth: true
                spacing: 8
                Text { text: qsTr("Language"); Layout.fillWidth: true; color: "#EAECEF"; wrapMode: Text.WordWrap }
                ComboBox {
                    Layout.preferredWidth: Math.min(185, root.width * 0.50)
                    model: ["English", "فارسی"]
                    currentIndex: AppSettings.isPersian ? 1 : 0
                    onActivated: function(idx) {
                        AppSettings.language = (idx === 1) ? "fa" : "en";
                    }
                }
            }

            // Note naming scheme
            RowLayout {
                Layout.fillWidth: true
                spacing: 8
                Text { text: qsTr("Note names"); Layout.fillWidth: true; color: "#EAECEF"; wrapMode: Text.WordWrap }
                ComboBox {
                    Layout.preferredWidth: Math.min(185, root.width * 0.50)
                    model: [qsTr("Solfège (Do Re Mi)"), qsTr("Letters (C D E)")]
                    currentIndex: AppSettings.noteScheme
                    onActivated: function(idx) { AppSettings.noteScheme = idx; }
                }
            }

            // Reference A4
            RowLayout {
                Layout.fillWidth: true
                spacing: 8
                Text { text: qsTr("A4 reference (Hz)"); Layout.fillWidth: true; color: "#EAECEF"; wrapMode: Text.WordWrap }
                SpinBox {
                    from: 415
                    to: 466
                    value: Math.round(AppSettings.a4Hz)
                    onValueModified: AppSettings.a4Hz = value
                }
            }

            // Koron offset (strict -50 default)
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2
                RowLayout {
                    Layout.fillWidth: true
                    Text { text: qsTr("Koron offset (24-EDO = -50 ¢)"); Layout.fillWidth: true; color: "#EAECEF"; wrapMode: Text.WordWrap }
                    Text { text: AppSettings.koronCents.toFixed(0) + " ¢"; color: "#D4A359"; font.bold: true }
                }
                Slider {
                    Layout.fillWidth: true
                    from: -65
                    to: -20
                    stepSize: 1
                    value: AppSettings.koronCents
                    onMoved: AppSettings.koronCents = value
                }
            }

            // Noise gate threshold
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2
                RowLayout {
                    Layout.fillWidth: true
                    Text { text: qsTr("Microphone gate"); Layout.fillWidth: true; color: "#EAECEF"; wrapMode: Text.WordWrap }
                    Text { text: AppSettings.gateDb.toFixed(0) + " dB"; color: "#D4A359"; font.bold: true }
                }
                Slider {
                    Layout.fillWidth: true
                    from: -70
                    to: -25
                    stepSize: 1
                    value: AppSettings.gateDb
                    onMoved: AppSettings.gateDb = value
                }
            }

            // Input device
            RowLayout {
                Layout.fillWidth: true
                spacing: 8
                Text { text: qsTr("Microphone"); Layout.fillWidth: true; color: "#EAECEF"; wrapMode: Text.WordWrap }
                ComboBox {
                    id: devCombo
                    Layout.preferredWidth: Math.min(220, root.width * 0.56)
                    model: root.deviceItems.map(function(it) { return it.description; })
                    onActivated: function(idx) {
                        if (idx >= 0 && idx < root.deviceItems.length) {
                            AppSettings.audioDeviceId = root.deviceItems[idx].id;
                        }
                    }
                    Component.onCompleted: syncDev()
                    onModelChanged: syncDev()
                    function syncDev() {
                        var target = AppSettings.audioDeviceId;
                        for (var i = 0; i < root.deviceItems.length; ++i) {
                            if (root.deviceItems[i].id === target) {
                                currentIndex = i;
                                return;
                            }
                        }
                        if (root.deviceItems.length > 0) currentIndex = 0;
                    }
                }
            }

            // Orientation
            CheckBox {
                Layout.fillWidth: true
                text: qsTr("Show lowest course (1) at bottom")
                checked: AppSettings.lowAtBottom
                onToggled: AppSettings.lowAtBottom = checked
            }
        }
    }
}
