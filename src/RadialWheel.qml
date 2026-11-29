import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

Item {
    id: wheelRoot

    property bool dragActive: false
    property var formatBytesFn: null

    signal requestDismiss()
    signal requestHelp()

    readonly property var actions: backend.wheelActions
    readonly property int sliceCount: actions ? actions.length : 0
    readonly property bool hasFiles: backend.hasActiveFiles
    readonly property real outerRadius: 194
    readonly property real innerRadius: 84
    readonly property real midRadius: (outerRadius + innerRadius) * 0.5
    readonly property var activeAction: (sliceCount > 0 && backend.selectedIndex >= 0 && backend.selectedIndex < sliceCount)
                                        ? actions[backend.selectedIndex] : null

    function sliceAt(px, py) {
        if (!hasFiles || sliceCount === 0)
            return -1
        const dx = px - width / 2
        const dy = py - height / 2
        const dist = Math.sqrt(dx * dx + dy * dy)
        if (dist < innerRadius || dist > outerRadius + 8)
            return -1

        const sliceAngle = (Math.PI * 2) / sliceCount
        let angle = Math.atan2(dy, dx) + Math.PI / 2 + sliceAngle / 2
        while (angle < 0)
            angle += Math.PI * 2
        while (angle >= Math.PI * 2)
            angle -= Math.PI * 2
        return Math.floor(angle / sliceAngle) % sliceCount
    }

    function isInHub(px, py) {
        const dx = px - width / 2
        const dy = py - height / 2
        return Math.sqrt(dx * dx + dy * dy) < innerRadius
    }

    HoverHandler {
        id: wheelHover
        onPointChanged: {
            if (!wheelRoot.hasFiles || backend.busy)
                return
            const idx = wheelRoot.sliceAt(point.position.x, point.position.y)
            if (idx >= 0)
                backend.selectSlice(idx)
        }
    }

    MouseArea {
        id: interactionArea
        anchors.fill: parent
        acceptedButtons: Qt.LeftButton | Qt.MiddleButton | Qt.RightButton
        hoverEnabled: false

        property bool canDragOverlay: false
        property bool draggingOverlay: false
        property real pressX: 0
        property real pressY: 0
        property real lastMoveTime: 0

        onPressed: function(mouse) {
            pressX = mouse.x
            pressY = mouse.y
            draggingOverlay = false
            // Allow dragging the floating overlay from:
            // - anywhere on the compact drop-orb
            // - the wheel's center hub
            // - middle-button or Alt+left-drag anywhere on the wheel
            const onOrb = !wheelRoot.hasFiles && Math.hypot(mouse.x - width / 2, mouse.y - height / 2) <= 86
            const onHub = wheelRoot.hasFiles && wheelRoot.isInHub(mouse.x, mouse.y)
            const forceDrag = (mouse.button === Qt.MiddleButton) || (mouse.modifiers & Qt.AltModifier)
            canDragOverlay = (mouse.button === Qt.LeftButton && (onOrb || onHub)) || forceDrag
        }

        onPositionChanged: function(mouse) {
            if (!canDragOverlay || !overlay)
                return
            const dx = mouse.x - pressX
            const dy = mouse.y - pressY
            if (!draggingOverlay && Math.hypot(dx, dy) < 6)
                return
            draggingOverlay = true
            // Pace margin updates to ~60Hz so Hyprland moves the layer surface
            // before the next pointer delta arrives, preventing overshoot.
            const now = Date.now()
            if (now - lastMoveTime < 16)
                return
            lastMoveTime = now
            overlay.moveBy(Math.round(dx), Math.round(dy))
        }

        onReleased: function(mouse) {
            const wasDragging = draggingOverlay
            canDragOverlay = false
            draggingOverlay = false
            if (wasDragging || mouse.button === Qt.MiddleButton)
                return

            if (mouse.button === Qt.RightButton) {
                if (backend.busy)
                    backend.cancel()
                wheelRoot.requestDismiss()
                return
            }
            if (backend.busy)
                return
            if (!wheelRoot.hasFiles) {
                wheelRoot.openIfInsideOrb(mouse.x, mouse.y)
                return
            }
            const idx = wheelRoot.sliceAt(mouse.x, mouse.y)
            if (idx >= 0) {
                backend.runActionByIndex(idx)
                return
            }
            if (wheelRoot.isInHub(mouse.x, mouse.y))
                backend.runSelectedAction()
        }
    }

    function openIfInsideOrb(px, py) {
        const dx = px - width / 2
        const dy = py - height / 2
        if (Math.sqrt(dx * dx + dy * dy) <= 86)
            backend.openFileDialog()
    }

    // Compact floating drop-orb when waiting for files (leaves 95% of desktop clear)
    Item {
        id: orbContainer
        anchors.centerIn: parent
        width: 172
        height: 172
        visible: !wheelRoot.hasFiles && !backend.busy
        scale: visible ? 1.0 : 0.85
        opacity: visible ? 1.0 : 0.0
        Behavior on scale { NumberAnimation { duration: 140; easing.type: Easing.OutCubic } }

        Canvas {
            anchors.fill: parent
            property string accent: theme.accent
            property bool hovering: orbHover.hovered || wheelRoot.dragActive
            onAccentChanged: requestPaint()
            onHoveringChanged: requestPaint()

            onPaint: {
                const ctx = getContext("2d")
                ctx.clearRect(0, 0, width, height)
                const cx = width / 2
                const cy = height / 2
                const r = 78

                // Subtle dark halo so the orb reads crisply over bright windows
                ctx.beginPath()
                ctx.arc(cx, cy, r + 4, 0, Math.PI * 2)
                ctx.fillStyle = "rgba(0, 0, 0, 0.35)"
                ctx.fill()

                // Orb fill
                ctx.beginPath()
                ctx.arc(cx, cy, r, 0, Math.PI * 2)
                ctx.fillStyle = "rgba(17, 17, 22, 0.94)"
                ctx.fill()

                // Ring border
                ctx.beginPath()
                ctx.arc(cx, cy, r, 0, Math.PI * 2)
                ctx.lineWidth = hovering ? 2.2 : 1.5
                ctx.strokeStyle = hovering ? accent : "#343444"
                ctx.stroke()

                // Subtle inner dashed ring
                ctx.save()
                ctx.beginPath()
                ctx.arc(cx, cy, r - 9, 0, Math.PI * 2)
                ctx.setLineDash([5, 5])
                ctx.lineWidth = 1
                ctx.strokeStyle = hovering ? accent : "#282836"
                ctx.globalAlpha = hovering ? 0.6 : 0.8
                ctx.stroke()
                ctx.restore()
            }
        }

        HoverHandler { id: orbHover; cursorShape: Qt.PointingHandCursor }

        ColumnLayout {
            anchors.centerIn: parent
            width: 130
            spacing: 5

            // Minimal Citrus slice glyph
            Canvas {
                Layout.alignment: Qt.AlignHCenter
                width: 28
                height: 28
                property string accent: theme.accent
                onAccentChanged: requestPaint()
                onPaint: {
                    const ctx = getContext("2d")
                    ctx.clearRect(0, 0, width, height)
                    const cx = width / 2
                    const cy = height / 2
                    ctx.strokeStyle = accent
                    ctx.lineWidth = 2
                    ctx.beginPath()
                    ctx.arc(cx, cy, 11, 0, Math.PI * 2)
                    ctx.stroke()
                    for (let i = 0; i < 6; ++i) {
                        const a = (i * Math.PI) / 3 - Math.PI / 2
                        ctx.beginPath()
                        ctx.moveTo(cx + Math.cos(a) * 3.5, cy + Math.sin(a) * 3.5)
                        ctx.lineTo(cx + Math.cos(a) * 11, cy + Math.sin(a) * 11)
                        ctx.stroke()
                    }
                }
            }

            Text {
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignHCenter
                text: qsTr("Drop files")
                color: "#f4f4f8"
                font.pixelSize: 14
                font.weight: Font.DemiBold
            }

            Text {
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignHCenter
                text: qsTr("Drag · O · Esc")
                color: "#7e7e92"
                font.pixelSize: 10
            }

            // Clickable ? Help pill right on the drop-orb
            Rectangle {
                Layout.alignment: Qt.AlignHCenter
                Layout.topMargin: 2
                implicitWidth: orbHelpLbl.implicitWidth + 14
                implicitHeight: 18
                radius: Math.min(4, theme.radius)
                color: orbHelpMouse.containsMouse ? "#2a2a38" : "#1c1c26"
                border.width: 1
                border.color: orbHelpMouse.containsMouse ? theme.accent : "#303042"

                Text {
                    id: orbHelpLbl
                    anchors.centerIn: parent
                    text: qsTr("? Help")
                    color: orbHelpMouse.containsMouse ? theme.accent : "#9090a6"
                    font.pixelSize: 9
                    font.weight: Font.DemiBold
                }

                MouseArea {
                    id: orbHelpMouse
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: wheelRoot.requestHelp()
                }
            }
        }
    }

    // Pure floating transparent radial wheel (388px circle, zero window chrome)
    Item {
        id: activeWheel
        anchors.centerIn: parent
        width: wheelRoot.outerRadius * 2 + 12
        height: wheelRoot.outerRadius * 2 + 12
        visible: wheelRoot.hasFiles || backend.busy
        scale: visible ? 1.0 : 0.82
        Behavior on scale { NumberAnimation { duration: 130; easing.type: Easing.OutCubic } }

        Canvas {
            id: wheelCanvas
            anchors.fill: parent
            property int selected: backend.selectedIndex
            property int count: wheelRoot.sliceCount
            property var items: wheelRoot.actions
            property string accent: theme.accent
            property bool isBusy: backend.busy
            property real progress: backend.progressFraction

            onSelectedChanged: requestPaint()
            onCountChanged: requestPaint()
            onItemsChanged: requestPaint()
            onAccentChanged: requestPaint()
            onIsBusyChanged: requestPaint()
            onProgressChanged: requestPaint()
            onWidthChanged: requestPaint()

            onPaint: {
                const ctx = getContext("2d")
                ctx.clearRect(0, 0, width, height)
                const cx = width / 2
                const cy = height / 2
                const rOut = wheelRoot.outerRadius
                const rIn = wheelRoot.innerRadius + 4

                if (count <= 0)
                    return

                // Crisp dark outer halo + backing disc so bright pages underneath
                // never bleed through the thin seams between slices.
                ctx.beginPath()
                ctx.arc(cx, cy, rOut + 5, 0, Math.PI * 2)
                ctx.fillStyle = "rgba(0, 0, 0, 0.45)"
                ctx.fill()

                ctx.beginPath()
                ctx.arc(cx, cy, rOut + 1, 0, Math.PI * 2)
                ctx.fillStyle = "rgba(10, 10, 14, 0.90)"
                ctx.fill()

                const sliceAngle = (Math.PI * 2) / count
                const gapAngle = count > 1 ? 0.024 : 0.0

                for (let i = 0; i < count; ++i) {
                    const start = -Math.PI / 2 - sliceAngle / 2 + i * sliceAngle + gapAngle / 2
                    const end = start + sliceAngle - gapAngle
                    const item = items[i]
                    const isSelected = (i === selected) && !isBusy
                    const isAvailable = item ? item.available : true

                    ctx.beginPath()
                    ctx.arc(cx, cy, rOut, start, end, false)
                    ctx.arc(cx, cy, rIn, end, start, true)
                    ctx.closePath()

                    if (isSelected && isAvailable) {
                        ctx.fillStyle = accent
                        ctx.fill()
                    } else if (isSelected && !isAvailable) {
                        ctx.fillStyle = "rgba(46, 28, 34, 0.96)"
                        ctx.fill()
                        ctx.strokeStyle = "#f7768e"
                        ctx.lineWidth = 1.5
                        ctx.stroke()
                    } else {
                        ctx.fillStyle = isAvailable ? "rgba(21, 21, 28, 0.95)" : "rgba(16, 16, 22, 0.90)"
                        ctx.fill()
                        ctx.strokeStyle = isAvailable ? "#2d2d3b" : "#22222c"
                        ctx.lineWidth = 1.2
                        ctx.stroke()
                    }
                }

                // Center hub (true circle)
                ctx.beginPath()
                ctx.arc(cx, cy, wheelRoot.innerRadius - 1, 0, Math.PI * 2)
                ctx.fillStyle = "rgba(14, 14, 19, 0.97)"
                ctx.fill()
                ctx.strokeStyle = "#303040"
                ctx.lineWidth = 1.5
                ctx.stroke()

                // Progress arc when converting
                if (isBusy) {
                    const p = Math.max(0.1, progress)
                    ctx.beginPath()
                    ctx.arc(cx, cy, wheelRoot.innerRadius - 1, -Math.PI / 2, -Math.PI / 2 + Math.PI * 2 * p, false)
                    ctx.strokeStyle = accent
                    ctx.lineWidth = 3.5
                    ctx.stroke()
                }
            }
        }

        // Radial slice labels
        Repeater {
            model: wheelRoot.actions

            Item {
                required property var modelData
                required property int index

                readonly property real sliceAngle: (Math.PI * 2) / Math.max(1, wheelRoot.sliceCount)
                readonly property real midAngle: -Math.PI / 2 + index * sliceAngle
                readonly property bool isSelected: index === backend.selectedIndex && !backend.busy
                readonly property bool isAvailable: modelData.available

                width: 98
                height: 42
                x: activeWheel.width / 2 + Math.cos(midAngle) * wheelRoot.midRadius - width / 2
                y: activeWheel.height / 2 + Math.sin(midAngle) * wheelRoot.midRadius - height / 2

                Column {
                    anchors.centerIn: parent
                    width: parent.width
                    spacing: 1

                    Text {
                        width: parent.width
                        horizontalAlignment: Text.AlignHCenter
                        text: String(index + 1)
                        color: isSelected && isAvailable ? theme.accentForeground
                             : isAvailable ? "#6d6d82" : "#484858"
                        opacity: isSelected && isAvailable ? 0.72 : 1.0
                        font.pixelSize: 10
                        font.weight: Font.DemiBold
                    }

                    Text {
                        width: parent.width
                        horizontalAlignment: Text.AlignHCenter
                        text: modelData.label
                        color: isSelected && isAvailable ? theme.accentForeground
                             : isAvailable ? "#f2f2f8" : "#646476"
                        font.pixelSize: wheelRoot.sliceCount > 6 ? 12 : 13
                        font.weight: Font.DemiBold
                        elide: Text.ElideRight
                    }
                }
            }
        }

        // Center hub content
        Item {
            anchors.centerIn: parent
            width: wheelRoot.innerRadius * 1.66
            height: wheelRoot.innerRadius * 1.66

            ColumnLayout {
                anchors.centerIn: parent
                width: parent.width
                spacing: 4
                visible: !backend.busy

                // Clickable Convert / Tools pill right inside the hub (Tab flips)
                Rectangle {
                    Layout.alignment: Qt.AlignHCenter
                    implicitWidth: modeRow.implicitWidth + 14
                    implicitHeight: 20
                    radius: Math.min(4, theme.radius)
                    color: modeHubMouse.containsMouse ? "#292938" : "#1e1e28"
                    border.width: 1
                    border.color: modeHubMouse.containsMouse ? theme.accent : "#323244"

                    RowLayout {
                        id: modeRow
                        anchors.centerIn: parent
                        spacing: 4

                        Text {
                            text: backend.mode === "convert" ? qsTr("Convert") : qsTr("Tools")
                            color: theme.accent
                            font.pixelSize: 10
                            font.weight: Font.DemiBold
                        }

                        Text {
                            text: "⇄"
                            color: "#77778c"
                            font.pixelSize: 10
                        }
                    }

                    MouseArea {
                        id: modeHubMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: backend.toggleMode()
                    }
                }

                // Active slice title
                Text {
                    Layout.fillWidth: true
                    horizontalAlignment: Text.AlignHCenter
                    text: wheelRoot.activeAction ? wheelRoot.activeAction.label : ""
                    color: "#f6f6fa"
                    font.pixelSize: 18
                    font.weight: Font.Bold
                    elide: Text.ElideRight
                }

                // Active slice detail or disabled reason
                Text {
                    Layout.fillWidth: true
                    horizontalAlignment: Text.AlignHCenter
                    text: {
                        if (!wheelRoot.activeAction)
                            return ""
                        if (!wheelRoot.activeAction.available)
                            return wheelRoot.activeAction.disabledReason
                        return wheelRoot.activeAction.subtitle
                    }
                    color: (wheelRoot.activeAction && !wheelRoot.activeAction.available) ? "#f7768e" : "#9898ac"
                    font.pixelSize: 11
                    elide: Text.ElideRight
                }

                // Loaded file name / count + size
                Text {
                    Layout.fillWidth: true
                    Layout.topMargin: 2
                    horizontalAlignment: Text.AlignHCenter
                    text: {
                        void translator.language
                        const sizeStr = wheelRoot.formatBytesFn ? wheelRoot.formatBytesFn(backend.totalInputBytes) : ""
                        if (backend.fileCount === 1 && backend.files.length === 1)
                            return backend.files[0].name
                        return qsTr("%n files", "", backend.fileCount) + (sizeStr ? " · " + sizeStr : "")
                    }
                    color: "#75758a"
                    font.pixelSize: 10
                    elide: Text.ElideMiddle
                }

                // Subtle drag hint or clickable ? Help pill
                Text {
                    Layout.fillWidth: true
                    horizontalAlignment: Text.AlignHCenter
                    visible: backend.previewingDrag
                    text: qsTr("Drop on slice")
                    color: theme.accent
                    font.pixelSize: 9
                    font.weight: Font.DemiBold
                }

                Rectangle {
                    Layout.alignment: Qt.AlignHCenter
                    visible: !backend.previewingDrag
                    implicitWidth: hubHelpLbl.implicitWidth + 12
                    implicitHeight: 16
                    radius: Math.min(4, theme.radius)
                    color: hubHelpMouse.containsMouse ? "#292938" : "transparent"
                    border.width: hubHelpMouse.containsMouse ? 1 : 0
                    border.color: theme.accent

                    Text {
                        id: hubHelpLbl
                        anchors.centerIn: parent
                        text: qsTr("? Help · Tab · Esc")
                        color: hubHelpMouse.containsMouse ? theme.accent : "#5c5c70"
                        font.pixelSize: 9
                        font.weight: Font.Medium
                    }

                    MouseArea {
                        id: hubHelpMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: wheelRoot.requestHelp()
                    }
                }
            }

            // Busy progress inside center hub
            ColumnLayout {
                anchors.centerIn: parent
                width: parent.width
                spacing: 4
                visible: backend.busy

                Text {
                    Layout.fillWidth: true
                    horizontalAlignment: Text.AlignHCenter
                    text: {
                        void translator.language
                        return qsTr("%1 / %2").arg(backend.progressCurrent).arg(backend.progressTotal)
                    }
                    color: theme.accent
                    font.pixelSize: 20
                    font.weight: Font.Bold
                }

                Text {
                    Layout.fillWidth: true
                    horizontalAlignment: Text.AlignHCenter
                    text: backend.progressFile
                    color: "#e6e6ee"
                    font.pixelSize: 11
                    elide: Text.ElideMiddle
                }

                Text {
                    Layout.fillWidth: true
                    horizontalAlignment: Text.AlignHCenter
                    text: qsTr("Esc to cancel")
                    color: "#777788"
                    font.pixelSize: 10
                }
            }
        }
    }
}
