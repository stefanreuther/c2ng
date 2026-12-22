/**
  *  \file test/ui/gesturedecodertest.cpp
  *  \brief Test for ui::GestureDecoder
  */

#include "ui/gesturedecoder.hpp"

#include "afl/string/format.hpp"
#include "afl/test/callreceiver.hpp"
#include "afl/test/testrunner.hpp"
#include "gfx/nullengine.hpp"
#include "gfx/nullresourceprovider.hpp"

using afl::string::Format;

namespace {
    class TestListener : public ui::GestureDecoder::Listener, public afl::test::CallReceiver {
     public:
        TestListener(afl::test::Assert a)
            : CallReceiver(a)
            { }
        virtual void onTap(int x, int y, int seq)
            { checkCall(Format("onTap(%d,%d,%d)", x, y, seq)); }
        virtual bool onDragStart(int x, int y)
            {
                checkCall(Format("onDragStart(%d,%d)", x, y));
                return consumeReturnValue<bool>();
            }
        virtual void onDrag(int x, int y)
            { checkCall(Format("onDrag(%d,%d)", x, y)); }
        virtual void onDragEnd()
            { checkCall("onDragEnd()"); }
    };

    struct Environment {
        gfx::NullEngine engine;
        gfx::NullResourceProvider provider;
        ui::Root root;

        Environment()
            : engine(), provider(), root(engine, provider, gfx::WindowParameters())
            { }
    };

    gfx::EventConsumer::MouseButtons_t leftMouse()
    {
        return gfx::EventConsumer::MouseButtons_t(gfx::EventConsumer::LeftButton);
    }

    gfx::EventConsumer::MouseButtons_t noMouse()
    {
        return gfx::EventConsumer::MouseButtons_t();
    }
}

/** Test single tap mouse gesture. */
AFL_TEST("ui.GestureDecoder:mouse:tap", a)
{
    Environment env;
    TestListener list(a);
    ui::GestureDecoder testee(env.root, list);

    list.expectCall("onTap(100,200,0)");
    testee.handleMouse(gfx::Point(100,200), leftMouse(), 5000);
    testee.handleMouse(gfx::Point(100,202), noMouse(), 5300);

    list.checkFinish();
    a.check("not active", !testee.isActive());
}

/** Test double tap mouse gesture. */
AFL_TEST("ui.GestureDecoder:mouse:double-tap", a)
{
    Environment env;
    TestListener list(a);
    ui::GestureDecoder testee(env.root, list);

    // First click
    list.expectCall("onTap(100,200,0)");
    testee.handleMouse(gfx::Point(100,200), leftMouse(), 5000);
    a.check("is active first", testee.isActive());
    testee.handleMouse(gfx::Point(100,202), noMouse(), 5300);
    a.check("not active first", !testee.isActive());

    // Second click, quick enough
    list.expectCall("onTap(100,204,1)");
    testee.handleMouse(gfx::Point(100,204), leftMouse(), 5400);
    a.check("is active second", testee.isActive());
    testee.handleMouse(gfx::Point(100,206), noMouse(), 5500);

    list.checkFinish();
    a.check("not active", !testee.isActive());
}

/** Test two taps mouse gesture (too slow for double-tap). */
AFL_TEST("ui.GestureDecoder:mouse:two-taps", a)
{
    Environment env;
    TestListener list(a);
    ui::GestureDecoder testee(env.root, list);

    // First click
    list.expectCall("onTap(100,200,0)");
    testee.handleMouse(gfx::Point(100,200), leftMouse(), 5000);
    testee.handleMouse(gfx::Point(100,202), noMouse(), 5300);

    // Second click, with a distance
    list.expectCall("onTap(100,204,0)");
    testee.handleMouse(gfx::Point(100,204), leftMouse(), 6000);
    testee.handleMouse(gfx::Point(100,206), noMouse(), 6200);

    list.checkFinish();
    a.check("not active", !testee.isActive());
}

/** Test drag mouse gesture. */
AFL_TEST("ui.GestureDecoder:mouse:drag", a)
{
    Environment env;
    TestListener list(a);
    ui::GestureDecoder testee(env.root, list);

    // Move starts drag
    list.expectCall("onDragStart(100,210)");
    list.provideReturnValue(true);
    testee.handleMouse(gfx::Point(100,200), leftMouse(), 5000);
    testee.handleMouse(gfx::Point(100,210), leftMouse(), 5100);
    a.check("is active first", testee.isActive());

    // Drag
    list.expectCall("onDrag(100,220)");
    testee.handleMouse(gfx::Point(100,220), leftMouse(), 5200);
    list.expectCall("onDrag(100,230)");
    testee.handleMouse(gfx::Point(100,230), leftMouse(), 5300);
    list.expectCall("onDrag(100,240)");
    testee.handleMouse(gfx::Point(100,240), leftMouse(), 5400);
    list.expectCall("onDrag(100,250)");
    testee.handleMouse(gfx::Point(100,250), leftMouse(), 5500);
    a.check("is active second", testee.isActive());

    // Release ends the drag
    list.expectCall("onDragEnd()");
    testee.handleMouse(gfx::Point(100,260), noMouse(), 5600);

    list.checkFinish();
    a.check("not active", !testee.isActive());
}

