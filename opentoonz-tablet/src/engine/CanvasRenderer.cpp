#include "CanvasRenderer.h"
#include "CanvasView.h"

#include <QOpenGLContext>
#include <QOpenGLFramebufferObjectFormat>
#include <algorithm>

namespace ot {

namespace {

QByteArray shaderHeader()
{
    if (QOpenGLContext::currentContext() && QOpenGLContext::currentContext()->isOpenGLES()) {
        return QByteArrayLiteral("#version 300 es\nprecision highp float;\n");
    }
    return QByteArrayLiteral("#version 330 core\n");
}

const char *kQuadVertexSrc = R"(
layout(location = 0) in vec2 aPos;
layout(location = 1) in vec2 aUv;

uniform mat4 uMvp;
out vec2 vUv;

void main()
{
    vUv = aUv;
    gl_Position = uMvp * vec4(aPos, 0.0, 1.0);
}
)";

const char *kQuadFragmentSrc = R"(
in vec2 vUv;
uniform sampler2D uTexture;
uniform vec4 uSolidColor;
uniform int uUseTexture;

out vec4 fragColor;

void main()
{
    if (uUseTexture == 1) {
        fragColor = texture(uTexture, vUv);
    } else {
        fragColor = uSolidColor;
    }
}
)";

const char *kStampVertexSrc = R"(
layout(location = 0) in vec2 aPos;
layout(location = 1) in vec2 aUv;

uniform mat4 uOrtho;
uniform vec2 uCenter;
uniform float uRadius;

out vec2 vLocalPos;

void main()
{
    vec2 worldPos = uCenter + (aPos * 2.0 - 1.0) * uRadius;
    vLocalPos = aPos * 2.0 - 1.0;
    gl_Position = uOrtho * vec4(worldPos, 0.0, 1.0);
}
)";

const char *kStampFragmentSrc = R"(
in vec2 vLocalPos;
uniform vec4 uColor;
uniform float uHardness;

out vec4 fragColor;

void main()
{
    float dist = length(vLocalPos);
    if (dist > 1.0) {
        discard;
    }
    float edge = clamp(uHardness, 0.0, 0.98);
    float alpha = 1.0 - smoothstep(edge, 1.0, dist);
    fragColor = vec4(uColor.rgb, uColor.a * alpha);
}
)";

} // namespace

CanvasRenderer::CanvasRenderer() = default;

CanvasRenderer::~CanvasRenderer()
{
    if (m_glInitialized && QOpenGLContext::currentContext()) {
        if (m_layerFbo) {
            glDeleteFramebuffers(1, &m_layerFbo);
        }
        if (m_layerTex) {
            glDeleteTextures(1, &m_layerTex);
        }
        if (m_quadVbo) {
            glDeleteBuffers(1, &m_quadVbo);
        }
        if (m_quadVao) {
            glDeleteVertexArrays(1, &m_quadVao);
        }
    }
}

QOpenGLFramebufferObject *CanvasRenderer::createFramebufferObject(const QSize &size)
{
    QOpenGLFramebufferObjectFormat format;
    format.setAttachment(QOpenGLFramebufferObject::CombinedDepthStencil);
    format.setSamples(0);
    m_viewportSize = size;
    return new QOpenGLFramebufferObject(size, format);
}

void CanvasRenderer::synchronize(QQuickFramebufferObject *item)
{
    auto *view = static_cast<CanvasView *>(item);
    if (!view) {
        return;
    }

    m_canvasSize = view->canvasSize();
    m_pan = view->pan();
    m_zoom = view->zoom();
    m_rotationDeg = view->rotationAngle();
    m_hardness = view->brushHardness();
    m_clearRequested = view->takeClearRequested();
    m_pendingStamps += view->takePendingStamps();
}

void CanvasRenderer::ensureInitialized()
{
    if (m_glInitialized) {
        return;
    }
    initializeOpenGLFunctions();

    const QByteArray header = shaderHeader();

    m_quadProgram = std::make_unique<QOpenGLShaderProgram>();
    m_quadProgram->addShaderFromSourceCode(QOpenGLShader::Vertex, header + kQuadVertexSrc);
    m_quadProgram->addShaderFromSourceCode(QOpenGLShader::Fragment, header + kQuadFragmentSrc);
    m_quadProgram->link();

    m_stampProgram = std::make_unique<QOpenGLShaderProgram>();
    m_stampProgram->addShaderFromSourceCode(QOpenGLShader::Vertex, header + kStampVertexSrc);
    m_stampProgram->addShaderFromSourceCode(QOpenGLShader::Fragment, header + kStampFragmentSrc);
    m_stampProgram->link();

    // Unit quad [0..1] x [0..1]
    static constexpr float kQuadVerts[] = {
        0.0f, 0.0f, 0.0f, 0.0f,
        1.0f, 0.0f, 1.0f, 0.0f,
        0.0f, 1.0f, 0.0f, 1.0f,
        1.0f, 1.0f, 1.0f, 1.0f,
    };

    glGenVertexArrays(1, &m_quadVao);
    glGenBuffers(1, &m_quadVbo);

    glBindVertexArray(m_quadVao);
    glBindBuffer(GL_ARRAY_BUFFER, m_quadVbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(kQuadVerts), kQuadVerts, GL_STATIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), nullptr);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), reinterpret_cast<void *>(2 * sizeof(float)));
    glBindVertexArray(0);

    m_glInitialized = true;
}

