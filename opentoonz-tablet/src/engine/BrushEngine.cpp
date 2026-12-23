#include "BrushEngine.h"

#include <QtMath>
#include <algorithm>

namespace ot {

namespace {

QPointF catmullRom(const QPointF &p0, const QPointF &p1, const QPointF &p2, const QPointF &p3, float t)
{
    const float t2 = t * t;
    const float t3 = t2 * t;
    return 0.5 * ((2.0 * p1) +
                  (-p0 + p2) * t +
                  (2.0 * p0 - 5.0 * p1 + 4.0 * p2 - p3) * t2 +
                  (-p0 + 3.0 * p1 - 3.0 * p2 + p3) * t3);
}

float lerp(float a, float b, float t)
{
    return a + (b - a) * t;
}

float pressureToRadius(float pressure, float maxSize)
{
    const float clamped = std::clamp(pressure, 0.05f, 1.0f);
    // Subtle power curve gives natural tapered starts/ends on tablet styluses
    const float curved = std::pow(clamped, 1.15f);
    return std::max(0.5f, 0.5f * maxSize * curved);
}

} // namespace

void BrushEngine::beginStroke(const StrokePoint &pt, const BrushSettings &settings)
{
    m_points.clear();
    m_points.append(pt);
    m_lastStampPos = pt.pos;
    m_residualDist = 0.0f;
    m_active = true;
    Q_UNUSED(settings);
}

QVector<BrushStamp> BrushEngine::addPoint(const StrokePoint &pt, const BrushSettings &settings)
{
    QVector<BrushStamp> stamps;
    if (!m_active) {
        beginStroke(pt, settings);
        stamps.append({pt.pos, pressureToRadius(pt.pressure, settings.size), settings.opacity});
        return stamps;
    }

    // Apply simple exponential smoothing to raw stylus input before spline fitting
    StrokePoint filtered = pt;
    if (!m_points.isEmpty() && settings.smoothing > 0.01f) {
        const float alpha = 1.0f - std::clamp(settings.smoothing, 0.0f, 0.92f) * 0.65f;
        const StrokePoint &prev = m_points.last();
        filtered.pos = prev.pos + (pt.pos - prev.pos) * alpha;
        filtered.pressure = lerp(prev.pressure, pt.pressure, std::max(0.25f, alpha));
    }

    const QPointF delta = filtered.pos - m_points.last().pos;
    if (QPointF::dotProduct(delta, delta) < 0.25) {
        return stamps;
    }

    m_points.append(filtered);
    const int n = m_points.size();

    if (n == 2) {
        stamps = interpolateSegment(m_points[0], m_points[0], m_points[1], m_points[1], settings);
    } else if (n >= 3) {
        const StrokePoint &p0 = (n >= 4) ? m_points[n - 4] : m_points[n - 3];
        const StrokePoint &p1 = m_points[n - 3];
        const StrokePoint &p2 = m_points[n - 2];
        const StrokePoint &p3 = m_points[n - 1];
        stamps = interpolateSegment(p0, p1, p2, p3, settings);
    }

    return stamps;
}

QVector<BrushStamp> BrushEngine::endStroke(const BrushSettings &settings)
{
    QVector<BrushStamp> stamps;
    if (!m_active) {
        return stamps;
    }

    const int n = m_points.size();
    if (n == 1) {
        stamps.append({
            m_points[0].pos,
            pressureToRadius(m_points[0].pressure, settings.size),
            settings.opacity
        });
    } else if (n >= 2) {
        const StrokePoint &p0 = (n >= 3) ? m_points[n - 3] : m_points[n - 2];
        const StrokePoint &p1 = m_points[n - 2];
        const StrokePoint &p2 = m_points[n - 1];
        stamps = interpolateSegment(p0, p1, p2, p2, settings);
    }

    m_active = false;
    m_points.clear();
    return stamps;
}

QVector<BrushStamp> BrushEngine::interpolateSegment(
    const StrokePoint &p0,
    const StrokePoint &p1,
    const StrokePoint &p2,
    const StrokePoint &p3,
    const BrushSettings &settings)
{
    QVector<BrushStamp> stamps;

    const float approxLen = static_cast<float>(QLineF(p1.pos, p2.pos).length());
    if (approxLen < 0.01f) {
        return stamps;
    }

    const int steps = std::clamp(static_cast<int>(std::ceil(approxLen * 1.5f)), 2, 64);
    for (int i = 1; i <= steps; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(steps);
        const QPointF pos = catmullRom(p0.pos, p1.pos, p2.pos, p3.pos, t);
        const float pressure = lerp(p1.pressure, p2.pressure, t);
        const float radius = pressureToRadius(pressure, settings.size);
        const float spacing = std::max(0.75f, radius * 0.28f);

        const float dist = static_cast<float>(QLineF(m_lastStampPos, pos).length());
        if (dist >= spacing) {
            stamps.append({pos, radius, settings.opacity});
            m_lastStampPos = pos;
        }
    }

    return stamps;
}

} // namespace ot
