import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

Rectangle {
    id: banner
    visible: backend.statusKind !== ""
    implicitHeight: visible ? bannerRow.implicitHeight + 20 : 0
    radius: theme.radius
    color: backend.statusKind === "error" ? "#23161a"
         : backend.statusKind === "success" ? "#151d1a"
         : "#181820"
    border.width: 1
    border.color: backend.statusKind === "error" ? "#663240"
                : backend.statusKind === "success" ? "#2a4e3d"
                : "#2d2d3a"

    property var formatBytesFn: null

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
        anchors.margins: 10
        anchors.leftMargin: 14
        anchors.rightMargin: 12
        spacing: 12

        // Status dot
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
                spacing: 8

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
                    font.pixelSize: 12
                    font.weight: Font.Medium
                }
            }

            Text {
                Layout.fillWidth: true
                visible: backend.statusDetail !== ""
                text: backend.qrResult !== "" ? backend.qrResult : backend.statusDetail
                color: "#b4b4c4"
                font.pixelSize: 12
                elide: Text.ElideMiddle
            }
        }

        // Copy button for QR code output
        Rectangle {
            visible: backend.qrResult !== ""
            implicitWidth: copyLbl.implicitWidth + 18
            implicitHeight: 30
            radius: Math.min(4, theme.radius)
            color: theme.accent

            Text {
                id: copyLbl
                anchors.centerIn: parent
                text: qsTr("Copy")
                color: theme.accentForeground
                font.pixelSize: 12
                font.weight: Font.DemiBold
            }
            HoverHandler { cursorShape: Qt.PointingHandCursor }
            TapHandler { onTapped: backend.copyQrResult() }
        }

        // Reveal in Folder button
        Rectangle {
            visible: backend.lastOutputPath !== ""
            implicitWidth: revealLbl.implicitWidth + 18
            implicitHeight: 30
            radius: Math.min(4, theme.radius)
            color: revealHover.hovered ? "#282834" : "#1f1f29"
            border.width: 1
            border.color: "#323242"

            Text {
                id: revealLbl
                anchors.centerIn: parent
                text: qsTr("Reveal")
                color: "#ececf2"
                font.pixelSize: 12
                font.weight: Font.Medium
            }
            HoverHandler { id: revealHover; cursorShape: Qt.PointingHandCursor }
            TapHandler { onTapped: backend.revealLastOutput() }
        }

        // Undo button
        Rectangle {
            visible: backend.statusKind === "success" && backend.canUndo && backend.lastOutputPath !== ""
            implicitWidth: undoLbl.implicitWidth + 18
            implicitHeight: 30
            radius: Math.min(4, theme.radius)
            color: undoHover.hovered ? "#282834" : "#1f1f29"
            border.width: 1
            border.color: "#323242"

            Text {
                id: undoLbl
                anchors.centerIn: parent
                text: qsTr("Undo")
                color: "#c4c4d4"
                font.pixelSize: 12
                font.weight: Font.Medium
            }
            HoverHandler { id: undoHover; cursorShape: Qt.PointingHandCursor }
            TapHandler { onTapped: backend.undo() }
        }

        // Dismiss
        Rectangle {
            width: 24
            height: 24
            radius: Math.min(4, theme.radius)
            color: closeHover.hovered ? "#2c2c38" : "transparent"

            Text {
                anchors.centerIn: parent
                text: "×"
                color: "#9090a2"
                font.pixelSize: 14
            }
            HoverHandler { id: closeHover; cursorShape: Qt.PointingHandCursor }
            TapHandler { onTapped: backend.dismissStatus() }
        }
    }
}
