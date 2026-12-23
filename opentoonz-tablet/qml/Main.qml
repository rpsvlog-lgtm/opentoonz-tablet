import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
    id: root
    width: 1280
    height: 800
    visible: true
    visibility: Window.FullScreen
    title: qsTr("OpenToonz Mobile")
    color: "#141519"

    property bool leftToolbarOpen: true
    property bool timelineOpen: true
    property bool rightDrawerOpen: true
    property string activeTool: "brush"

    readonly property color panelBg: "#1E2026"
    readonly property color panelBorder: "#2D303A"
    readonly property color accentColor: "#4A90E2"
    readonly property color textPrimary: "#E6E8EE"
    readonly property color textMuted: "#8B90A0"

    readonly property var paletteSwatches: [
        "#181A20", "#E6E8EE", "#E04F5F", "#4A90E2",
        "#48B884", "#F2A93B", "#9B6DFF", "#FF7B54"
    ]

    Item {
        anchors.fill: parent

        // Interactive OpenGL ES 3.0 Canvas
        CanvasView {
            id: canvasView
            anchors.fill: parent
            tool: root.activeTool
            brushSize: sizeSlider.value
            brushOpacity: opacitySlider.value
            brushSmoothing: smoothingSlider.value
            brushColor: "#181A20"
        }

        // Top minimal status / quick-actions bar
        Rectangle {
            id: topBar
            height: 44
            anchors.top: parent.top
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.margins: 10
            radius: 10
            color: root.panelBg
            border.color: root.panelBorder
            border.width: 1

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12
                anchors.rightMargin: 12
                spacing: 10

                Text {
                    text: qsTr("SCENE 01")
                    color: root.textPrimary
                    font.pixelSize: 13
                    font.weight: Font.DemiBold
                    font.letterSpacing: 0.8
                }

                Rectangle {
                    width: 1
                    height: 18
                    color: root.panelBorder
                }

                Text {
                    text: qsTr("%1%  •  %2°")
                        .arg(Math.round(canvasView.zoom * 100))
                        .arg(Math.round(canvasView.rotationAngle))
                    color: root.textMuted
                    font.pixelSize: 12
                }

                Rectangle {
                    visible: canvasView.palmRejectionActive
                    width: 8
                    height: 8
                    radius: 4
                    color: root.accentColor
                }

                Item { Layout.fillWidth: true }

                Button {
                    implicitHeight: 30
                    padding: 8
                    onClicked: canvasView.resetView()
                    contentItem: Text {
                        text: qsTr("Reset View")
                        color: root.textPrimary
                        font.pixelSize: 12
                        verticalAlignment: Text.AlignVCenter
                    }
                    background: Rectangle {
                        radius: 6
                        color: parent.pressed ? "#2F333E" : "#262932"
                    }
                }

                Button {
                    implicitHeight: 30
                    padding: 8
                    onClicked: canvasView.clearCanvas()
                    contentItem: Text {
                        text: qsTr("Clear")
                        color: root.textMuted
                        font.pixelSize: 12
                        verticalAlignment: Text.AlignVCenter
                    }
                    background: Rectangle {
                        radius: 6
                        color: parent.pressed ? "#2F333E" : "#262932"
                    }
                }

                ToolButton {
                    implicitWidth: 34
                    implicitHeight: 34
                    icon.source: "qrc:/qt/qml/OpenToonzMobile/qml/components/icons/undo.svg"
                    icon.color: root.textPrimary
                    icon.width: 18
                    icon.height: 18
                    background: Rectangle {
                        radius: 6
                        color: parent.pressed ? "#2F333E" : "transparent"
                    }
                }

                ToolButton {
                    implicitWidth: 34
                    implicitHeight: 34
                    icon.source: "qrc:/qt/qml/OpenToonzMobile/qml/components/icons/redo.svg"
                    icon.color: root.textPrimary
                    icon.width: 18
                    icon.height: 18
                    background: Rectangle {
                        radius: 6
                        color: parent.pressed ? "#2F333E" : "transparent"
                    }
                }

                ToolButton {
                    implicitWidth: 48
                    implicitHeight: 34
                    checkable: true
                    checked: root.rightDrawerOpen
                    onClicked: root.rightDrawerOpen = !root.rightDrawerOpen
                    contentItem: Text {
                        text: qsTr("Style")
                        color: parent.checked ? root.accentColor : root.textMuted
                        font.pixelSize: 12
                        font.weight: Font.Medium
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                    }
                    background: Rectangle {
                        radius: 6
                        color: parent.checked ? "#252B36" : "transparent"
                    }
                }
            }
        }

        // Collapsible Left Toolbar
        Rectangle {
            id: leftToolbar
            width: 56
            visible: root.leftToolbarOpen
            anchors.left: parent.left
            anchors.top: topBar.bottom
            anchors.bottom: timelineBar.visible ? timelineBar.top : parent.bottom
            anchors.margins: 10
            radius: 12
            color: root.panelBg
            border.color: root.panelBorder
            border.width: 1

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 8
                spacing: 8

                ToolButton {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 40
                    checked: root.activeTool === "brush"
                    onClicked: root.activeTool = "brush"
                    icon.source: "qrc:/qt/qml/OpenToonzMobile/qml/components/icons/brush.svg"
                    icon.color: checked ? root.accentColor : root.textPrimary
                    icon.width: 20
                    icon.height: 20
                    background: Rectangle {
                        radius: 8
                        color: parent.checked ? "#273142" : "transparent"
                    }
                }

                ToolButton {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 40
                    checked: root.activeTool === "eraser"
                    onClicked: root.activeTool = "eraser"
                    icon.source: "qrc:/qt/qml/OpenToonzMobile/qml/components/icons/eraser.svg"
                    icon.color: checked ? root.accentColor : root.textPrimary
                    icon.width: 20
                    icon.height: 20
                    background: Rectangle {
                        radius: 8
                        color: parent.checked ? "#273142" : "transparent"
                    }
                }

                Item { Layout.fillHeight: true }
            }
        }

        // Collapsible Right Drawer (Palette & Brush Properties)
        Rectangle {
            id: rightDrawer
            width: 230
            visible: root.rightDrawerOpen
            anchors.right: parent.right
            anchors.top: topBar.bottom
            anchors.bottom: timelineBar.visible ? timelineBar.top : parent.bottom
            anchors.margins: 10
            radius: 12
            color: root.panelBg
            border.color: root.panelBorder
            border.width: 1

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 14
                spacing: 12

                Text {
                    text: qsTr("BRUSH & PALETTE")
                    color: root.textMuted
                    font.pixelSize: 11
                    font.weight: Font.DemiBold
                    font.letterSpacing: 0.8
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 4
                    Text {
                        text: qsTr("Size: %1 px").arg(Math.round(sizeSlider.value))
                        color: root.textPrimary
                        font.pixelSize: 12
                    }
                    Slider {
                        id: sizeSlider
                        Layout.fillWidth: true
                        from: 2
                        to: 100
                        value: 14
                    }
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 4
                    Text {
                        text: qsTr("Opacity: %1%").arg(Math.round(opacitySlider.value * 100))
                        color: root.textPrimary
                        font.pixelSize: 12
                    }
                    Slider {
                        id: opacitySlider
                        Layout.fillWidth: true
                        from: 0.05
                        to: 1.0
                        value: 1.0
                    }
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 4
                    Text {
                        text: qsTr("Smoothing: %1%").arg(Math.round(smoothingSlider.value * 100))
                        color: root.textPrimary
                        font.pixelSize: 12
                    }
                    Slider {
                        id: smoothingSlider
                        Layout.fillWidth: true
                        from: 0.0
                        to: 0.9
                        value: 0.6
                    }
                }

                GridLayout {
                    Layout.fillWidth: true
                    columns: 4
                    rowSpacing: 8
                    columnSpacing: 8

                    Repeater {
                        model: root.paletteSwatches
                        delegate: Rectangle {
                            width: 38
                            height: 38
                            radius: 8
                            color: modelData
                            border.width: Qt.colorEqual(canvasView.brushColor, modelData) ? 2 : 1
                            border.color: Qt.colorEqual(canvasView.brushColor, modelData) ? root.accentColor : "#363A46"

                            MouseArea {
                                anchors.fill: parent
                                onClicked: {
                                    canvasView.brushColor = modelData
                                    root.activeTool = "brush"
                                }
                            }
                        }
                    }
                }

                Item { Layout.fillHeight: true }
            }
        }

        // Collapsible Bottom Timeline / X-Sheet
        Rectangle {
            id: timelineBar
            height: 110
            visible: root.timelineOpen
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            anchors.margins: 10
            radius: 12
            color: root.panelBg
            border.color: root.panelBorder
            border.width: 1

            RowLayout {
                anchors.fill: parent
                anchors.margins: 12
                spacing: 10

                ToolButton {
                    implicitWidth: 36
                    implicitHeight: 36
                    icon.source: "qrc:/qt/qml/OpenToonzMobile/qml/components/icons/play.svg"
                    icon.color: root.textPrimary
                    icon.width: 18
                    icon.height: 18
                    background: Rectangle {
                        radius: 8
                        color: parent.pressed ? "#2F333E" : "#262932"
                    }
                }

                ToolButton {
                    implicitWidth: 36
                    implicitHeight: 36
                    checkable: true
                    icon.source: "qrc:/qt/qml/OpenToonzMobile/qml/components/icons/onion-skin.svg"
                    icon.color: checked ? root.accentColor : root.textMuted
                    icon.width: 18
                    icon.height: 18
                    background: Rectangle {
                        radius: 8
                        color: parent.checked ? "#273142" : "#262932"
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    radius: 8
                    color: "#16181D"
                    border.color: root.panelBorder
                    border.width: 1

                    Text {
                        anchors.centerIn: parent
                        text: qsTr("Timeline / X-Sheet (Phase 3)")
                        color: root.textMuted
                        font.pixelSize: 12
                    }
                }
            }
        }
    }
}
