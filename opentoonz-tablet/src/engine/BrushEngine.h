#pragma once

#include <QColor>
#include <QPointF>
#include <QVector>

namespace ot {

struct StrokePoint {
    QPointF pos;       // Canvas-space coordinates (pixels)
    float pressure = 1.0f;
    float xTilt = 0.0f;
    float yTilt = 0.0f;
};

struct BrushSettings {
    float size = 14.0f;       // Max diameter in canvas pixels
    float opacity = 1.0f;     // [0.0, 1.0]
    float smoothing = 0.6f;   // [0.0, 1.0]
    float hardness = 0.85f;   // [0.0, 1.0]
    bool eraser = false;
    QColor color = QColor(24, 26, 32, 255);
};

struct BrushStamp {
    QPointF pos;
    float radius = 1.0f;
    float opacity = 1.0f;
};

/**
 * Generates smooth, pressure-sensitive brush stamps along a stylus stroke
 * using Catmull-Rom spline interpolation.
 */
class BrushEngine {
public:
    void beginStroke(const StrokePoint &pt, const BrushSettings &settings);
    QVector<BrushStamp> addPoint(const StrokePoint &pt, const BrushSettings &settings);
    QVector<BrushStamp> endStroke(const BrushSettings &settings);

private:
    QVector<BrushStamp> interpolateSegment(
        const StrokePoint &p0,
        const StrokePoint &p1,
        const StrokePoint &p2,
        const StrokePoint &p3,
        const BrushSettings &settings
    );

    QVector<StrokePoint> m_points;
    QPointF m_lastStampPos;
    float m_residualDist = 0.0f;
    bool m_active = false;
};

} // namespace ot