/** Test rejected drag mouse gesture: will be turned into a tap. */
AFL_TEST("ui.GestureDecoder:mouse:drag-reject", a)
{
    Environment env;
    TestListener list(a);
    ui::GestureDecoder testee(env.root, list);

    // Move tries to start the drag
    list.expectCall("onDragStart(100,210)");
    list.provideReturnValue(false);
    testee.handleMouse(gfx::Point(100,200), leftMouse(), 5000);
    testee.handleMouse(gfx::Point(100,210), leftMouse(), 5100);

    // Release generates tap
    list.expectCall("onTap(100,200,0)");
    testee.handleMouse(gfx::Point(100,260), noMouse(), 5200);

    list.checkFinish();
    a.check("not active", !testee.isActive());
}

/** Test canceled drag mouse gesture. */
AFL_TEST("ui.GestureDecoder:mouse:drag-cancel", a)
{
    Environment env;
    TestListener list(a);
    ui::GestureDecoder testee(env.root, list);

    // Move starts drag
    list.expectCall("onDragStart(100,210)");
    list.provideReturnValue(true);
    testee.handleMouse(gfx::Point(100,200), leftMouse(), 5000);
    testee.handleMouse(gfx::Point(100,210), leftMouse(), 5100);

    // Cancel
    list.expectCall("onDragEnd()");
    testee.cancelGesture();

    list.checkFinish();
    a.check("not active", !testee.isActive());
}

/** Test drag mouse gesture with X axis only. */
AFL_TEST("ui.GestureDecoder:mouse:drag:x", a)
{
    Environment env;
    TestListener list(a);
    ui::GestureDecoder testee(env.root, list);
    testee.setAxis(ui::GestureDecoder::XAxis);

    // Move: because only X axis varies, this is treated as a tap
    list.expectCall("onTap(100,0,0)");
    testee.handleMouse(gfx::Point(100,200), leftMouse(), 5000);
    testee.handleMouse(gfx::Point(100,210), leftMouse(), 5100);
    testee.handleMouse(gfx::Point(100,220), leftMouse(), 5200);
    testee.handleMouse(gfx::Point(100,230), noMouse(), 5600);

    list.checkFinish();
    a.check("not active", !testee.isActive());
}

/** Test drag mouse gesture with Y axis only. */
AFL_TEST("ui.GestureDecoder:mouse:drag:y", a)
{
    Environment env;
    TestListener list(a);
    ui::GestureDecoder testee(env.root, list);
    testee.setAxis(ui::GestureDecoder::YAxis);

    // Move starts drag
    list.expectCall("onDragStart(0,210)");
    list.provideReturnValue(true);
    testee.handleMouse(gfx::Point(100,200), leftMouse(), 5000);
    testee.handleMouse(gfx::Point(100,210), leftMouse(), 5100);

    // Drag
    list.expectCall("onDrag(0,220)");
    testee.handleMouse(gfx::Point(100,220), leftMouse(), 5200);

    // Release ends the drag
    list.expectCall("onDragEnd()");
    testee.handleMouse(gfx::Point(100,230), noMouse(), 5600);

    list.checkFinish();
    a.check("not active", !testee.isActive());
}

/** Test canceled tap mouse gesture. */
AFL_TEST("ui.GestureDecoder:mouse:tap-cancel", a)
{
    Environment env;
    TestListener list(a);
    ui::GestureDecoder testee(env.root, list);

    // Immediate cancelation produces no callback
    testee.handleMouse(gfx::Point(100,200), leftMouse(), 5000);
    testee.cancelGesture();

    list.checkFinish();
    a.check("not active", !testee.isActive());
}

/** Test canceled idle mouse gesture. */
AFL_TEST("ui.GestureDecoder:mouse:null-cancel", a)
{
    Environment env;
    TestListener list(a);
    ui::GestureDecoder testee(env.root, list);

    // Cancelation with no active interaction produces no callback
    testee.cancelGesture();

    list.checkFinish();
    a.check("not active", !testee.isActive());
}

/** Test ignoring of hover events. */
AFL_TEST("ui.GestureDecoder:mouse:hover", a)
{
    Environment env;
    TestListener list(a);
    ui::GestureDecoder testee(env.root, list);

    // These do not produce a callback
    testee.handleMouse(gfx::Point(100,200), noMouse(), 5000);
    testee.handleMouse(gfx::Point(100,202), noMouse(), 5300);
    testee.handleMouse(gfx::Point(100,204), noMouse(), 6000);
    testee.handleMouse(gfx::Point(100,206), noMouse(), 6200);

    list.checkFinish();
    a.check("not active", !testee.isActive());
}
