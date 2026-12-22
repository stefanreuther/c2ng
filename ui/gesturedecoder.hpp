/**
  *  \file ui/gesturedecoder.hpp
  *  \brief Class ui::GestureDecoder
  */
#ifndef C2NG_UI_GESTUREDECODER_HPP
#define C2NG_UI_GESTUREDECODER_HPP

#include "gfx/eventconsumer.hpp"
#include "ui/root.hpp"

namespace ui {

    /** Gesture decoder.
        Provides unified handling for gestures.
        For now, this class handles mouse input and can identify tap/click, double-tap/click, and drag.

        This class is based upon a version for Android/touch
        which can also identify zoom/rotate/pinch.

        To use, call handleMouse() from your own method, and react to callbacks.

        Future directions:
        - add support for long-press (requires constructor to provide an Engine for timers)
        - add support for multi-touch.
        - Android version uses float coordinates; check whether that's needed for desktop */
    class GestureDecoder {
     public:
        /** Listener. */
        class Listener {
         public:
            /** Virtual destructor to allow derivation. */
            virtual ~Listener()
                { }

            /** "Tap" gesture.
                Called as reaction to gesture.
                @param x   Location
                @param y   Location
                @param seq Sequence number. 0=tap, 1=second in a double-tap gesture, 2=triple-tap, etc. */
            virtual void onTap(int x, int y, int seq) = 0;

            /** "Drag" gesture starts.
                Called when dragging starts.
                Followed by any number of onDrag(), then one onDragEnd() call.

                Suggested implementation:
                - in onDragStart(), save current status
                - in onDrag(), compute new position from saved status and updated positions
                  (always compute from scratch to avoid that rounding errors from incremental movement accumulate).
                - in onDragEnd(), commit the changes, undo highlighting, etc.

                @param x   Starting position
                @param y   Starting position

                @return true to accept gesture; false to reject it.
                If this call is rejected, pretends that the originating event did not happen.
                Use this if the user interacts with a partially-loaded widget.
                If user keeps interacting, call will be retried on next finger movement. */
            virtual bool onDragStart(int x, int y) = 0;

            /** "Drag" gesture continues.
                Called to continue a gesture; see onDragStart().
                @param x   Current position
                @param y   Current position */
            virtual void onDrag(int x, int y) = 0;

            /** "Drag" gesture ends.
                Called to finish a gesture; see onDragStart(). */
            virtual void onDragEnd() = 0;
        };

        /** Axis selection.
            @see setAxis */
        enum Axis {
            /** Process both axes. */
            BothAxes,
            /** Process just X axis. */
            XAxis,
            /** Process just Y axis. */
            YAxis
        };

        /** Constructor.
            @param root  UI Root. Lifetime must exceed that of the GestureDecoder.
            @param lis   Listener. Lifetime must exceed that of the GestureDecoder. */
        GestureDecoder(Root& root, Listener& lis);

        /** Set axis.
            By default, GestureDecoder handles X and Y axis.
            For items that can only move along one axis, it makes sense to handle only that one axis.
            This affects mostly the drag detection; dragging a horizontally-moving item in Y direction will not invoke drag.
            @param a Axis selection */
        GestureDecoder& setAxis(Axis a);

        /** Handle mouse event.
            Will process the given event, and turn it into callbacks.
            Callbacks will happen either immediately from this function, or later through a timer.

            @param pt              Mouse location or movement
            @param pressedButtons  Button state
            @param timeMS          Millisecond timestamp; pass afl::sys::Time::getTickCounter()

            @return true if event was handled */
        bool handleMouse(gfx::Point pt, gfx::EventConsumer::MouseButtons_t pressedButtons, uint32_t timeMS);

        /** Cancel an active gesture.
            Emits the "end" callback for the gesture, if any, and resets status.
            Use if another sort of input has been detected, e.g. a keypress. */
        void cancelGesture();

        /** Check whether a gesture is active.
            In this case, events should be routed into the gesture decoder even if the contact point is outside the gesture area.
            @return state */
        bool isActive() const;

     private:
        enum State {
            IDLE,                    // Idle
            SINGLE,                  // One finger down, determining whether it becomes a drag or zoom
            DRAG                     // One finger down, dragging
        };

        Root& m_root;                // UI root
        Listener& m_listener;        // Listener
        Axis m_axis;                 // Axis configuration
        State m_state;               // State

        int m_touchSlop;             // Touch slop = permitted movement of a finger before we consider it a move
        uint32_t m_doubleTapTimeout; // Time between taps for a double-tap

        int m_singleX;               // Starting location for SINGLE mode
        int m_singleY;

        int m_lastTapX;              // Position of last tap event
        int m_lastTapY;
        int m_lastTapCount;          // Running counter of last tap event
        uint32_t m_lastTapTime;      // Event time of last tap event

        void handleEvent(int num, int x, int y, uint32_t time);
        void enterSingle(int x, int y, uint32_t time);
        bool enterDrag(int x, int y);
    };

}

#endif
