import QtQuick
import OpenToonzMobile

Item {
    id: root

    property alias tool: nativeCanvas.tool
    property alias brushSize: nativeCanvas.brushSize
    property alias brushOpacity: nativeCanvas.brushOpacity
    property alias brushSmoothing: nativeCanvas.brushSmoothing
    property alias brushHardness: nativeCanvas.brushHardness
    property alias brushColor: nativeCanvas.brushColor
    property alias zoom: nativeCanvas.zoom
    property alias rotationAngle: nativeCanvas.rotationAngle
    property alias palmRejectionActive: nativeCanvas.palmRejectionActive

    function clearCanvas() {
        nativeCanvas.clearCanvas()
    }

    function resetView() {
        nativeCanvas.resetView()
    }

    NativeCanvasView {
        id: nativeCanvas
        anchors.fill: parent
    }
}
