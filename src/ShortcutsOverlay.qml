import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

Rectangle {
    id: card
    radius: theme.radius
    color: "#f7131319"
    border.width: 1.5
    border.color: "#323244"
    clip: true

    property int activeTab: 0

    signal dismissed()

    // Quick tab switching while help is open
    Shortcut { sequence: "1"; enabled: card.visible; context: Qt.ApplicationShortcut; onActivated: card.activeTab = 0 }
    Shortcut { sequence: "2"; enabled: card.visible; context: Qt.ApplicationShortcut; onActivated: card.activeTab = 1 }
    Shortcut { sequence: "3"; enabled: card.visible; context: Qt.ApplicationShortcut; onActivated: card.activeTab = 2 }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 10

        // Header: title + close
        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            Text {
                text: qsTr("Citrus Help")
                color: "#f4f4f8"
                font.pixelSize: 15
                font.weight: Font.DemiBold
            }

            Item { Layout.fillWidth: true }

            Rectangle {
                width: 24
                height: 24
                radius: Math.min(4, theme.radius)
                color: closeHover.hovered ? "#2a2a38" : "transparent"

                Text {
                    anchors.centerIn: parent
                    text: "×"
                    color: "#9a9aac"
                    font.pixelSize: 15
                }
                HoverHandler { id: closeHover; cursorShape: Qt.PointingHandCursor }
                TapHandler { onTapped: card.dismissed() }
            }
        }

        // Segmented tabs: Guide | Shortcuts | Formats
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 30
            radius: Math.min(4, theme.radius)
            color: "#1a1a22"
            border.width: 1
            border.color: "#2a2a38"

            RowLayout {
                anchors.fill: parent
                anchors.margins: 3
                spacing: 4

                Repeater {
                    model: [
                        qsTr("Guide"),
                        qsTr("Shortcuts"),
                        qsTr("Formats")
                    ]

                    Rectangle {
                        required property string modelData
                        required property int index
                        readonly property bool selected: card.activeTab === index

                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        radius: Math.min(3, theme.radius)
                        color: selected ? theme.accent : (tabHover.hovered ? "#242430" : "transparent")

                        Text {
                            anchors.centerIn: parent
                            text: modelData
                            color: selected ? theme.accentForeground : "#a4a4b8"
                            font.pixelSize: 11
                            font.weight: selected ? Font.DemiBold : Font.Medium
                        }

                        HoverHandler { id: tabHover; cursorShape: Qt.PointingHandCursor }
                        TapHandler { onTapped: card.activeTab = index }
                    }
                }
            }
        }

        // Scrollable tab content
        Flickable {
            id: scroller
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            contentWidth: width
            contentHeight: tabStack.implicitHeight
            boundsBehavior: Flickable.StopAtBounds

            ColumnLayout {
                id: tabStack
                width: scroller.width
                spacing: 10

                // Tab 0: Quick Start Guide
                ColumnLayout {
                    Layout.fillWidth: true
                    visible: card.activeTab === 0
                    spacing: 6

                    Repeater {
                        model: [
                            {
                                num: "1",
                                title: qsTr("Copy & Summon"),
                                body: qsTr("Copy files (Ctrl+C), then press Super+Alt+C to pop the radial wheel right at your cursor.")
                            },
                            {
                                num: "2",
                                title: qsTr("Drag & Drop-to-Slice"),
                                body: qsTr("Summon with no files for the drop-orb. Drag files over it to bloom the wheel, and drop on a slice.")
                            },
                            {
                                num: "3",
                                title: qsTr("Convert or Quick Tools"),
                                body: qsTr("Click a slice or press 1–8. Press Tab for Tools (Compress, Strip EXIF, Merge PDF, Make GIF, Read QR).")
                            },
                            {
                                num: "4",
                                title: qsTr("Move or Dismiss"),
                                body: qsTr("Drag the orb or wheel center (or Shift+Arrows) to move. Originals stay untouched; auto-closes when done.")
                            }
                        ]

                        Rectangle {
                            required property var modelData
                            Layout.fillWidth: true
                            implicitHeight: stepRow.implicitHeight + 12
                            radius: Math.min(4, theme.radius)
                            color: "#1a1a22"
                            border.width: 1
                            border.color: "#272734"

                            RowLayout {
                                id: stepRow
                                anchors.fill: parent
                                anchors.margins: 6
                                spacing: 9

                                Rectangle {
                                    Layout.alignment: Qt.AlignTop
                                    width: 22
                                    height: 22
                                    radius: Math.min(4, theme.radius)
                                    color: theme.accent

                                    Text {
                                        anchors.centerIn: parent
                                        text: modelData.num
                                        color: theme.accentForeground
                                        font.pixelSize: 11
                                        font.weight: Font.Bold
                                    }
                                }

                                ColumnLayout {
                                    Layout.fillWidth: true
                                    spacing: 2

                                    Text {
                                        Layout.fillWidth: true
                                        text: modelData.title
                                        color: "#f2f2f8"
                                        font.pixelSize: 12
                                        font.weight: Font.DemiBold
                                    }

                                    Text {
                                        Layout.fillWidth: true
                                        text: modelData.body
                                        color: "#a8a8bc"
                                        font.pixelSize: 11
                                        wrapMode: Text.WordWrap
                                    }
                                }
                            }
                        }
                    }
                }

                // Tab 1: Keyboard Shortcuts
                ColumnLayout {
                    Layout.fillWidth: true
                    visible: card.activeTab === 1
                    spacing: 6

                    Repeater {
                        model: [
                            { key: "Super+Alt+C", desc: qsTr("Summon or toggle Citrus anywhere") },
                            { key: "1–8", desc: qsTr("Trigger radial wheel slice directly") },
                            { key: "Space / Enter", desc: qsTr("Run selected format or tool") },
                            { key: "Tab", desc: qsTr("Switch between Convert and Tools") },
                            { key: "← / → / H / L", desc: qsTr("Rotate wheel selection") },
                            { key: "O", desc: qsTr("Open files") },
                            { key: "Ctrl+V", desc: qsTr("Paste file paths from clipboard") },
                            { key: "D", desc: qsTr("Choose output folder") },
                            { key: "Ctrl+Z", desc: qsTr("Undo last export") },
                            { key: "Drag / Shift+↑↓←→", desc: qsTr("Move floating overlay") },
                            { key: "Esc / Right-click", desc: qsTr("Dismiss overlay") },
                            { key: "? / F1", desc: qsTr("Toggle this help guide") }
                        ]

                        RowLayout {
                            required property var modelData
                            Layout.fillWidth: true
                            spacing: 10

                            Rectangle {
                                implicitWidth: 124
                                implicitHeight: 22
                                radius: Math.min(4, theme.radius)
                                color: "#20202b"
                                border.width: 1
                                border.color: "#323244"

                                Text {
                                    anchors.centerIn: parent
                                    text: modelData.key
                                    color: theme.accent
                                    font.pixelSize: 10
                                    font.weight: Font.DemiBold
                                }
                            }

                            Text {
                                Layout.fillWidth: true
                                text: modelData.desc
                                color: "#dcdce8"
                                font.pixelSize: 11
                                elide: Text.ElideRight
                            }
                        }
                    }
                }

                // Tab 2: Supported Formats & Tools
                ColumnLayout {
                    Layout.fillWidth: true
                    visible: card.activeTab === 2
                    spacing: 7

                    Repeater {
                        model: [
                            { cat: qsTr("Image"), detail: "PNG, JPEG, WebP, AVIF, HEIC, TIFF, GIF, PDF, ICO · Compress, Strip EXIF, Resize, Grayscale, Square, Read QR" },
                            { cat: qsTr("Video"), detail: "MP4, MOV, MKV, WebM, AVI, GIF, MP3, WAV · Compress, Make GIF, Audio, Mute, Snapshot, 2x, 720p" },
                            { cat: qsTr("Audio"), detail: "MP3, M4A, WAV, FLAC, OGG, Opus, AIFF · Compress, Normalize, Mono, 1.5x, Trim Quiet" },
                            { cat: qsTr("PDF"), detail: "PNG, JPEG, TIFF, TXT · Compress, Merge PDF, Split Pages, Web Fast, Extract Text" },
                            { cat: qsTr("Document"), detail: "PDF, DOCX, ODT, TXT, HTML, RTF · Export PDF, Plain Text, Zip" },
                            { cat: qsTr("Subtitle"), detail: "SRT, VTT, ASS, TXT · Strip Timestamps" },
                            { cat: qsTr("Archive"), detail: "ZIP, TAR.GZ, TAR.ZST, TAR.XZ, TAR · Extract to Folder, Repack" }
                        ]

                        Rectangle {
                            required property var modelData
                            Layout.fillWidth: true
                            implicitHeight: fmtCol.implicitHeight + 12
                            radius: Math.min(4, theme.radius)
                            color: "#1a1a22"
                            border.width: 1
                            border.color: "#272734"

                            ColumnLayout {
                                id: fmtCol
                                anchors.fill: parent
                                anchors.margins: 6
                                spacing: 2

                                Text {
                                    text: modelData.cat
                                    color: theme.accent
                                    font.pixelSize: 11
                                    font.weight: Font.DemiBold
                                }

                                Text {
                                    Layout.fillWidth: true
                                    text: modelData.detail
                                    color: "#b4b4c6"
                                    font.pixelSize: 10
                                    wrapMode: Text.WordWrap
                                }
                            }
                        }
                    }
                }
            }
        }

        // Subtle footer hint
        Text {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            text: qsTr("CLI: citrus guide · Esc to close")
            color: "#66667a"
            font.pixelSize: 10
        }
    }
}
