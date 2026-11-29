import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

Rectangle {
    id: strip
    implicitHeight: 54
    radius: theme.radius
    color: "#15151a"
    border.width: 1
    border.color: "#262630"

    property var formatBytesFn: null

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 12
        anchors.rightMargin: 10
        spacing: 8

        ListView {
            id: fileList
            Layout.fillWidth: true
            Layout.fillHeight: true
            orientation: ListView.Horizontal
            spacing: 8
            clip: true
            model: backend.files
            boundsBehavior: Flickable.StopAtBounds

            delegate: Item {
                required property var modelData
                required property int index

                height: fileList.height
                width: chipRect.implicitWidth

                Rectangle {
                    id: chipRect
                    anchors.verticalCenter: parent.verticalCenter
                    implicitWidth: chipRow.implicitWidth + 16
                    implicitHeight: 34
                    radius: Math.min(4, theme.radius)
                    color: "#1e1e26"
                    border.width: 1
                    border.color: "#2e2e3a"

                    RowLayout {
                        id: chipRow
                        anchors.centerIn: parent
                        spacing: 6

                        Rectangle {
                            implicitWidth: extLbl.implicitWidth + 10
                            implicitHeight: 18
                            radius: Math.min(3, theme.radius)
                            color: "#292936"

                            Text {
                                id: extLbl
                                anchors.centerIn: parent
                                text: modelData.extension || "?"
                                color: theme.accent
                                font.pixelSize: 10
                                font.weight: Font.Bold
                            }
                        }

                        Text {
                            text: modelData.name
                            color: "#ececf2"
                            font.pixelSize: 12
                            elide: Text.ElideMiddle
                            Layout.maximumWidth: 160
                        }

                        Text {
                            text: strip.formatBytesFn ? strip.formatBytesFn(modelData.sizeBytes) : ""
                            color: "#777788"
                            font.pixelSize: 11
                        }

                        Rectangle {
                            width: 18
                            height: 18
                            radius: Math.min(3, theme.radius)
                            color: rmHover.hovered ? "#343442" : "transparent"

                            Text {
                                anchors.centerIn: parent
                                text: "×"
                                color: "#9090a2"
                                font.pixelSize: 13
                            }
                            HoverHandler { id: rmHover; cursorShape: Qt.PointingHandCursor }
                            TapHandler { onTapped: backend.removeFile(index) }
                        }
                    }
                }
            }
        }

        // Add more files button
        Rectangle {
            implicitWidth: addLbl.implicitWidth + 18
            implicitHeight: 32
            radius: Math.min(4, theme.radius)
            color: addHover.hovered ? "#252530" : "#1c1c24"
            border.width: 1
            border.color: "#2d2d3a"

            Text {
                id: addLbl
                anchors.centerIn: parent
                text: qsTr("+ Add")
                color: "#dcdce6"
                font.pixelSize: 12
                font.weight: Font.Medium
            }

            HoverHandler { id: addHover; cursorShape: Qt.PointingHandCursor }
            TapHandler { onTapped: backend.openFileDialog() }
        }

        // Clear all files button
        Rectangle {
            implicitWidth: clearLbl.implicitWidth + 18
            implicitHeight: 32
            radius: Math.min(4, theme.radius)
            color: clearHover.hovered ? "#2c2026" : "#1c1c24"
            border.width: 1
            border.color: clearHover.hovered ? "#5c3340" : "#2d2d3a"

            Text {
                id: clearLbl
                anchors.centerIn: parent
                text: qsTr("Clear")
                color: clearHover.hovered ? "#f7768e" : "#a4a4b4"
                font.pixelSize: 12
                font.weight: Font.Medium
            }

            HoverHandler { id: clearHover; cursorShape: Qt.PointingHandCursor }
            TapHandler { onTapped: backend.clearFiles() }
        }
    }
}
