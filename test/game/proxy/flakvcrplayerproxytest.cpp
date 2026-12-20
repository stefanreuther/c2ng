/**
  *  \file test/game/proxy/flakvcrplayerproxytest.cpp
  *  \brief Test for game::proxy::FlakVcrPlayerProxy
  */

#include "game/proxy/flakvcrplayerproxy.hpp"

#include "afl/charset/utf8charset.hpp"
#include "afl/io/constmemorystream.hpp"
#include "afl/io/nullfilesystem.hpp"
#include "afl/string/nulltranslator.hpp"
#include "afl/sys/log.hpp"
#include "afl/test/testrunner.hpp"
#include "game/test/root.hpp"
#include "game/test/shiplist.hpp"
#include "game/vcr/flak/database.hpp"
#include "game/vcr/flak/eventrecorder.hpp"
#include "util/simplerequestdispatcher.hpp"

namespace {
    /* A single 1:1 fight */
    const uint8_t FILE_CONTENT[] = {
        0x46, 0x4c, 0x41, 0x4b, 0x56, 0x43, 0x52, 0x1a, 0x00, 0x00, 0x05, 0x00, 0x0b, 0x00, 0x01, 0x00,
        0x30, 0x34, 0x2d, 0x32, 0x35, 0x2d, 0x32, 0x30, 0x32, 0x31, 0x31, 0x31, 0x3a, 0x31, 0x31, 0x3a,
        0x34, 0x33, 0x00, 0x00, 0x00, 0x00, 0xec, 0x00, 0x00, 0x00, 0xe8, 0x03, 0xe8, 0x03, 0x95, 0xec,
        0x60, 0x92, 0xf1, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x18, 0x00,
        0x00, 0x00, 0x38, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x3e, 0x00, 0x00, 0x00, 0x68, 0x00,
        0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00, 0xe4, 0x00, 0x00, 0x00, 0x05, 0x00,
        0x00, 0x00, 0x01, 0x00, 0x4b, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0xa0, 0x92,
        0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0x06, 0x00, 0x01, 0x00, 0x01, 0x00, 0x4b, 0x00, 0x01, 0x00,
        0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x60, 0x6d, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x30, 0x20,
        0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20,
        0x20, 0x20, 0x00, 0x00, 0x66, 0x00, 0x64, 0x00, 0x05, 0x00, 0x2e, 0x00, 0x00, 0x00, 0x04, 0x00,
        0x09, 0x00, 0x04, 0x00, 0x32, 0x00, 0x09, 0x00, 0x00, 0x00, 0x00, 0x00, 0x5a, 0x00, 0x64, 0x00,
        0x01, 0x00, 0xa2, 0x00, 0x00, 0x00, 0xe0, 0x01, 0x00, 0x00, 0x00, 0x00, 0x30, 0x20, 0x20, 0x20,
        0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20,
        0x00, 0x00, 0x06, 0x00, 0xc8, 0x00, 0x06, 0x00, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x3c, 0x00, 0x00, 0x00, 0x01, 0x00,
        0x3c, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x05, 0x00, 0x01, 0x00, 0x2c, 0x00, 0x00, 0x00,
        0x22, 0x00
    };

    struct Environment {
        afl::base::Ref<game::Root> root;
        afl::base::Ref<game::spec::ShipList> shipList;
        game::TeamSettings* pTeamSettings;
        afl::base::Ref<game::vcr::flak::Database> battles;
        afl::string::NullTranslator translator;
        afl::sys::Log log;
        size_t currentBattle;

        Environment()
            : root(game::test::makeRoot(game::HostVersion(game::HostVersion::PHost, MKVERSION(4,0,0)))),
              shipList(*new game::spec::ShipList()), pTeamSettings(0), battles(*new game::vcr::flak::Database()), translator(), currentBattle(0)
            { }
    };

    class TestAdaptor : public game::proxy::VcrDatabaseAdaptor {
     public:
        TestAdaptor(Environment& env)
            : m_env(env)
            { }
        virtual afl::base::Ref<const game::Root> getRoot() const
            { return m_env.root; }
        virtual afl::base::Ref<const game::spec::ShipList> getShipList() const
            { return m_env.shipList; }
        virtual const game::TeamSettings* getTeamSettings() const
            { return m_env.pTeamSettings; }
        virtual afl::base::Ref<game::vcr::Database> getBattles()
            { return m_env.battles; }
        virtual afl::string::Translator& translator()
            { return m_env.translator; }
        virtual afl::sys::LogListener& log()
            { return m_env.log; }
        virtual afl::io::FileSystem& fileSystem()
            { return m_fileSystem; }
        virtual size_t getCurrentBattle() const
            { return m_env.currentBattle; }
        virtual void setCurrentBattle(size_t n)
            { m_env.currentBattle = n; }
        virtual game::sim::Setup* getSimulationSetup() const
            { return 0; }
        virtual bool isGameObject(const game::vcr::Object&) const
            { return false; }
     private:
        Environment& m_env;
        afl::io::NullFileSystem m_fileSystem;
    };

    struct EventReceiver {
        EventReceiver()
            : m_result(), m_done(false)
            { }

        void onEvent(game::proxy::FlakVcrPlayerProxy::Result_t& result, bool done)
            { m_result.swap(result); m_done = done; }

        game::proxy::FlakVcrPlayerProxy::Result_t m_result;
        bool m_done;
    };

