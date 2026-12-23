#pragma once

#include "BrushEngine.h"

#include <QColor>
#include <QMatrix4x4>
#include <QOpenGLExtraFunctions>
#include <QOpenGLShaderProgram>
#include <QQuickFramebufferObject>
#include <QSize>
#include <QVector>
#include <memory>

namespace ot {

struct RenderStamp {
    QPointF pos;
    float radius = 4.0f;
    QColor color = QColor(24, 26, 32, 255);
    float opacity = 1.0f;
    bool eraser = false;
};

/**
 * OpenGL ES 3.0 renderer for CanvasView.
 * Maintains an offscreen 1920x1080 raster layer FBO for crisp, pressure-sensitive
 * brush/eraser stamps and composites the paper + layer with pan/zoom/rotation.
 */
class CanvasRenderer : public QQuickFramebufferObject::Renderer, protected QOpenGLExtraFunctions {
public:
    CanvasRenderer();
    ~CanvasRenderer() override;

    void render() override;
    void synchronize(QQuickFramebufferObject *item) override;
    QOpenGLFramebufferObject *createFramebufferObject(const QSize &size) override;

private:
    void ensureInitialized();
    void ensureLayerFbo(const QSize &canvasSize);
    void flushPendingStamps();
    void drawPaperAndLayer(const QSize &viewportSize);

    bool m_glInitialized = false;
    GLuint m_layerFbo = 0;
    GLuint m_layerTex = 0;
    GLuint m_quadVao = 0;
    GLuint m_quadVbo = 0;

    std::unique_ptr<QOpenGLShaderProgram> m_stampProgram;
    std::unique_ptr<QOpenGLShaderProgram> m_quadProgram;

    QSize m_canvasSize{1920, 1080};
    QSize m_viewportSize{1280, 800};
    QPointF m_pan{0.0, 0.0};
    float m_zoom = 1.0f;
    float m_rotationDeg = 0.0f;
    float m_hardness = 0.85f;
    bool m_clearRequested = false;

    QVector<RenderStamp> m_pendingStamps;
};

} // namespace ot
