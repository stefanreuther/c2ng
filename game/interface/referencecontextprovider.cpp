/**
  *  \file game/interface/referencecontextprovider.cpp
  *  \brief Class game::interface::ReferenceContextProvider
  */

#include "game/interface/referencecontextprovider.hpp"
#include "game/game.hpp"
#include "game/interface/iteratorcontext.hpp"
#include "game/map/object.hpp"
#include "game/map/universe.hpp"
#include "game/turn.hpp"

using game::Game;
using game::map::Object;
using interpreter::Context;

void
game::interface::ReferenceContextProvider::createContext(Session& session, interpreter::ContextReceiver& recv)
{
    if (Game* g = session.getGame().get()) {
        if (Object* obj = g->viewpointTurn().universe().getObject(m_ref)) {
            if (Context* ctx = createObjectContext(obj, session)) {
                recv.pushNewContext(ctx);
            }
        }
    }
}
