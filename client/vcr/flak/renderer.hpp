/**
  *  \file client/vcr/flak/renderer.hpp
  *  \brief Interface client::vcr::flak::Renderer
  */
#ifndef C2NG_CLIENT_VCR_FLAK_RENDERER_HPP
#define C2NG_CLIENT_VCR_FLAK_RENDERER_HPP

#include "afl/base/deletable.hpp"
#include "gfx/canvas.hpp"
#include "gfx/rectangle.hpp"
#include "game/vcr/flak/visualisationsettings.hpp"

namespace client { namespace vcr { namespace flak {

    /** Base class for a renderer.
        To use,
        - instantiate, passing a VisualisationState, VisualisationSettings, and possibly more
        - call init() after VisualisationState has been initialized
        - call draw() for every frame */
    class Renderer : public afl::base::Deletable {
     public:
        /** Type of object identified in findObject. */
        enum What {
            NoObject,           ///< No object found.
            ShipObject,         ///< Ship given by index (VisualisationState::ships()).
            FleetObject         ///< Fleet given by index (VisualisationState::fleets()).
        };

        /** Initialize.
            Call once VisualisationState and VisualisationSettings have their values for playback.
            In particular, the renderer needs to be able to determine the size of the battleground
            and the participating players. */
        virtual void init() = 0;

        /** Draw a frame.
            Takes content to draw from the VisualisationState and VisualisationSettings.
            @param can Canvas
            @param area Area
            @param grid true to draw a grid */
        virtual void draw(gfx::Canvas& can, const gfx::Rectangle& area, bool grid) = 0;

        /** Handle mouse drag.
            @param dx     Mouse X
            @param dy     Mouse Y
            @param area   Area
            @return Changes_t as per VisualisationSettings. Caller must use it to refresh display. */
        virtual game::vcr::flak::VisualisationSettings::Changes_t drag(int dx, int dy, const gfx::Rectangle& area) = 0;

        /** Find an object by position.
            @param dx     Mouse X
            @param dy     Mouse Y
            @param area   Area
            @return Type and index of clicked object if any */
        virtual std::pair<What,size_t> findObject(int x, int y, const gfx::Rectangle& area) = 0;
    };

} } }

#endif
