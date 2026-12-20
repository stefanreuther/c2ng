/**
  *  \file game/vcr/flak/gameenvironment.hpp
  *  \brief Class game::vcr::flak::GameEnvironment
  */
#ifndef C2NG_GAME_VCR_FLAK_GAMEENVIRONMENT_HPP
#define C2NG_GAME_VCR_FLAK_GAMEENVIRONMENT_HPP

#include "game/config/hostconfiguration.hpp"
#include "game/spec/componentnameprovider.hpp"
#include "game/spec/componentvector.hpp"
#include "game/vcr/flak/environment.hpp"

namespace game { namespace vcr { namespace flak {

    /** Environment instance for c2ng.
        Implements the FLAK environment using a HostConfiguration object and BeamVector_t/TorpedoVector_t. */
    class GameEnvironment : public Environment {
     public:
        /** Constructor.
            Note that this class stores references to its parameters, so they must live sufficiently long.
            \param config  Host configuration
            \param beams   Beam weapons
            \param torps   Torpedo launchers
            \param hulls   Hulls - visualisation only; simulation/generation can pass dummy
            \param provider Name Provider - visualisation only; simulation/generation can pass dummy */
        GameEnvironment(const game::config::HostConfiguration& config,
                        const game::spec::BeamVector_t& beams,
                        const game::spec::TorpedoVector_t& torps,
                        const game::spec::HullVector_t& hulls,
                        const game::spec::ComponentNameProvider& provider);

        // Environment:
        virtual int getConfiguration(ScalarOption index) const;
        virtual int getConfiguration(ArrayOption index, int player) const;
        virtual int getExperienceConfiguration(ExperienceOption index, int level, int player) const;
        virtual int getBeamKillPower(int type) const;
        virtual int getBeamDamagePower(int type) const;
        virtual int getTorpedoKillPower(int type) const;
        virtual int getTorpedoDamagePower(int type) const;
        virtual int getPlayerRaceNumber(int player) const;
        virtual int getHullPictureNumber(int hullNr) const;
        virtual String_t getComponentName(ComponentType type, int nr) const;

     private:
        const game::config::HostConfiguration& m_config;
        const game::spec::BeamVector_t& m_beams;
        const game::spec::TorpedoVector_t& m_torpedos;
        const game::spec::HullVector_t& m_hulls;
        const game::spec::ComponentNameProvider& m_provider;
        int m_playerRace[MAX_PLAYERS];
    };

} } }

#endif
