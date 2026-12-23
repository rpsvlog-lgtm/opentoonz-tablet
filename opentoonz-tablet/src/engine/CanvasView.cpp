#include "CanvasView.h"

#include <QLineF>
#include <QMouseEvent>
#include <QTabletEvent>
#include <QTouchEvent>
#include <QTransform>
#include <QWheelEvent>
#include <QtMath>
#include <algorithm>

namespace ot {

CanvasView::CanvasView(QQuickItem *parent)
    : QQuickFramebufferObject(parent)
{
    setMirrorVertically(true);
    setAcceptedMouseButtons(Qt::LeftButton | Qt::MiddleButton);
    setAcceptTouchEvents(true);
    setAcceptHoverEvents(true);
    setFlag(ItemHasContents, true);
}

QQuickFramebufferObject::Renderer *CanvasView::createRenderer() const
{
    return new CanvasRenderer();
}

void CanvasView::setTool(const QString &tool)
{
    if (m_tool == tool) {
        return;
    }
    m_tool = tool;
    m_brushSettings.eraser = (m_tool == QLatin1String("eraser"));
    emit toolChanged();
}

void CanvasView::setBrushSize(float size)
{
    const float clamped = std::clamp(size, 1.0f, 180.0f);
    if (qFuzzyCompare(m_brushSettings.size, clamped)) {
        return;
    }
    m_brushSettings.size = clamped;
    emit brushSizeChanged();
}

void CanvasView::setBrushOpacity(float opacity)
{
    const float clamped = std::clamp(opacity, 0.05f, 1.0f);
    if (qFuzzyCompare(m_brushSettings.opacity, clamped)) {
        return;
    }
    m_brushSettings.opacity = clamped;
    emit brushOpacityChanged();
}

void CanvasView::setBrushSmoothing(float smoothing)
{
    const float clamped = std::clamp(smoothing, 0.0f, 0.95f);
    if (qFuzzyCompare(m_brushSettings.smoothing, clamped)) {
        return;
    }
    m_brushSettings.smoothing = clamped;
    emit brushSmoothingChanged();
}

void CanvasView::setBrushHardness(float hardness)
{
    const float clamped = std::clamp(hardness, 0.0f, 0.98f);
    if (qFuzzyCompare(m_brushSettings.hardness, clamped)) {
        return;
    }
    m_brushSettings.hardness = clamped;
    emit brushHardnessChanged();
}

void CanvasView::setBrushColor(const QColor &color)
{
    if (m_brushSettings.color == color) {
        return;
    }
    m_brushSettings.color = color;
    emit brushColorChanged();
}

void CanvasView::setZoom(float zoom)
{
    const float clamped = std::clamp(zoom, 0.15f, 12.0f);
    if (qFuzzyCompare(m_zoom, clamped)) {
        return;
    }
    m_zoom = clamped;
    emit viewTransformChanged();
    update();
}

void CanvasView::setRotationAngle(float deg)
{
    if (qFuzzyCompare(m_rotationDeg, deg)) {
        return;
    }
    m_rotationDeg = deg;
    emit viewTransformChanged();
    update();
}

void CanvasView::clearCanvas()
{
    m_pendingStamps.clear();
    m_clearRequested = true;
    update();
}

void CanvasView::resetView()
{
    fitViewToViewport();
    emit viewTransformChanged();
    update();
}

QVector<RenderStamp> CanvasView::takePendingStamps()
{
    QVector<RenderStamp> out;
    out.swap(m_pendingStamps);
    return out;
}

bool CanvasView::takeClearRequested()
{
    const bool requested = m_clearRequested;
    m_clearRequested = false;
    return requested;
}

void CanvasView::geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry)
{
    QQuickFramebufferObject::geometryChange(newGeometry, oldGeometry);
    if (!m_hasFittedInitialView && newGeometry.width() > 64.0 && newGeometry.height() > 64.0) {
        fitViewToViewport();
        m_hasFittedInitialView = true;
        emit viewTransformChanged();
    }
}

void CanvasView::fitViewToViewport()
{
    const float vw = static_cast<float>(width());
    const float vh = static_cast<float>(height());
    if (vw <= 1.0f || vh <= 1.0f) {
        return;
    }
    const float scaleX = (vw * 0.78f) / static_cast<float>(m_canvasSize.width());
    const float scaleY = (vh * 0.78f) / static_cast<float>(m_canvasSize.height());
    m_zoom = std::clamp(std::min(scaleX, scaleY), 0.15f, 4.0f);
    m_pan = QPointF(0.0, 0.0);
    m_rotationDeg = 0.0f;
}

