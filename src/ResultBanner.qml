import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

Rectangle {
    id: banner
    implicitHeight: bannerRow.implicitHeight + 24
    radius: theme.radius
    color: backend.statusKind === "error" ? "#f523151a"
         : backend.statusKind === "success" ? "#f5131c18"
         : "#f516161e"
    border.width: 1.5
    border.color: backend.statusKind === "error" ? "#7a3648"
                : backend.statusKind === "success" ? "#31604a"
                : "#323242"
    clip: true

    property var formatBytesFn: null
    property real autoDismissProgress: 0.0
    readonly property bool hovered: pillHover.hovered

    signal requestDismiss()

    HoverHandler { id: pillHover }

    function savingsText() {
        void translator.language
        if (backend.lastInputBytes <= 0 || backend.lastOutputBytes <= 0 || !formatBytesFn)
            return ""
        const before = formatBytesFn(backend.lastInputBytes)
        const after = formatBytesFn(backend.lastOutputBytes)
        const diff = backend.lastInputBytes - backend.lastOutputBytes
        const pct = Math.round((Math.abs(diff) / backend.lastInputBytes) * 100)
        if (diff > 0 && pct > 0)
            return qsTr("%1 → %2 (-%3%)").arg(before).arg(after).arg(pct)
        if (diff < 0 && pct > 0)
            return qsTr("%1 → %2 (+%3%)").arg(before).arg(after).arg(pct)
        return qsTr("%1 → %2").arg(before).arg(after)
    }

    RowLayout {
        id: bannerRow
        anchors.fill: parent
        anchors.margins: 12
        anchors.leftMargin: 14
        anchors.rightMargin: 10
        spacing: 10

        Rectangle {
            width: 8
            height: 8
            radius: 4
            color: backend.statusKind === "error" ? "#f7768e"
                 : backend.statusKind === "success" ? "#9ece6a"
                 : theme.accent
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 2

            RowLayout {
                Layout.fillWidth: true
                spacing: 6

                Text {
                    text: backend.statusTitle
                    color: "#f4f4f8"
                    font.pixelSize: 13
                    font.weight: Font.DemiBold
                }

                Text {
                    visible: banner.savingsText() !== ""
                    text: banner.savingsText()
                    color: "#9ece6a"
                    font.pixelSize: 11
                    font.weight: Font.Medium
                    elide: Text.ElideRight
                    Layout.fillWidth: true
                }
            }

            Text {
                Layout.fillWidth: true
                visible: backend.statusDetail !== ""
                text: backend.qrResult !== "" ? backend.qrResult : backend.statusDetail
                color: "#b4b4c6"
                font.pixelSize: 11
                elide: Text.ElideMiddle
            }
        }

        Rectangle {
            visible: backend.qrResult !== ""
            implicitWidth: copyLbl.implicitWidth + 14
            implicitHeight: 28
            radius: Math.min(4, theme.radius)
            color: theme.accent

            Text {
                id: copyLbl
                anchors.centerIn: parent
                text: qsTr("Copy")
                color: theme.accentForeground
                font.pixelSize: 11
                font.weight: Font.DemiBold
            }
            HoverHandler { cursorShape: Qt.PointingHandCursor }
            TapHandler { onTapped: backend.copyQrResult() }
        }

        Rectangle {
            visible: backend.lastOutputPath !== ""
            implicitWidth: revealLbl.implicitWidth + 14
            implicitHeight: 28
            radius: Math.min(4, theme.radius)
            color: revealHover.hovered ? "#2a2a38" : "#1f1f2a"
            border.width: 1
            border.color: "#363646"

            Text {
                id: revealLbl
                anchors.centerIn: parent
                text: qsTr("Reveal")
                color: "#ececf2"
                font.pixelSize: 11
                font.weight: Font.Medium
            }
            HoverHandler { id: revealHover; cursorShape: Qt.PointingHandCursor }
            TapHandler {
                onTapped: {
                    backend.revealLastOutput()
                    banner.requestDismiss()
                }
            }
        }

        Rectangle {
            visible: backend.statusKind === "success" && backend.canUndo && backend.lastOutputPath !== ""
            implicitWidth: undoLbl.implicitWidth + 14
            implicitHeight: 28
            radius: Math.min(4, theme.radius)
            color: undoHover.hovered ? "#2a2a38" : "#1f1f2a"
            border.width: 1
            border.color: "#363646"

            Text {
                id: undoLbl
                anchors.centerIn: parent
                text: qsTr("Undo")
                color: "#c4c4d4"
                font.pixelSize: 11
                font.weight: Font.Medium
            }
            HoverHandler { id: undoHover; cursorShape: Qt.PointingHandCursor }
            TapHandler { onTapped: backend.undo() }
        }

        Rectangle {
            width: 22
            height: 22
            radius: Math.min(4, theme.radius)
            color: closeHover.hovered ? "#2e2e3c" : "transparent"

            Text {
                anchors.centerIn: parent
                text: "×"
                color: "#9090a4"
                font.pixelSize: 14
            }
            HoverHandler { id: closeHover; cursorShape: Qt.PointingHandCursor }
            TapHandler { onTapped: banner.requestDismiss() }
        }
    }

    // Subtle shrinking auto-dismiss progress hairline along bottom edge
    Rectangle {
        visible: banner.autoDismissProgress > 0.0
        anchors.left: parent.left
        anchors.bottom: parent.bottom
        height: 2
        width: parent.width * banner.autoDismissProgress
        color: theme.accent
    }
}
