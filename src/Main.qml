import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

ApplicationWindow {
    id: win
    width: 420
    height: 420
    visible: false
    title: "Citrus"
    color: "transparent"
    flags: Qt.FramelessWindowHint

    Material.theme: Material.Dark
    Material.accent: theme.accent
    Material.roundedScale: theme.radius

    property bool helpVisible: false
    property bool resultHovered: false

    readonly property bool showingResult: backend.statusKind !== "" && !backend.busy
    readonly property bool showingWheel: !showingResult && (backend.hasActiveFiles || backend.busy)
    readonly property bool showingOrb: !showingResult && !showingWheel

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

    // Keep the Wayland input mask tightly matched to the visible floating shape
    // so clicks outside pass straight through to apps underneath.
    function syncOverlayState() {
        if (!overlay)
            return
        if (win.helpVisible) {
            overlay.clearMask()
            overlay.setExclusiveKeyboard(true)
            return
        }
        if (win.showingResult) {
            overlay.setPillMask(384, 92)
            overlay.setExclusiveKeyboard(false)
            return
        }
        if (win.showingWheel) {
            overlay.setCircularMask(404)
            // Keep OnDemand while dragging from another app; Exclusive when ready for keys.
            overlay.setExclusiveKeyboard(!backend.previewingDrag)
            return
        }
        overlay.setCircularMask(178)
        overlay.setExclusiveKeyboard(false)
    }

    onHelpVisibleChanged: syncOverlayState()
    onShowingResultChanged: {
        syncOverlayState()
        if (showingResult && backend.statusKind === "success" && backend.qrResult === "") {
            autoDismissBar.restart()
        } else {
            autoDismissBar.stop()
        }
    }
    onShowingWheelChanged: syncOverlayState()
    Component.onCompleted: syncOverlayState()

    Connections {
        target: backend
        function onFilesChanged() { win.syncOverlayState() }
        function onBusyChanged() { win.syncOverlayState() }
        function onStatusChanged() {
            win.syncOverlayState()
            if (backend.statusKind === "success" && !backend.busy && backend.qrResult === "") {
                autoDismissBar.restart()
            } else {
                autoDismissBar.stop()
            }
        }
    }

    // Auto-dismiss progress timer (pauses while hovered so Undo/Reveal are effortless)
    QtObject {
        id: autoDismissBar
        property real progress: 1.0
        property bool running: false

        function restart() {
            progress = 1.0
            running = true
            dismissTick.restart()
        }

        function stop() {
            running = false
            dismissTick.stop()
            progress = 1.0
        }
    }

    Timer {
        id: dismissTick
        interval: 40
        repeat: true
        onTriggered: {
            if (!autoDismissBar.running || win.resultHovered || win.helpVisible)
                return
            autoDismissBar.progress = Math.max(0.0, autoDismissBar.progress - (40.0 / 2400.0))
            if (autoDismissBar.progress <= 0.0) {
                autoDismissBar.stop()
                Qt.quit()
            }
        }
    }

    // Keyboard shortcuts
    Shortcut { sequence: "?"; context: Qt.ApplicationShortcut; onActivated: win.helpVisible = !win.helpVisible }
    Shortcut { sequence: "F1"; context: Qt.ApplicationShortcut; onActivated: win.helpVisible = !win.helpVisible }
    Shortcut {
        sequence: "Q"
        context: Qt.ApplicationShortcut
        onActivated: {
            if (backend.busy)
                backend.cancel()
            Qt.quit()
        }
    }
    Shortcut {
        sequence: "Escape"
        context: Qt.ApplicationShortcut
        onActivated: {
            if (win.helpVisible)
                win.helpVisible = false
            else if (backend.busy)
                backend.cancel()
            else
                Qt.quit()
        }
    }
    Shortcut {
        sequence: "Space"
        context: Qt.ApplicationShortcut
        enabled: !win.helpVisible && !win.showingResult
        onActivated: backend.runSelectedAction()
    }
    Shortcut {
        sequence: "Return"
        context: Qt.ApplicationShortcut
        enabled: !win.helpVisible && !win.showingResult
        onActivated: backend.runSelectedAction()
    }
    Shortcut {
        sequence: "Tab"
        context: Qt.ApplicationShortcut
        enabled: !win.helpVisible && !win.showingResult
        onActivated: backend.toggleMode()
    }
    Shortcut {
        sequence: "O"
        context: Qt.ApplicationShortcut
        enabled: !win.helpVisible
        onActivated: backend.openFileDialog()
    }
    Shortcut {
        sequence: "D"
        context: Qt.ApplicationShortcut
        enabled: !win.helpVisible
        onActivated: backend.chooseOutputDirectory()
    }
    Shortcut {
        sequence: "X"
        context: Qt.ApplicationShortcut
        enabled: !win.helpVisible
        onActivated: backend.clearFiles()
    }
    Shortcut {
        sequence: "Backspace"
        context: Qt.ApplicationShortcut
        enabled: !win.helpVisible
        onActivated: backend.clearFiles()
    }
    Shortcut {
        sequences: [StandardKey.Paste]
        context: Qt.ApplicationShortcut
        enabled: !win.helpVisible
        onActivated: backend.pasteFromClipboard()
    }
    Shortcut {
        sequences: [StandardKey.Undo]
        context: Qt.ApplicationShortcut
        enabled: !win.helpVisible
        onActivated: {
            autoDismissBar.stop()
            backend.undo()
        }
    }
    Shortcut {
        sequences: [StandardKey.Redo]
        context: Qt.ApplicationShortcut
        enabled: !win.helpVisible
        onActivated: backend.redo()
    }
    Shortcut { sequence: "Right"; context: Qt.ApplicationShortcut; enabled: !win.helpVisible; onActivated: backend.stepSelection(1) }
    Shortcut { sequence: "Down"; context: Qt.ApplicationShortcut; enabled: !win.helpVisible; onActivated: backend.stepSelection(1) }
    Shortcut { sequence: "L"; context: Qt.ApplicationShortcut; enabled: !win.helpVisible; onActivated: backend.stepSelection(1) }
    Shortcut { sequence: "Left"; context: Qt.ApplicationShortcut; enabled: !win.helpVisible; onActivated: backend.stepSelection(-1) }
    Shortcut { sequence: "Up"; context: Qt.ApplicationShortcut; enabled: !win.helpVisible; onActivated: backend.stepSelection(-1) }
    Shortcut { sequence: "H"; context: Qt.ApplicationShortcut; enabled: !win.helpVisible; onActivated: backend.stepSelection(-1) }

    // Shift + Arrow keys nudge the floating overlay on screen
    Shortcut { sequence: "Shift+Left"; context: Qt.ApplicationShortcut; enabled: !win.helpVisible && overlay; onActivated: overlay.moveBy(-60, 0) }
    Shortcut { sequence: "Shift+Right"; context: Qt.ApplicationShortcut; enabled: !win.helpVisible && overlay; onActivated: overlay.moveBy(60, 0) }
    Shortcut { sequence: "Shift+Up"; context: Qt.ApplicationShortcut; enabled: !win.helpVisible && overlay; onActivated: overlay.moveBy(0, -60) }
    Shortcut { sequence: "Shift+Down"; context: Qt.ApplicationShortcut; enabled: !win.helpVisible && overlay; onActivated: overlay.moveBy(0, 60) }

    Shortcut { sequence: "1"; context: Qt.ApplicationShortcut; enabled: !win.helpVisible && win.showingWheel; onActivated: backend.runActionByIndex(0) }
    Shortcut { sequence: "2"; context: Qt.ApplicationShortcut; enabled: !win.helpVisible && win.showingWheel; onActivated: backend.runActionByIndex(1) }
    Shortcut { sequence: "3"; context: Qt.ApplicationShortcut; enabled: !win.helpVisible && win.showingWheel; onActivated: backend.runActionByIndex(2) }
    Shortcut { sequence: "4"; context: Qt.ApplicationShortcut; enabled: !win.helpVisible && win.showingWheel; onActivated: backend.runActionByIndex(3) }
    Shortcut { sequence: "5"; context: Qt.ApplicationShortcut; enabled: !win.helpVisible && win.showingWheel; onActivated: backend.runActionByIndex(4) }
    Shortcut { sequence: "6"; context: Qt.ApplicationShortcut; enabled: !win.helpVisible && win.showingWheel; onActivated: backend.runActionByIndex(5) }
    Shortcut { sequence: "7"; context: Qt.ApplicationShortcut; enabled: !win.helpVisible && win.showingWheel; onActivated: backend.runActionByIndex(6) }
    Shortcut { sequence: "8"; context: Qt.ApplicationShortcut; enabled: !win.helpVisible && win.showingWheel; onActivated: backend.runActionByIndex(7) }

    Item {
        id: root
        anchors.fill: parent
        LayoutMirroring.enabled: Qt.application.layoutDirection === Qt.RightToLeft
        LayoutMirroring.childrenInherit: true

        // Full-overlay DropArea: expands orb -> radial wheel live on drag enter
        // and converts immediately when dropped onto a specific radial slice.
        DropArea {
            id: overlayDrop
            anchors.fill: parent
            keys: ["text/uri-list"]

            onEntered: function(drag) {
                if (drag.hasUrls) {
                    backend.previewUrls(drag.urls)
                    win.syncOverlayState()
                    const idx = wheel.sliceAt(drag.x, drag.y)
                    if (idx >= 0)
                        backend.selectSlice(idx)
                }
            }

            onPositionChanged: function(drag) {
                const idx = wheel.sliceAt(drag.x, drag.y)
                if (idx >= 0)
                    backend.selectSlice(idx)
            }

            onExited: {
                backend.clearPreview()
                win.syncOverlayState()
            }

            onDropped: function(drop) {
                if (drop.hasUrls) {
                    const idx = wheel.sliceAt(drop.x, drop.y)
                    backend.dropAndRun(drop.urls, idx)
                    drop.acceptProposedAction()
                }
            }
        }

        // Pure floating radial wheel / drop-orb
        RadialWheel {
            id: wheel
            anchors.fill: parent
            visible: !win.showingResult && !win.helpVisible
            dragActive: overlayDrop.containsDrag
            formatBytesFn: win.formatBytes
            onRequestDismiss: Qt.quit()
            onRequestHelp: win.helpVisible = true
        }

        // Sleek floating result pill after conversion (auto-dismisses cleanly)
        ResultBanner {
            anchors.centerIn: parent
            width: 376
            visible: win.showingResult && !win.helpVisible
            formatBytesFn: win.formatBytes
            autoDismissProgress: autoDismissBar.running ? autoDismissBar.progress : 0.0
            onHoveredChanged: win.resultHovered = hovered
            onRequestDismiss: Qt.quit()
        }

        // Compact floating help & shortcuts card (? / F1)
        ShortcutsOverlay {
            anchors.centerIn: parent
            width: 396
            height: 404
            visible: win.helpVisible
            onDismissed: win.helpVisible = false
        }
    }
}
