/**
  *  \file game/interface/referencecontextprovider.hpp
  *  \brief Class game::interface::ReferenceContextProvider
  */
#ifndef C2NG_GAME_INTERFACE_REFERENCECONTEXTPROVIDER_HPP
#define C2NG_GAME_INTERFACE_REFERENCECONTEXTPROVIDER_HPP

#include "game/interface/contextprovider.hpp"
#include "game/reference.hpp"

namespace game { namespace interface {

    /** ContextProvider that provides an object identified by a reference. */
    class ReferenceContextProvider : public ContextProvider {
     public:
        /** Constructor.
            @param ref Reference */
        explicit ReferenceContextProvider(Reference ref);

        // Implementation of ContextProvider:
        virtual void createContext(Session& session, interpreter::ContextReceiver& recv);

     private:
        const Reference m_ref;
    };

} }

inline
game::interface::ReferenceContextProvider::ReferenceContextProvider(Reference ref)
    : m_ref(ref)
{ }

#endif