QPointF CanvasView::screenToCanvas(const QPointF &screenPos) const
{
    QTransform t;
    t.translate(width() * 0.5 + m_pan.x(), height() * 0.5 + m_pan.y());
    t.rotate(m_rotationDeg);
    t.scale(m_zoom, m_zoom);
    t.translate(-m_canvasSize.width() * 0.5, -m_canvasSize.height() * 0.5);

    bool ok = false;
    const QTransform inv = t.inverted(&ok);
    return ok ? inv.map(screenPos) : screenPos;
}

void CanvasView::appendBrushStamps(const QVector<BrushStamp> &stamps)
{
    if (stamps.isEmpty()) {
        return;
    }
    m_pendingStamps.reserve(m_pendingStamps.size() + stamps.size());
    for (const BrushStamp &s : stamps) {
        m_pendingStamps.append({
            s.pos,
            s.radius,
            m_brushSettings.color,
            s.opacity,
            m_brushSettings.eraser
        });
    }
    update();
}

void CanvasView::tabletEvent(QTabletEvent *event)
{
    const QPointF canvasPos = screenToCanvas(event->position());
    const StrokePoint pt{
        canvasPos,
        static_cast<float>(event->pressure()),
        static_cast<float>(event->xTilt()),
        static_cast<float>(event->yTilt())
    };

    switch (event->type()) {
    case QEvent::TabletPress:
        m_stylusTracker.setStylusDown(true);
        emit palmRejectionActiveChanged();
        m_brushEngine.beginStroke(pt, m_brushSettings);
        appendBrushStamps({{pt.pos, std::max(0.5f, 0.5f * m_brushSettings.size * pt.pressure), m_brushSettings.opacity}});
        event->accept();
        return;

    case QEvent::TabletMove:
        m_stylusTracker.notifyStylusActivity();
        if (m_stylusTracker.isStylusDown()) {
            appendBrushStamps(m_brushEngine.addPoint(pt, m_brushSettings));
        }
        event->accept();
        return;

    case QEvent::TabletRelease:
        m_stylusTracker.setStylusDown(false);
        emit palmRejectionActiveChanged();
        appendBrushStamps(m_brushEngine.endStroke(m_brushSettings));
        event->accept();
        return;

    case QEvent::TabletEnterProximity:
        m_stylusTracker.setStylusProximity(true);
        emit palmRejectionActiveChanged();
        event->accept();
        return;

    case QEvent::TabletLeaveProximity:
        m_stylusTracker.setStylusProximity(false);
        emit palmRejectionActiveChanged();
        event->accept();
        return;

    default:
        break;
    }
    QQuickFramebufferObject::tabletEvent(event);
}

