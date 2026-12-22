/**
  *  \file test/client/vcr/flak/renderertest.cpp
  *  \brief Test for client::vcr::flak::Renderer
  */

#include "client/vcr/flak/renderer.hpp"

#include "afl/test/testrunner.hpp"

/** Interface test. */
AFL_TEST_NOARG("client.vcr.flak.Renderer")
{
    class Tester : public client::vcr::flak::Renderer {
     public:
        virtual void init()
            { }
        virtual void draw(gfx::Canvas& /*can*/, const gfx::Rectangle& /*area*/, bool /*grid*/)
            { }
        virtual game::vcr::flak::VisualisationSettings::Changes_t drag(int /*dx*/, int /*dy*/, const gfx::Rectangle& /*area*/)
            { return game::vcr::flak::VisualisationSettings::Changes_t(); }
        virtual std::pair<What,size_t> findObject(int /*x*/, int /*y*/, const gfx::Rectangle& /*area*/)
            { return std::pair<What,size_t>(); }
    };
    Tester t;
}
