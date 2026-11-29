import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

Rectangle {
    id: overlay
    color: "#cc09090c"
    z: 40

    signal dismissed()

    MouseArea {
        anchors.fill: parent
        onClicked: overlay.dismissed()
    }

    Rectangle {
        anchors.centerIn: parent
        width: Math.min(520, parent.width - 48)
        implicitHeight: col.implicitHeight + 40
        radius: theme.radius
        color: "#15151b"
        border.width: 1
        border.color: "#2c2c38"

        // Absorb clicks inside the dialog
        MouseArea { anchors.fill: parent }

        ColumnLayout {
            id: col
            anchors.fill: parent
            anchors.margins: 22
            spacing: 14

            RowLayout {
                Layout.fillWidth: true

                Text {
                    text: qsTr("Keyboard shortcuts")
                    color: "#f4f4f8"
                    font.pixelSize: 17
                    font.weight: Font.DemiBold
                }

                Item { Layout.fillWidth: true }

                Rectangle {
                    width: 26
                    height: 26
                    radius: Math.min(4, theme.radius)
                    color: closeHover.hovered ? "#2a2a36" : "transparent"

                    Text {
                        anchors.centerIn: parent
                        text: "×"
                        color: "#9a9aac"
                        font.pixelSize: 16
                    }
                    HoverHandler { id: closeHover; cursorShape: Qt.PointingHandCursor }
                    TapHandler { onTapped: overlay.dismissed() }
                }
            }

            Rectangle {
                Layout.fillWidth: true
                height: 1
                color: "#252530"
            }

            GridLayout {
                Layout.fillWidth: true
                columns: 2
                columnSpacing: 16
                rowSpacing: 8

                Repeater {
                    model: [
                        { key: "Space / Enter", desc: qsTr("Run selected format or tool") },
                        { key: "1–8", desc: qsTr("Trigger radial wheel slice directly") },
                        { key: "Tab", desc: qsTr("Switch between Convert and Tools") },
                        { key: "← / → / H / L", desc: qsTr("Rotate wheel selection") },
                        { key: "O", desc: qsTr("Open files") },
                        { key: "Ctrl+V", desc: qsTr("Paste file paths from clipboard") },
                        { key: "D", desc: qsTr("Choose output folder") },
                        { key: "X / Backspace", desc: qsTr("Clear queued files") },
                        { key: "Ctrl+Z / Ctrl+Shift+Z", desc: qsTr("Undo or redo last export") },
                        { key: "Esc", desc: qsTr("Cancel conversion or close overlay") },
                        { key: "?", desc: qsTr("Toggle this shortcut list") },
                        { key: "Q", desc: qsTr("Quit Citrus") }
                    ]

                    Rectangle {
                        required property var modelData
                        Layout.columnSpan: 2
                        Layout.fillWidth: true
                        implicitHeight: 26
                        color: "transparent"

                        RowLayout {
                            anchors.fill: parent
                            spacing: 12

                            Rectangle {
                                implicitWidth: 148
                                implicitHeight: 24
                                radius: Math.min(4, theme.radius)
                                color: "#20202a"
                                border.width: 1
                                border.color: "#30303e"

                                Text {
                                    id: keyLbl
                                    anchors.centerIn: parent
                                    text: modelData.key
                                    color: theme.accent
                                    font.pixelSize: 11
                                    font.weight: Font.DemiBold
                                }
                            }

                            Text {
                                Layout.fillWidth: true
                                text: modelData.desc
                                color: "#dcdce8"
                                font.pixelSize: 13
                                elide: Text.ElideRight
                            }
                        }
                    }
                }
            }
        }
    }
}