void CanvasView::touchEvent(QTouchEvent *event)
{
    const auto &points = event->points();

    // Two-finger pan, zoom, and rotation (allowed even when palm-rejecting single touches,
    // unless stylus is actively pressed down).
    if (points.size() >= 2 && !m_stylusTracker.isStylusDown()) {
        if (m_touchDrawing) {
            appendBrushStamps(m_brushEngine.endStroke(m_brushSettings));
            m_touchDrawing = false;
        }

        const QPointF p0 = points[0].position();
        const QPointF p1 = points[1].position();
        const QPointF center = (p0 + p1) * 0.5;
        const QLineF spanLine(p0, p1);
        const float span = std::max(1.0f, static_cast<float>(spanLine.length()));
        const float angle = static_cast<float>(spanLine.angle());

        if (!m_touchGestureActive || event->type() == QEvent::TouchBegin) {
            m_touchGestureActive = true;
            m_prevTouchCenter = center;
            m_prevTouchSpan = span;
            m_prevTouchAngle = angle;
        } else if (event->type() == QEvent::TouchUpdate) {
            // Pan
            const QPointF delta = center - m_prevTouchCenter;
            m_pan += delta;

            // Zoom
            const float scaleFactor = span / std::max(1.0f, m_prevTouchSpan);
            m_zoom = std::clamp(m_zoom * scaleFactor, 0.15f, 12.0f);

            // Rotate (Qt QLineF::angle increases counter-clockwise; screen Y-down means negate delta)
            float angleDelta = m_prevTouchAngle - angle;
            if (angleDelta > 180.0f) angleDelta -= 360.0f;
            if (angleDelta < -180.0f) angleDelta += 360.0f;
            m_rotationDeg += angleDelta;

            m_prevTouchCenter = center;
            m_prevTouchSpan = span;
            m_prevTouchAngle = angle;

            emit viewTransformChanged();
            update();
        } else if (event->type() == QEvent::TouchEnd || event->type() == QEvent::TouchCancel) {
            m_touchGestureActive = false;
        }

        event->accept();
        return;
    }

    if (points.size() < 2) {
        m_touchGestureActive = false;
    }

    // Palm Rejection: ignore single-finger touch drawing when stylus is near or recently lifted
    if (m_stylusTracker.shouldRejectTouch()) {
        if (m_touchDrawing) {
            appendBrushStamps(m_brushEngine.endStroke(m_brushSettings));
            m_touchDrawing = false;
        }
        event->accept();
        return;
    }

    if (points.size() == 1) {
        const QPointF canvasPos = screenToCanvas(points[0].position());
        const float pressure = points[0].pressure() > 0.0f
            ? static_cast<float>(points[0].pressure())
            : 0.7f;
        const StrokePoint pt{canvasPos, pressure, 0.0f, 0.0f};

        if (event->type() == QEvent::TouchBegin) {
            m_touchDrawing = true;
            m_brushEngine.beginStroke(pt, m_brushSettings);
            appendBrushStamps({{pt.pos, std::max(0.5f, 0.5f * m_brushSettings.size * pt.pressure), m_brushSettings.opacity}});
        } else if (event->type() == QEvent::TouchUpdate && m_touchDrawing) {
            appendBrushStamps(m_brushEngine.addPoint(pt, m_brushSettings));
        } else if (event->type() == QEvent::TouchEnd || event->type() == QEvent::TouchCancel) {
            if (m_touchDrawing) {
                appendBrushStamps(m_brushEngine.endStroke(m_brushSettings));
                m_touchDrawing = false;
            }
        }
        event->accept();
        return;
    }

    event->accept();
}

void CanvasView::mousePressEvent(QMouseEvent *event)
{
    if (m_stylusTracker.shouldRejectTouch()) {
        event->accept();
        return;
    }

    if (event->button() == Qt::MiddleButton) {
        m_mousePanning = true;
        m_lastMousePos = event->position();
        event->accept();
        return;
    }

    if (event->button() == Qt::LeftButton) {
        m_mouseDrawing = true;
        const StrokePoint pt{screenToCanvas(event->position()), 0.8f, 0.0f, 0.0f};
        m_brushEngine.beginStroke(pt, m_brushSettings);
        appendBrushStamps({{pt.pos, std::max(0.5f, 0.5f * m_brushSettings.size * pt.pressure), m_brushSettings.opacity}});
        event->accept();
        return;
    }

    QQuickFramebufferObject::mousePressEvent(event);
}

void CanvasView::mouseMoveEvent(QMouseEvent *event)
{
    if (m_mousePanning) {
        const QPointF delta = event->position() - m_lastMousePos;
        m_lastMousePos = event->position();
        m_pan += delta;
        emit viewTransformChanged();
        update();
        event->accept();
        return;
    }

    if (m_mouseDrawing && !m_stylusTracker.shouldRejectTouch()) {
        const StrokePoint pt{screenToCanvas(event->position()), 0.8f, 0.0f, 0.0f};
        appendBrushStamps(m_brushEngine.addPoint(pt, m_brushSettings));
        event->accept();
        return;
    }

    QQuickFramebufferObject::mouseMoveEvent(event);
}

void CanvasView::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::MiddleButton && m_mousePanning) {
        m_mousePanning = false;
        event->accept();
        return;
    }

    if (event->button() == Qt::LeftButton && m_mouseDrawing) {
        m_mouseDrawing = false;
        appendBrushStamps(m_brushEngine.endStroke(m_brushSettings));
        event->accept();
        return;
    }

    QQuickFramebufferObject::mouseReleaseEvent(event);
}

void CanvasView::wheelEvent(QWheelEvent *event)
{
    const float factor = (event->angleDelta().y() > 0) ? 1.1f : 0.9f;
    setZoom(m_zoom * factor);
    event->accept();
}

} // namespace ot
