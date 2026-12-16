/**
  *  \file test/game/interface/referencecontextprovidertest.cpp
  *  \brief Test for game::interface::ReferenceContextProvider
  */

#include "game/interface/referencecontextprovider.hpp"

#include "afl/container/ptrvector.hpp"
#include "afl/io/nullfilesystem.hpp"
#include "afl/string/nulltranslator.hpp"
#include "afl/test/testrunner.hpp"
#include "game/game.hpp"
#include "game/map/point.hpp"
#include "game/map/universe.hpp"
#include "game/test/root.hpp"
#include "game/turn.hpp"
#include "interpreter/test/contextverifier.hpp"

using afl::io::NullFileSystem;
using afl::string::NullTranslator;
using game::HostVersion;
using game::Reference;
using game::Session;
using game::interface::ReferenceContextProvider;
using game::map::Point;
using interpreter::Context;

namespace {
    class ContextCollector : public interpreter::ContextReceiver {
     public:
        virtual void pushNewContext(Context* p)
            { m_contexts.pushBackNew(p); }

        const afl::container::PtrVector<Context>& get() const
            { return m_contexts; }
     private:
        afl::container::PtrVector<Context> m_contexts;
    };

    const int PLANET_ID = 25;

    void populateSession(Session& session)
    {
        session.setRoot(game::test::makeRoot(HostVersion()).asPtr());
        session.setShipList(new game::spec::ShipList());
        session.setGame(new game::Game());
        session.getGame()->currentTurn().universe().planets().create(PLANET_ID)
            ->setPosition(Point(1000, 2000));
    }
}

/** Basic test: create a session with a planet, refer to that planet,
    and check that correct context is created by testing its properties. */
AFL_TEST("game.interface.ReferenceContextProvider:basic", a)
{
    // Environment
    NullTranslator tx;
    NullFileSystem fs;
    Session session(tx, fs);
    populateSession(session);

    // Test
    ReferenceContextProvider testee(Reference(Reference::Planet, PLANET_ID));
    ContextCollector coll;
    testee.createContext(session, coll);

    // Verify
    a.checkEqual("01. num contexts", coll.get().size(), 1U);
    a.checkNonNull("02. context", coll.get()[0]);

    interpreter::test::ContextVerifier verif(*coll.get()[0], a("10. context"));
    verif.verifyInteger("LOC.X", 1000);
    verif.verifyInteger("LOC.Y", 2000);
}

/** Unresolvable reference: create a session,
    but use a reference that does not resolve to an object.
    Must not create a context. */
AFL_TEST("game.interface.ReferenceContextProvider:unresolvable", a)
{
    // Environment
    NullTranslator tx;
    NullFileSystem fs;
    Session session(tx, fs);
    populateSession(session);

    // Test
    ReferenceContextProvider testee(Reference(Reference::Special, PLANET_ID));
    ContextCollector coll;
    testee.createContext(session, coll);

    // Verify
    a.checkEqual("01. num contexts", coll.get().size(), 0U);
}

/** Empty session: if session is empty, no context will be created. */
AFL_TEST("game.interface.ReferenceContextProvider:empty", a)
{
    // Environment
    NullTranslator tx;
    NullFileSystem fs;
    Session session(tx, fs);

    // Test
    ReferenceContextProvider testee(Reference(Reference::Planet, PLANET_ID));
    ContextCollector coll;
    testee.createContext(session, coll);

    // Verify
    a.checkEqual("01. num contexts", coll.get().size(), 0U);
}
