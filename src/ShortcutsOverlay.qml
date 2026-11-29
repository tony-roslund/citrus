import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

Rectangle {
    id: card
    implicitHeight: col.implicitHeight + 32
    radius: theme.radius
    color: "#f5131319"
    border.width: 1.5
    border.color: "#323242"

    signal dismissed()

    ColumnLayout {
        id: col
        anchors.fill: parent
        anchors.margins: 16
        spacing: 10

        RowLayout {
            Layout.fillWidth: true

            Text {
                text: qsTr("Keyboard shortcuts")
                color: "#f4f4f8"
                font.pixelSize: 15
                font.weight: Font.DemiBold
            }

            Item { Layout.fillWidth: true }

            Rectangle {
                width: 24
                height: 24
                radius: Math.min(4, theme.radius)
                color: closeHover.hovered ? "#2a2a36" : "transparent"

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

        Rectangle {
            Layout.fillWidth: true
            height: 1
            color: "#262634"
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 6

            Repeater {
                model: [
                    { key: "1–8", desc: qsTr("Trigger radial wheel slice directly") },
                    { key: "Space / Enter", desc: qsTr("Run selected format or tool") },
                    { key: "Tab", desc: qsTr("Switch between Convert and Tools") },
                    { key: "← / → / H / L", desc: qsTr("Rotate wheel selection") },
                    { key: "O", desc: qsTr("Open files") },
                    { key: "Ctrl+V", desc: qsTr("Paste file paths from clipboard") },
                    { key: "D", desc: qsTr("Choose output folder") },
                    { key: "Ctrl+Z", desc: qsTr("Undo last export") },
                    { key: "Drag center / Alt", desc: qsTr("Move floating overlay") },
                    { key: "Esc / Right-click", desc: qsTr("Dismiss overlay") },
                    { key: "?", desc: qsTr("Toggle this shortcut list") }
                ]

                RowLayout {
                    required property var modelData
                    Layout.fillWidth: true
                    spacing: 10

                    Rectangle {
                        implicitWidth: 118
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
                        font.pixelSize: 12
                        elide: Text.ElideRight
                    }
                }
            }
        }
    }
}
