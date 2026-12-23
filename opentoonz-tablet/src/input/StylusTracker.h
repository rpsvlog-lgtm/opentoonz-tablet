#pragma once

#include <QElapsedTimer>

namespace ot {

/**
 * Tracks stylus activity and enforces palm rejection for touch input
 * while the stylus is hovering, drawing, or within a short lift cooldown.
 */
class StylusTracker {
public:
    void setStylusDown(bool down)
    {
        m_stylusDown = down;
        if (down) {
            m_lastStylusTimer.restart();
            m_hasSeenStylus = true;
        } else {
            m_lastStylusTimer.restart();
        }
    }

    void setStylusProximity(bool near)
    {
        m_stylusNear = near;
        if (near) {
            m_lastStylusTimer.restart();
            m_hasSeenStylus = true;
        }
    }

    void notifyStylusActivity()
    {
        m_lastStylusTimer.restart();
        m_hasSeenStylus = true;
    }

    bool shouldRejectTouch(qint64 cooldownMs = 350) const
    {
        if (m_stylusDown || m_stylusNear) {
            return true;
        }
        if (m_hasSeenStylus && m_lastStylusTimer.isValid() && !m_lastStylusTimer.hasExpired(cooldownMs)) {
            return true;
        }
        return false;
    }

    bool isStylusDown() const { return m_stylusDown; }

private:
    bool m_stylusDown = false;
    bool m_stylusNear = false;
    bool m_hasSeenStylus = false;
    QElapsedTimer m_lastStylusTimer;
};

} // namespace ot