    class TimeRecorder : public game::vcr::flak::Visualizer {
     public:
        TimeRecorder()
            : m_time(), m_hasShips()
            { }
        int32_t getTime() const
            { return m_time; }
        bool hasShips() const
            { return m_hasShips; }
        virtual void updateTime(int32_t time)
            { m_time = time; }
        virtual void fireBeamFighterFighter(Object_t /*from*/, Object_t /*to*/, bool /*hits*/)
            { }
        virtual void fireBeamFighterShip(Object_t /*from*/, Ship_t /*to*/, bool /*hits*/)
            { }
        virtual void fireBeamShipFighter(Ship_t /*from*/, int /*beamNr*/, Object_t /*to*/, bool /*hits*/)
            { }
        virtual void fireBeamShipShip(Ship_t /*from*/, int /*beamNr*/, Ship_t /*to*/, bool /*hits*/)
            { }
        virtual void updateBeam(Ship_t /*from*/, int /*beamNr*/, int /*level*/)
            { }
        virtual void createFighter(Object_t /*id*/, const game::vcr::flak::Position& /*pos*/, int /*player*/, Ship_t /*enemy*/)
            { }
        virtual void killFighter(Object_t /*id*/)
            { }
        virtual void landFighter(Object_t /*id*/)
            { }
        virtual void moveFighter(Object_t /*id*/, const game::vcr::flak::Position& /*pos*/, Ship_t /*to*/)
            { }
        virtual void updateNumFighters(Ship_t /*from*/, int /*num*/)
            { }
        virtual void createFleet(Fleet_t /*fleetNr*/, int32_t /*x*/, int32_t /*y*/, int /*player*/, Ship_t /*firstShip*/, size_t /*numShips*/)
            { }
        virtual void setEnemy(Fleet_t /*fleetNr*/, Ship_t /*enemy*/)
            { }
        virtual void killFleet(Fleet_t /*fleetNr*/)
            { }
        virtual void moveFleet(Fleet_t /*fleetNr*/, int32_t /*x*/, int32_t /*y*/)
            { }
        virtual void createShip(Ship_t /*shipNr*/, const game::vcr::flak::Position& /*pos*/, const ShipInfo& /*info*/)
            { m_hasShips = true; }
        virtual void killShip(Ship_t /*shipNr*/)
            { }
        virtual void moveShip(Ship_t /*shipNr*/, const game::vcr::flak::Position& /*pos*/)
            { }
        virtual void updateShip(Ship_t /*shipNr*/, int /*damage*/, int /*shield*/, int /*crew*/)
            { }
        virtual void createTorpedo(Object_t /*id*/, const game::vcr::flak::Position& /*pos*/, int /*player*/, Ship_t /*enemy*/)
            { }
        virtual void hitTorpedo(Object_t /*id*/, Ship_t /*shipNr*/)
            { }
        virtual void missTorpedo(Object_t /*id*/)
            { }
        virtual void moveTorpedo(Object_t /*id*/, const game::vcr::flak::Position& /*pos*/)
            { }
        virtual void updateLauncher(Ship_t /*from*/, int /*launcherNr*/, int /*level*/)
            { }
        virtual void updateNumTorpedoes(Ship_t /*from*/, int /*num*/)
            { }
     private:
        int32_t m_time;
        bool m_hasShips;
    };
}

AFL_TEST("game.proxy.FlakVcrPlayerProxy", a)
{
    // Make simple environment
    Environment env;
    game::test::initStandardBeams(*env.shipList);
    game::test::initStandardTorpedoes(*env.shipList);
    afl::charset::Utf8Charset cs;
    afl::io::ConstMemoryStream file(FILE_CONTENT);
    env.battles->load(file, cs, env.translator);

    // Set up tasking
    // Use just one RequestDispatcher to serve both sides
    util::SimpleRequestDispatcher disp;
    TestAdaptor ad(env);
    util::RequestReceiver<game::proxy::VcrDatabaseAdaptor> recv(disp, ad);

    // Make proxy
    game::proxy::FlakVcrPlayerProxy proxy(recv.getSender(), disp);
    EventReceiver event;
    proxy.sig_event.add(&event, &EventReceiver::onEvent);

    // Load first fight
    proxy.initRequest(0);
    while (disp.wait(0))
        ;
    a.check("01. result", event.m_result.size() > 0);
    a.check("02. m_done", !event.m_done);
    event.m_result.clear();

    // Load more events until we're done.
    // Fetching events after done is harmless.
    for (int i = 0; i < 300; ++i) {
        proxy.eventRequest();
        while (disp.wait(0))
            ;
        a.check("11. result", event.m_result.size() > 0);
        event.m_result.clear();
    }
    a.check("12. m_done", event.m_done);

    // Jump. This will produce a new position.
    const int TIME = 52;
    proxy.jumpRequest(TIME);
    while (disp.wait(0))
        ;
    a.check("21. result", event.m_result.size() > 0);
    a.check("22. m_done", !event.m_done);

    // Verify that what we got is the correct position.
    {
        game::vcr::flak::EventRecorder rec;
        rec.swapContent(*event.m_result[0]);

        TimeRecorder st;
        rec.replay(st);

        a.checkEqual("31. getTime", st.getTime(), TIME);
    }

    // Jump to position 0. Verify that we got the correct position, and unit setups.
    proxy.jumpRequest(0);
    while (disp.wait(0))
        ;
    a.check("41. result", event.m_result.size() > 0);
    a.check("42. m_done", !event.m_done);

    // Verify that what we got is the correct position.
    {
        game::vcr::flak::EventRecorder rec;
        rec.swapContent(*event.m_result[0]);

        TimeRecorder st;
        rec.replay(st);

        a.checkEqual("51. getTime", st.getTime(), 0);
        a.check("52. hasShips", st.hasShips());
    }

    // Jump to nonexistant time
    proxy.jumpRequest(99999);
    while (disp.wait(0))
        ;
    a.check("61. result", event.m_result.empty());
    a.check("62. m_done", event.m_done);
}
