#pragma once

#include "BrushEngine.h"
#include "CanvasRenderer.h"
#include "../input/StylusTracker.h"

#include <QColor>
#include <QPointF>
#include <QQuickFramebufferObject>
#include <QSize>
#include <QVector>
#include <QtQml/qqmlregistration.h>

namespace ot {

/**
 * Interactive 2D animation canvas exposed to QML.
 * Handles stylus pressure/tilt, palm rejection, and 2-finger pan/zoom/rotation.
 */
class CanvasView : public QQuickFramebufferObject {
    Q_OBJECT
    QML_NAMED_ELEMENT(NativeCanvasView)

    Q_PROPERTY(QString tool READ tool WRITE setTool NOTIFY toolChanged)
    Q_PROPERTY(float brushSize READ brushSize WRITE setBrushSize NOTIFY brushSizeChanged)
    Q_PROPERTY(float brushOpacity READ brushOpacity WRITE setBrushOpacity NOTIFY brushOpacityChanged)
    Q_PROPERTY(float brushSmoothing READ brushSmoothing WRITE setBrushSmoothing NOTIFY brushSmoothingChanged)
    Q_PROPERTY(float brushHardness READ brushHardness WRITE setBrushHardness NOTIFY brushHardnessChanged)
    Q_PROPERTY(QColor brushColor READ brushColor WRITE setBrushColor NOTIFY brushColorChanged)
    Q_PROPERTY(float zoom READ zoom WRITE setZoom NOTIFY viewTransformChanged)
    Q_PROPERTY(float rotationAngle READ rotationAngle WRITE setRotationAngle NOTIFY viewTransformChanged)
    Q_PROPERTY(bool palmRejectionActive READ palmRejectionActive NOTIFY palmRejectionActiveChanged)

public:
    explicit CanvasView(QQuickItem *parent = nullptr);

    Renderer *createRenderer() const override;

    QString tool() const { return m_tool; }
    void setTool(const QString &tool);

    float brushSize() const { return m_brushSettings.size; }
    void setBrushSize(float size);

    float brushOpacity() const { return m_brushSettings.opacity; }
    void setBrushOpacity(float opacity);

    float brushSmoothing() const { return m_brushSettings.smoothing; }
    void setBrushSmoothing(float smoothing);

    float brushHardness() const { return m_brushSettings.hardness; }
    void setBrushHardness(float hardness);

    QColor brushColor() const { return m_brushSettings.color; }
    void setBrushColor(const QColor &color);

    QSize canvasSize() const { return m_canvasSize; }
    QPointF pan() const { return m_pan; }
    float zoom() const { return m_zoom; }
    void setZoom(float zoom);

    float rotationAngle() const { return m_rotationDeg; }
    void setRotationAngle(float deg);

    bool palmRejectionActive() const { return m_stylusTracker.shouldRejectTouch(); }

    Q_INVOKABLE void clearCanvas();
    Q_INVOKABLE void resetView();

    QVector<RenderStamp> takePendingStamps();
    bool takeClearRequested();

signals:
    void toolChanged();
    void brushSizeChanged();
    void brushOpacityChanged();
    void brushSmoothingChanged();
    void brushHardnessChanged();
    void brushColorChanged();
    void viewTransformChanged();
    void palmRejectionActiveChanged();

protected:
    void geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry) override;
    void tabletEvent(QTabletEvent *event) override;
    void touchEvent(QTouchEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;

private:
    QPointF screenToCanvas(const QPointF &screenPos) const;
    void appendBrushStamps(const QVector<BrushStamp> &stamps);
    void fitViewToViewport();

    QString m_tool = QStringLiteral("brush");
    BrushSettings m_brushSettings;
    BrushEngine m_brushEngine;
    StylusTracker m_stylusTracker;

    QSize m_canvasSize{1920, 1080};
    QPointF m_pan{0.0, 0.0};
    float m_zoom = 1.0f;
    float m_rotationDeg = 0.0f;
    bool m_hasFittedInitialView = false;

    bool m_mouseDrawing = false;
    bool m_mousePanning = false;
    QPointF m_lastMousePos;

    bool m_touchGestureActive = false;
    bool m_touchDrawing = false;
    QPointF m_prevTouchCenter;
    float m_prevTouchSpan = 0.0f;
    float m_prevTouchAngle = 0.0f;

    QVector<RenderStamp> m_pendingStamps;
    bool m_clearRequested = false;
};

} // namespace ot
