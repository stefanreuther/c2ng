/**
  *  \file ui/gesturedecoder.cpp
  *  \brief Class ui::GestureDecoder
  */

#include "ui/gesturedecoder.hpp"

namespace {
    bool distanceIsGreater(int dx, int dy, int r)
    {
        return dx*dx + dy*dy > r*r;
    }
}

ui::GestureDecoder::GestureDecoder(Root& root, Listener& lis)
    : m_root(root),
      m_listener(lis),
      m_axis(BothAxes),
      m_state(IDLE),
      m_touchSlop(8),           // Default in Android
      m_singleX(0),
      m_singleY(0),
      m_lastTapX(0),
      m_lastTapY(0),
      m_lastTapCount(0),
      m_lastTapTime(0)
{ }

ui::GestureDecoder&
ui::GestureDecoder::setAxis(Axis a)
{
    m_axis = a;
    return *this;
}

bool
ui::GestureDecoder::handleMouse(gfx::Point pt, gfx::EventConsumer::MouseButtons_t pressedButtons, uint32_t timeMS)
{
    if (pressedButtons.empty() && m_state == IDLE) {
        // Just move, no interaction
        return false;
    } else {
        // Possible interaction
        if (pressedButtons.empty()) {
            // End of gesture
            handleEvent(0, 0, 0, timeMS);
        } else {
            // Interaction
            int x = pt.getX();
            int y = pt.getY();

            // Clear ignored axis
            if (m_axis == XAxis) {
                y = 0;
            }
            if (m_axis == YAxis) {
                x = 0;
            }

            // Process
            handleEvent(1, x, y, timeMS);
        }
        return true;
    }
}

void
ui::GestureDecoder::cancelGesture()
{
    // Do NOT just call handleEvent(0, ...); this would emit onTap().
    switch (m_state) {
     case IDLE:
     case SINGLE:
        break;
     case DRAG:
        m_listener.onDragEnd();
        break;
    }
    m_state = IDLE;
    m_lastTapCount = 0;
    m_lastTapTime = 0;
}

bool
ui::GestureDecoder::isActive() const
{
    return m_state != IDLE;
}

void
ui::GestureDecoder::handleEvent(int num, int x, int y, uint32_t time)
{
    switch (m_state) {
     case IDLE:
        if (num == 0) {
            // Nothing
        } else {
            // Single finger starts single gesture
            enterSingle(x, y, time);
        }
        break;
     case SINGLE:
        if (num == 0) {
            // End in this state means no other gesture identified, thus: tap
            m_state = IDLE;
            m_lastTapTime = time;       // FIXME check time (tap vs longpress)
            m_listener.onTap(m_singleX, m_singleY, m_lastTapCount++);
        } else {
            // If touch-slop distance exceeded, start drag
            int movedX = x - m_singleX;
            int movedY = y - m_singleY;
            if (distanceIsGreater(movedX, movedY, m_touchSlop)) {
                if (!enterDrag(x, y)) {
                    m_state = SINGLE;
                }
            }
        }
        break;
     case DRAG:
        if (num == 0) {
            // End
            m_state = IDLE;
            m_listener.onDragEnd();
        } else {
            // Keep dragging
            m_listener.onDrag(x, y);
        }
        break;
    }
}

void
ui::GestureDecoder::enterSingle(int x, int y, uint32_t time)
{
    m_singleX = x;
    m_singleY = y;
    m_state = SINGLE;

    // This is a tap in a sequence if we did have a tap previously,
    // time is below double-tap timeout, and distance below touch-slop.
    // Restart tap sequence if conditions not met.
    if (m_lastTapCount > 0
        && (time - m_lastTapTime > m_root.getDoubleClickDelay()
            || distanceIsGreater(x - m_lastTapX, y - m_lastTapY, m_touchSlop)))
    {
        m_lastTapCount = 0;
    }

    m_lastTapX = x;
    m_lastTapY = y;
}

bool
ui::GestureDecoder::enterDrag(int x, int y)
{
    m_state = DRAG;
    return m_listener.onDragStart(x, y);
}
