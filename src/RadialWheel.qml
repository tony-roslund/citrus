import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

Item {
    id: wheelRoot

    property bool dragActive: false
    property var formatBytesFn: null

    readonly property var actions: backend.wheelActions
    readonly property int sliceCount: actions ? actions.length : 0
    readonly property bool hasFiles: backend.fileCount > 0
    readonly property real outerRadius: Math.min(208, Math.max(136, Math.min(width, height) * 0.45))
    readonly property real innerRadius: outerRadius * 0.44
    readonly property real midRadius: (outerRadius + innerRadius) * 0.5
    readonly property var activeAction: (sliceCount > 0 && backend.selectedIndex >= 0 && backend.selectedIndex < sliceCount)
                                        ? actions[backend.selectedIndex] : null

    // Map pointer coordinates relative to the wheel center to a slice index.
    function sliceAt(px, py) {
        if (!hasFiles || sliceCount === 0)
            return -1
        const dx = px - width / 2
        const dy = py - height / 2
        const dist = Math.sqrt(dx * dx + dy * dy)
        if (dist < innerRadius || dist > outerRadius + 10)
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

    // Track pointer smoothly across the radial wheel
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
        anchors.fill: parent
        hoverEnabled: false
        cursorShape: {
            if (!wheelRoot.hasFiles)
                return Qt.PointingHandCursor
            return Qt.ArrowCursor
        }
        onClicked: function(mouse) {
            if (backend.busy)
                return
            if (!wheelRoot.hasFiles) {
                backend.openFileDialog()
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

    // Empty state: centered circular drop target matching the wheel geometry
    Item {
        anchors.centerIn: parent
        width: wheelRoot.outerRadius * 2
        height: wheelRoot.outerRadius * 2
        visible: !wheelRoot.hasFiles

        Canvas {
            id: emptyRing
            anchors.fill: parent
            property string accent: theme.accent
            property bool activeDrag: wheelRoot.dragActive
            onAccentChanged: requestPaint()
            onActiveDragChanged: requestPaint()
            onWidthChanged: requestPaint()

            onPaint: {
                const ctx = getContext("2d")
                ctx.clearRect(0, 0, width, height)
                const cx = width / 2
                const cy = height / 2
                const r = Math.min(cx, cy) - 8

                // Soft circular fill
                ctx.beginPath()
                ctx.arc(cx, cy, r, 0, Math.PI * 2)
                ctx.fillStyle = activeDrag ? "#1c1d26" : "#131318"
                ctx.fill()

                // Dashed outer ring
                ctx.save()
                ctx.beginPath()
                ctx.arc(cx, cy, r, 0, Math.PI * 2)
                ctx.setLineDash([8, 7])
                ctx.lineWidth = activeDrag ? 2.5 : 1.5
                ctx.strokeStyle = activeDrag ? accent : "#323240"
                ctx.stroke()
                ctx.restore()

                // Subtle citrus segment hint lines
                ctx.strokeStyle = "#1f1f28"
                ctx.lineWidth = 1
                for (let i = 0; i < 8; ++i) {
                    const a = (i * Math.PI) / 4 - Math.PI / 2
                    ctx.beginPath()
                    ctx.moveTo(cx + Math.cos(a) * (r * 0.62), cy + Math.sin(a) * (r * 0.62))
                    ctx.lineTo(cx + Math.cos(a) * (r - 12), cy + Math.sin(a) * (r - 12))
                    ctx.stroke()
                }
            }
        }

        ColumnLayout {
            anchors.centerIn: parent
            width: parent.width * 0.72
            spacing: 10

            // Center emblem
            Rectangle {
                Layout.alignment: Qt.AlignHCenter
                width: 48
                height: 48
                radius: 24
                color: wheelRoot.dragActive ? theme.accent : "#1c1c24"
                border.width: 1
                border.color: wheelRoot.dragActive ? theme.accent : "#2f2f3c"

                Text {
                    anchors.centerIn: parent
                    text: "+"
                    color: wheelRoot.dragActive ? theme.accentForeground : theme.accent
                    font.pixelSize: 26
                    font.weight: Font.Normal
                }
            }

            Text {
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignHCenter
                text: wheelRoot.dragActive ? qsTr("Release to load files") : qsTr("Drop files here")
                color: "#f4f4f8"
                font.pixelSize: 20
                font.weight: Font.DemiBold
                wrapMode: Text.WordWrap
            }

            Text {
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignHCenter
                text: qsTr("Click, press O to browse, or Ctrl+V to paste")
                color: "#8e8ea0"
                font.pixelSize: 13
                wrapMode: Text.WordWrap
            }

            Text {
                Layout.fillWidth: true
                Layout.topMargin: 6
                horizontalAlignment: Text.AlignHCenter
                text: qsTr("Images · Video · Audio · PDF · Docs · Archives")
                color: "#5f5f72"
                font.pixelSize: 11
                wrapMode: Text.WordWrap
            }
        }
    }

    // Active radial wheel when files are loaded
    Item {
        id: activeWheel
        anchors.centerIn: parent
        width: wheelRoot.outerRadius * 2
        height: wheelRoot.outerRadius * 2
        visible: wheelRoot.hasFiles

        // Redraw wheel whenever actions, selection, mode, or theme changes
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
                const rOut = wheelRoot.outerRadius - 4
                const rIn = wheelRoot.innerRadius + 4

                if (count <= 0)
                    return

                const sliceAngle = (Math.PI * 2) / count
                const gapAngle = count > 1 ? 0.022 : 0.0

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
                        ctx.fillStyle = "#2b2226"
                        ctx.fill()
                        ctx.strokeStyle = "#f7768e"
                        ctx.lineWidth = 1.5
                        ctx.stroke()
                    } else {
                        ctx.fillStyle = isAvailable ? "#18181f" : "#131318"
                        ctx.fill()
                        ctx.strokeStyle = isAvailable ? "#282834" : "#1f1f26"
                        ctx.lineWidth = 1.2
                        ctx.stroke()
                    }
                }

                // Center hub background (true circle)
                ctx.beginPath()
                ctx.arc(cx, cy, wheelRoot.innerRadius - 2, 0, Math.PI * 2)
                ctx.fillStyle = "#111116"
                ctx.fill()
                ctx.strokeStyle = isBusy ? "#2a2a36" : "#2c2c38"
                ctx.lineWidth = 1.5
                ctx.stroke()

                // Animated progress ring on center hub while converting
                if (isBusy) {
                    const p = Math.max(0.08, progress)
                    ctx.beginPath()
                    ctx.arc(cx, cy, wheelRoot.innerRadius - 2, -Math.PI / 2, -Math.PI / 2 + Math.PI * 2 * p, false)
                    ctx.strokeStyle = accent
                    ctx.lineWidth = 3.5
                    ctx.stroke()
                }
            }
        }

        // Slice labels positioned around the radial ring
        Repeater {
            model: wheelRoot.actions

            Item {
                required property var modelData
                required property int index

                readonly property real sliceAngle: (Math.PI * 2) / Math.max(1, wheelRoot.sliceCount)
                readonly property real midAngle: -Math.PI / 2 + index * sliceAngle
                readonly property real labelRadius: wheelRoot.midRadius
                readonly property bool isSelected: index === backend.selectedIndex && !backend.busy
                readonly property bool isAvailable: modelData.available

                width: Math.min(108, wheelRoot.outerRadius * 0.56)
                height: 44
                x: activeWheel.width / 2 + Math.cos(midAngle) * labelRadius - width / 2
                y: activeWheel.height / 2 + Math.sin(midAngle) * labelRadius - height / 2

                Column {
                    anchors.centerIn: parent
                    width: parent.width
                    spacing: 2

                    Text {
                        width: parent.width
                        horizontalAlignment: Text.AlignHCenter
                        text: String(index + 1)
                        color: isSelected && isAvailable ? theme.accentForeground
                             : isAvailable ? "#6b6b7e" : "#444452"
                        opacity: isSelected && isAvailable ? 0.72 : 1.0
                        font.pixelSize: 10
                        font.weight: Font.DemiBold
                    }

                    Text {
                        width: parent.width
                        horizontalAlignment: Text.AlignHCenter
                        text: modelData.label
                        color: isSelected && isAvailable ? theme.accentForeground
                             : isAvailable ? "#f0f0f6" : "#626272"
                        font.pixelSize: wheelRoot.sliceCount > 6 ? 13 : 14
                        font.weight: Font.DemiBold
                        elide: Text.ElideRight
                    }
                }
            }
        }

        // Center hub content
        Item {
            anchors.centerIn: parent
            width: wheelRoot.innerRadius * 1.72
            height: wheelRoot.innerRadius * 1.72

            // Idle hub summary
            ColumnLayout {
                anchors.centerIn: parent
                width: parent.width
                spacing: 4
                visible: !backend.busy

                Rectangle {
                    Layout.alignment: Qt.AlignHCenter
                    implicitWidth: catLbl.implicitWidth + 14
                    implicitHeight: 20
                    radius: Math.min(4, theme.radius)
                    color: "#1e1e28"
                    border.width: 1
                    border.color: "#2e2e3c"

                    Text {
                        id: catLbl
                        anchors.centerIn: parent
                        text: backend.categoryLabel
                        color: theme.accent
                        font.pixelSize: 10
                        font.weight: Font.DemiBold
                    }
                }

                Text {
                    Layout.fillWidth: true
                    horizontalAlignment: Text.AlignHCenter
                    text: wheelRoot.activeAction ? wheelRoot.activeAction.label : ""
                    color: "#f4f4f8"
                    font.pixelSize: 18
                    font.weight: Font.Bold
                    elide: Text.ElideRight
                }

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
                    color: (wheelRoot.activeAction && !wheelRoot.activeAction.available) ? "#f7768e" : "#9696a8"
                    font.pixelSize: 11
                    elide: Text.ElideRight
                }

                Text {
                    Layout.fillWidth: true
                    Layout.topMargin: 2
                    horizontalAlignment: Text.AlignHCenter
                    text: {
                        void translator.language
                        const sizeStr = wheelRoot.formatBytesFn ? wheelRoot.formatBytesFn(backend.totalInputBytes) : ""
                        return qsTr("%n files", "", backend.fileCount) + (sizeStr ? " · " + sizeStr : "")
                    }
                    color: "#6b6b7e"
                    font.pixelSize: 10
                    elide: Text.ElideRight
                }
            }

            // Busy hub progress
            ColumnLayout {
                anchors.centerIn: parent
                width: parent.width
                spacing: 5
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

    // Mode hint strip underneath the wheel when loaded
    Text {
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 2
        visible: wheelRoot.hasFiles && !backend.busy
        text: backend.mode === "convert"
              ? qsTr("Space to convert · 1–8 quick pick · Tab for Tools")
              : qsTr("Space to run · 1–8 quick pick · Tab for Convert")
        color: "#6a6a7c"
        font.pixelSize: 12
    }
}
