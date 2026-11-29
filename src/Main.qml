import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

ApplicationWindow {
    id: win
    width: 920
    height: 680
    minimumWidth: 680
    minimumHeight: 520
    visible: true
    title: "Citrus"
    color: "#0e0e10"

    Material.theme: Material.Dark
    Material.accent: theme.accent
    Material.roundedScale: theme.radius

    property bool helpVisible: false
    property bool quitConfirmVisible: false

    // Locale-aware human byte size formatter; reads translator.language so it
    // updates live when Omarchy switches language.
    function formatBytes(bytes) {
        void translator.language
        if (bytes === undefined || bytes === null || bytes < 0)
            return ""
        const loc = Qt.locale()
        if (bytes < 1024)
            return qsTr("%1 B").arg(Number(bytes).toLocaleString(loc, "f", 0))
        const kb = bytes / 1024
        if (kb < 1024)
            return qsTr("%1 KB").arg(kb.toLocaleString(loc, "f", kb < 10 ? 1 : 0))
        const mb = kb / 1024
        if (mb < 1024)
            return qsTr("%1 MB").arg(mb.toLocaleString(loc, "f", 1))
        const gb = mb / 1024
        return qsTr("%1 GB").arg(gb.toLocaleString(loc, "f", 2))
    }

    function requestQuit() {
        if (backend.busy) {
            win.quitConfirmVisible = true
        } else {
            Qt.quit()
        }
    }

    // Global keyboard shortcuts
    Shortcut { sequence: "?"; context: Qt.ApplicationShortcut; onActivated: win.helpVisible = !win.helpVisible }
    Shortcut { sequence: "Q"; context: Qt.ApplicationShortcut; onActivated: win.requestQuit() }
    Shortcut {
        sequence: "Escape"
        context: Qt.ApplicationShortcut
        onActivated: {
            if (win.quitConfirmVisible)
                win.quitConfirmVisible = false
            else if (win.helpVisible)
                win.helpVisible = false
            else if (backend.busy)
                backend.cancel()
            else if (backend.statusKind !== "")
                backend.dismissStatus()
        }
    }
    Shortcut {
        sequence: "Space"
        context: Qt.ApplicationShortcut
        enabled: !win.helpVisible && !win.quitConfirmVisible
        onActivated: backend.runSelectedAction()
    }
    Shortcut {
        sequence: "Return"
        context: Qt.ApplicationShortcut
        enabled: !win.helpVisible && !win.quitConfirmVisible
        onActivated: backend.runSelectedAction()
    }
    Shortcut {
        sequence: "Tab"
        context: Qt.ApplicationShortcut
        enabled: !win.helpVisible && !win.quitConfirmVisible
        onActivated: backend.toggleMode()
    }
    Shortcut {
        sequence: "O"
        context: Qt.ApplicationShortcut
        enabled: !win.helpVisible && !win.quitConfirmVisible
        onActivated: backend.openFileDialog()
    }
    Shortcut {
        sequence: "D"
        context: Qt.ApplicationShortcut
        enabled: !win.helpVisible && !win.quitConfirmVisible
        onActivated: backend.chooseOutputDirectory()
    }
    Shortcut {
        sequence: "X"
        context: Qt.ApplicationShortcut
        enabled: !win.helpVisible && !win.quitConfirmVisible
        onActivated: backend.clearFiles()
    }
    Shortcut {
        sequence: "Backspace"
        context: Qt.ApplicationShortcut
        enabled: !win.helpVisible && !win.quitConfirmVisible
        onActivated: backend.clearFiles()
    }
    Shortcut {
        sequences: [StandardKey.Paste]
        context: Qt.ApplicationShortcut
        enabled: !win.helpVisible && !win.quitConfirmVisible
        onActivated: backend.pasteFromClipboard()
    }
    Shortcut {
        sequences: [StandardKey.Undo]
        context: Qt.ApplicationShortcut
        enabled: !win.helpVisible && !win.quitConfirmVisible
        onActivated: backend.undo()
    }
    Shortcut {
        sequences: [StandardKey.Redo]
        context: Qt.ApplicationShortcut
        enabled: !win.helpVisible && !win.quitConfirmVisible
        onActivated: backend.redo()
    }
    Shortcut { sequence: "Right"; context: Qt.ApplicationShortcut; enabled: !win.helpVisible; onActivated: backend.stepSelection(1) }
    Shortcut { sequence: "Down"; context: Qt.ApplicationShortcut; enabled: !win.helpVisible; onActivated: backend.stepSelection(1) }
    Shortcut { sequence: "L"; context: Qt.ApplicationShortcut; enabled: !win.helpVisible; onActivated: backend.stepSelection(1) }
    Shortcut { sequence: "Left"; context: Qt.ApplicationShortcut; enabled: !win.helpVisible; onActivated: backend.stepSelection(-1) }
    Shortcut { sequence: "Up"; context: Qt.ApplicationShortcut; enabled: !win.helpVisible; onActivated: backend.stepSelection(-1) }
    Shortcut { sequence: "H"; context: Qt.ApplicationShortcut; enabled: !win.helpVisible; onActivated: backend.stepSelection(-1) }

    // Direct 1-8 radial slice triggers
    Shortcut { sequence: "1"; context: Qt.ApplicationShortcut; enabled: !win.helpVisible && !win.quitConfirmVisible; onActivated: backend.runActionByIndex(0) }
    Shortcut { sequence: "2"; context: Qt.ApplicationShortcut; enabled: !win.helpVisible && !win.quitConfirmVisible; onActivated: backend.runActionByIndex(1) }
    Shortcut { sequence: "3"; context: Qt.ApplicationShortcut; enabled: !win.helpVisible && !win.quitConfirmVisible; onActivated: backend.runActionByIndex(2) }
    Shortcut { sequence: "4"; context: Qt.ApplicationShortcut; enabled: !win.helpVisible && !win.quitConfirmVisible; onActivated: backend.runActionByIndex(3) }
    Shortcut { sequence: "5"; context: Qt.ApplicationShortcut; enabled: !win.helpVisible && !win.quitConfirmVisible; onActivated: backend.runActionByIndex(4) }
    Shortcut { sequence: "6"; context: Qt.ApplicationShortcut; enabled: !win.helpVisible && !win.quitConfirmVisible; onActivated: backend.runActionByIndex(5) }
    Shortcut { sequence: "7"; context: Qt.ApplicationShortcut; enabled: !win.helpVisible && !win.quitConfirmVisible; onActivated: backend.runActionByIndex(6) }
    Shortcut { sequence: "8"; context: Qt.ApplicationShortcut; enabled: !win.helpVisible && !win.quitConfirmVisible; onActivated: backend.runActionByIndex(7) }

    // Right-to-left languages mirror the window; Translator sets the direction.
    Item {
        id: root
        anchors.fill: parent
        LayoutMirroring.enabled: Qt.application.layoutDirection === Qt.RightToLeft
        LayoutMirroring.childrenInherit: true

        // Full-window drag-and-drop surface so dropping anywhere loads files.
        DropArea {
            id: windowDrop
            anchors.fill: parent
            keys: ["text/uri-list"]
            onDropped: function(drop) {
                if (drop.hasUrls) {
                    backend.addUrls(drop.urls)
                    drop.acceptProposedAction()
                }
            }
        }

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 20
            spacing: 14

            // Top bar: brand + mode switch + output folder + quick actions
            RowLayout {
                Layout.fillWidth: true
                spacing: 12

                // Brand mark
                RowLayout {
                    spacing: 8

                    Rectangle {
                        width: 26
                        height: 26
                        radius: Math.min(6, theme.radius)
                        color: theme.accent

                        Canvas {
                            anchors.fill: parent
                            property string fgColor: theme.accentForeground
                            onFgColorChanged: requestPaint()
                            onPaint: {
                                const ctx = getContext("2d")
                                ctx.clearRect(0, 0, width, height)
                                const cx = width / 2
                                const cy = height / 2
                                ctx.strokeStyle = fgColor
                                ctx.lineWidth = 1.8
                                ctx.beginPath()
                                ctx.arc(cx, cy, 8, 0, Math.PI * 2)
                                ctx.stroke()
                                for (let i = 0; i < 6; ++i) {
                                    const a = (i * Math.PI) / 3 - Math.PI / 2
                                    ctx.beginPath()
                                    ctx.moveTo(cx + Math.cos(a) * 2.5, cy + Math.sin(a) * 2.5)
                                    ctx.lineTo(cx + Math.cos(a) * 8, cy + Math.sin(a) * 8)
                                    ctx.stroke()
                                }
                            }
                        }
                    }

                    Text {
                        text: "Citrus"
                        color: "#f4f4f8"
                        font.pixelSize: 16
                        font.weight: Font.DemiBold
                    }
                }

                Item { Layout.fillWidth: true }

                // Mode switch: Convert vs Tools (Tab)
                Rectangle {
                    implicitWidth: modeRow.implicitWidth + 8
                    implicitHeight: 34
                    radius: theme.radius
                    color: "#16161b"
                    border.width: 1
                    border.color: "#272730"

                    RowLayout {
                        id: modeRow
                        anchors.centerIn: parent
                        spacing: 4

                        Repeater {
                            model: [
                                { id: "convert", label: qsTr("Convert") },
                                { id: "tool", label: qsTr("Tools") }
                            ]

                            Rectangle {
                                required property var modelData
                                readonly property bool active: backend.mode === modelData.id
                                implicitWidth: Math.max(88, modeLbl.implicitWidth + 24)
                                implicitHeight: 26
                                radius: Math.max(0, theme.radius - 2)
                                color: active ? theme.accent : (modeHover.hovered ? "#22222a" : "transparent")

                                Text {
                                    id: modeLbl
                                    anchors.centerIn: parent
                                    text: modelData.label
                                    color: active ? theme.accentForeground : "#a4a4b4"
                                    font.pixelSize: 13
                                    font.weight: active ? Font.DemiBold : Font.Medium
                                }

                                HoverHandler { id: modeHover; cursorShape: Qt.PointingHandCursor }
                                TapHandler { onTapped: backend.setMode(modelData.id) }
                            }
                        }
                    }
                }

                Item { Layout.fillWidth: true }

                // Output folder pill
                Rectangle {
                    implicitWidth: outRow.implicitWidth + 20
                    implicitHeight: 34
                    radius: theme.radius
                    color: outHover.hovered ? "#202028" : "#16161b"
                    border.width: 1
                    border.color: backend.outputDirectory !== "" ? theme.accent : "#272730"

                    RowLayout {
                        id: outRow
                        anchors.centerIn: parent
                        spacing: 6

                        Text {
                            text: qsTr("Out:")
                            color: "#777788"
                            font.pixelSize: 12
                        }

                        Text {
                            text: backend.outputDirectoryLabel
                            color: "#e6e6ee"
                            font.pixelSize: 12
                            font.weight: Font.Medium
                            elide: Text.ElideMiddle
                            Layout.maximumWidth: 130
                        }

                        Rectangle {
                            visible: backend.outputDirectory !== ""
                            width: 16
                            height: 16
                            radius: Math.min(4, theme.radius)
                            color: resetHover.hovered ? "#343440" : "transparent"

                            Text {
                                anchors.centerIn: parent
                                text: "×"
                                color: "#a0a0b0"
                                font.pixelSize: 12
                            }
                            HoverHandler { id: resetHover; cursorShape: Qt.PointingHandCursor }
                            TapHandler { onTapped: backend.resetOutputDirectory() }
                        }
                    }

                    HoverHandler { id: outHover; cursorShape: Qt.PointingHandCursor }
                    TapHandler { onTapped: backend.chooseOutputDirectory() }
                }

                // Open button
                Rectangle {
                    implicitWidth: openLbl.implicitWidth + 24
                    implicitHeight: 34
                    radius: theme.radius
                    color: openHover.hovered ? "#23232c" : "#18181f"
                    border.width: 1
                    border.color: "#2b2b36"

                    Text {
                        id: openLbl
                        anchors.centerIn: parent
                        text: qsTr("Open")
                        color: "#ececf2"
                        font.pixelSize: 13
                        font.weight: Font.Medium
                    }

                    HoverHandler { id: openHover; cursorShape: Qt.PointingHandCursor }
                    TapHandler { onTapped: backend.openFileDialog() }
                }

                // Shortcuts button
                Rectangle {
                    width: 34
                    height: 34
                    radius: theme.radius
                    color: helpHover.hovered ? "#23232c" : "#18181f"
                    border.width: 1
                    border.color: win.helpVisible ? theme.accent : "#2b2b36"

                    Text {
                        anchors.centerIn: parent
                        text: "?"
                        color: win.helpVisible ? theme.accent : "#b0b0c0"
                        font.pixelSize: 14
                        font.weight: Font.DemiBold
                    }

                    HoverHandler { id: helpHover; cursorShape: Qt.PointingHandCursor }
                    TapHandler { onTapped: win.helpVisible = !win.helpVisible }
                }
            }

            // Center stage: Radial Wheel
            RadialWheel {
                id: wheel
                Layout.fillWidth: true
                Layout.fillHeight: true
                dragActive: windowDrop.containsDrag
                formatBytesFn: win.formatBytes
            }

            // Result / error / QR notification banner
            ResultBanner {
                Layout.fillWidth: true
                formatBytesFn: win.formatBytes
            }

            // Bottom queued files strip
            FileStrip {
                Layout.fillWidth: true
                visible: backend.fileCount > 0
                formatBytesFn: win.formatBytes
            }
        }

        // Subtle drag border highlight across the window
        Rectangle {
            anchors.fill: parent
            anchors.margins: 8
            radius: theme.radius
            color: "transparent"
            border.width: 2
            border.color: theme.accent
            visible: windowDrop.containsDrag
            opacity: 0.85
        }

        // Shortcuts overlay (?)
        ShortcutsOverlay {
            anchors.fill: parent
            visible: win.helpVisible
            onDismissed: win.helpVisible = false
        }

        // Confirm quit while conversion is running
        Rectangle {
            anchors.fill: parent
            color: "#cc09090c"
            visible: win.quitConfirmVisible
            z: 50

            MouseArea { anchors.fill: parent; onClicked: win.quitConfirmVisible = false }

            Rectangle {
                anchors.centerIn: parent
                width: Math.min(420, parent.width - 48)
                implicitHeight: quitCol.implicitHeight + 40
                radius: theme.radius
                color: "#16161b"
                border.width: 1
                border.color: "#2c2c36"

                ColumnLayout {
                    id: quitCol
                    anchors.fill: parent
                    anchors.margins: 20
                    spacing: 14

                    Text {
                        text: qsTr("Conversion in progress")
                        color: "#f4f4f8"
                        font.pixelSize: 16
                        font.weight: Font.DemiBold
                    }

                    Text {
                        Layout.fillWidth: true
                        text: qsTr("Cancel the active conversion and quit Citrus?")
                        color: "#a8a8b8"
                        font.pixelSize: 13
                        wrapMode: Text.WordWrap
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 10
                        Item { Layout.fillWidth: true }

                        Rectangle {
                            implicitWidth: keepLbl.implicitWidth + 24
                            implicitHeight: 34
                            radius: theme.radius
                            color: keepHover.hovered ? "#262630" : "#1e1e26"
                            border.width: 1
                            border.color: "#32323e"

                            Text {
                                id: keepLbl
                                anchors.centerIn: parent
                                text: qsTr("Keep running")
                                color: "#e6e6ee"
                                font.pixelSize: 13
                            }
                            HoverHandler { id: keepHover; cursorShape: Qt.PointingHandCursor }
                            TapHandler { onTapped: win.quitConfirmVisible = false }
                        }

                        Rectangle {
                            implicitWidth: quitNowLbl.implicitWidth + 24
                            implicitHeight: 34
                            radius: theme.radius
                            color: theme.accent

                            Text {
                                id: quitNowLbl
                                anchors.centerIn: parent
                                text: qsTr("Cancel and quit")
                                color: theme.accentForeground
                                font.pixelSize: 13
                                font.weight: Font.DemiBold
                            }
                            HoverHandler { cursorShape: Qt.PointingHandCursor }
                            TapHandler {
                                onTapped: {
                                    backend.cancel()
                                    Qt.quit()
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