void CanvasRenderer::ensureLayerFbo(const QSize &canvasSize)
{
    if (m_layerFbo != 0) {
        return;
    }

    glGenTextures(1, &m_layerTex);
    glBindTexture(GL_TEXTURE_2D, m_layerTex);
    glTexImage2D(
        GL_TEXTURE_2D, 0, GL_RGBA8,
        canvasSize.width(), canvasSize.height(), 0,
        GL_RGBA, GL_UNSIGNED_BYTE, nullptr
    );
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    glGenFramebuffers(1, &m_layerFbo);
    glBindFramebuffer(GL_FRAMEBUFFER, m_layerFbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, m_layerTex, 0);

    glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void CanvasRenderer::flushPendingStamps()
{
    if (m_clearRequested) {
        glBindFramebuffer(GL_FRAMEBUFFER, m_layerFbo);
        glViewport(0, 0, m_canvasSize.width(), m_canvasSize.height());
        glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        m_clearRequested = false;
    }

    if (m_pendingStamps.isEmpty()) {
        return;
    }

    glBindFramebuffer(GL_FRAMEBUFFER, m_layerFbo);
    glViewport(0, 0, m_canvasSize.width(), m_canvasSize.height());
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);

    QMatrix4x4 ortho;
    ortho.ortho(0.0f, static_cast<float>(m_canvasSize.width()),
                static_cast<float>(m_canvasSize.height()), 0.0f,
                -1.0f, 1.0f);

    m_stampProgram->bind();
    m_stampProgram->setUniformValue("uOrtho", ortho);
    m_stampProgram->setUniformValue("uHardness", m_hardness);
    glBindVertexArray(m_quadVao);

    bool currentEraser = !m_pendingStamps.first().eraser;
    for (const RenderStamp &stamp : m_pendingStamps) {
        if (stamp.eraser != currentEraser) {
            currentEraser = stamp.eraser;
            if (currentEraser) {
                glBlendFunc(GL_ZERO, GL_ONE_MINUS_SRC_ALPHA);
            } else {
                glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA,
                                    GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
            }
        }

        const QVector4D col(
            stamp.color.redF(),
            stamp.color.greenF(),
            stamp.color.blueF(),
            stamp.opacity
        );
        m_stampProgram->setUniformValue("uCenter", QVector2D(stamp.pos.x(), stamp.pos.y()));
        m_stampProgram->setUniformValue("uRadius", stamp.radius);
        m_stampProgram->setUniformValue("uColor", col);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    }

    glBindVertexArray(0);
    m_stampProgram->release();
    m_pendingStamps.clear();
}

void CanvasRenderer::drawPaperAndLayer(const QSize &viewportSize)
{
    glViewport(0, 0, viewportSize.width(), viewportSize.height());
    glDisable(GL_DEPTH_TEST);

    glClearColor(0.098f, 0.106f, 0.125f, 1.0f); // #191B20
    glClear(GL_COLOR_BUFFER_BIT);

    QMatrix4x4 proj;
    proj.ortho(0.0f, static_cast<float>(viewportSize.width()),
               static_cast<float>(viewportSize.height()), 0.0f,
               -1.0f, 1.0f);

    QMatrix4x4 model;
    model.translate(
        static_cast<float>(viewportSize.width()) * 0.5f + static_cast<float>(m_pan.x()),
        static_cast<float>(viewportSize.height()) * 0.5f + static_cast<float>(m_pan.y())
    );
    model.rotate(m_rotationDeg, 0.0f, 0.0f, 1.0f);
    model.scale(
        static_cast<float>(m_canvasSize.width()) * m_zoom,
        static_cast<float>(m_canvasSize.height()) * m_zoom
    );
    model.translate(-0.5f, -0.5f);

    const QMatrix4x4 mvp = proj * model;

    m_quadProgram->bind();
    m_quadProgram->setUniformValue("uMvp", mvp);
    glBindVertexArray(m_quadVao);

    // 1. White animation paper sheet
    glDisable(GL_BLEND);
    m_quadProgram->setUniformValue("uUseTexture", 0);
    m_quadProgram->setUniformValue("uSolidColor", QVector4D(1.0f, 1.0f, 1.0f, 1.0f));
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);

    // 2. Active raster drawing layer
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, m_layerTex);
    m_quadProgram->setUniformValue("uUseTexture", 1);
    m_quadProgram->setUniformValue("uTexture", 0);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);

    glBindTexture(GL_TEXTURE_2D, 0);
    glBindVertexArray(0);
    m_quadProgram->release();
}

void CanvasRenderer::render()
{
    ensureInitialized();
    ensureLayerFbo(m_canvasSize);

    flushPendingStamps();

    // Re-bind the QQuickFramebufferObject target FBO
    if (auto *fbo = framebufferObject()) {
        fbo->bind();
        drawPaperAndLayer(fbo->size());
    }
}

} // namespace ot
