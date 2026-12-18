/**
  *  \file client/vcr/unitstatuswidget.hpp
  *  \brief Class client::vcr::UnitStatusWidget
  */
#ifndef C2NG_CLIENT_VCR_UNITSTATUSWIDGET_HPP
#define C2NG_CLIENT_VCR_UNITSTATUSWIDGET_HPP

#include "afl/base/signalconnection.hpp"
#include "afl/string/translator.hpp"
#include "game/teamsettings.hpp"
#include "gfx/context.hpp"
#include "ui/root.hpp"
#include "ui/simplewidget.hpp"
#include "util/numberformatter.hpp"

namespace client { namespace vcr {

    /** Unit status widget.
        Displays information about a combat participant.

        To use:
        - construct
        - use setData() to set fixed data
        - use setNumberFormatter() to set NumberFormatter
        - use setProperty(), addProperty(), setWeaponLevel(), setWeaponStatus(), unblockAllWeapons()
          depending on battle progress

        Weapon updates can be blocked, that is, an update to the weapon level is stored but not displayed.
        This can be used to improve visualisation.

        This class tries to minimize redraw, i.e. null updates do not cause redraw. */
    class UnitStatusWidget : public ui::SimpleWidget {
     public:
        /** Fixed participant data. */
        struct Data {
            String_t unitName;                        ///< Unit name ("USS Orville").
            String_t ownerName;                       ///< Owner name.
            String_t beamName;                        ///< Name of beam, if any.
            String_t launcherName;                    ///< Name of torpedo launcher, if any.
            String_t unitImageName;                   ///< Unit image name (resource identifier).
            int numBeams;                             ///< Number of beams.
            int numLaunchers;                         ///< Number of launchers.
            int numBays;                              ///< Number of bays.
            game::TeamSettings::Relation relation;    ///< Relation of this unit to player.
            bool isPlanet;                            ///< True if this is a planet.

            /** Constructor. Initialize everything to defaults. */
            Data()
                : unitName(), ownerName(), beamName(), launcherName(), unitImageName(),
                  numBeams(0), numLaunchers(0), numBays(0), relation(), isPlanet(false)
                { }
        };

        /** Property identifier. */
        enum Property {
            NumFighters,        ///< Number of fighters.
            NumTorpedoes,       ///< Number of torpedoes.
            Shield,             ///< Shield level.
            Damage,             ///< Damage level.
            Crew                ///< Number of crewmen.
        };

        /** Weapon type. */
        enum Weapon {
            Launcher,           ///< Torpedo launcher.
            Beam                ///< Beam.
        };

        /** Constructor.
            @param root UI root
            @param tx   Translator */
        UnitStatusWidget(ui::Root& root, afl::string::Translator& tx);

        /** Set NumberFormatter instance.
            @param fmt NumberFormatter instance */
        void setNumberFormatter(util::NumberFormatter fmt);

        /** Set fixed data.
            @param data Data */
        void setData(const Data& data);

        /** Set a property.
            @param p Property
            @param value Value */
        void setProperty(Property p, int value);

        /** Update a property.
            @param p Property
            @param delta Value to add */
        void addProperty(Property p, int delta);

        /** Set weapon level.
            Redraws this weapon's charge bar unless the weapon is blocked (setWeaponStatus()).
            @param w Weapon type
            @param slot Slot [0,num)
            @param value Charge level [0,100] */
        void setWeaponLevel(Weapon w, int slot, int value);

        /** Set weapon status.
            When a weapon is set to blocked, updates from setWeaponLevel() are not displayed
            until the weapon is set to unblocked again.
            @param w Weapon type
            @param slot Slot [0,num)
            @param blocked true to block this slot */
        void setWeaponStatus(Weapon w, int slot, bool blocked);

        /** Unblock all weapons.
            Displays all current weapon levels.
            Same as setWeaponStatus() for all slots with blocked=false. */
        void unblockAllWeapons();

        // Widget:
        virtual void draw(gfx::Canvas& can);
        virtual void handleStateChange(State st, bool enable);
        virtual void handlePositionChange();
        virtual ui::layout::Info getLayoutInfo() const;
        virtual bool handleKey(util::Key_t key, int prefix);
        virtual bool handleMouse(gfx::Point pt, MouseButtons_t pressedButtons);

     private:
        struct WeaponStatus {
            int displayed;
            int actual;
            bool blocked;
            WeaponStatus()
                : displayed(0), actual(0), blocked(false)
                { }
        };

        struct Status {
            int numFighters;
            int numTorpedoes;
            int shield;
            int damage;
            int crew;
            std::vector<WeaponStatus> launcherStatus;
            std::vector<WeaponStatus> beamStatus;
            Status()
                : numFighters(0), numTorpedoes(0), shield(0), damage(0), crew(0),
                  launcherStatus(), beamStatus()
                { }
        };

        ui::Root& m_root;
        afl::string::Translator& m_translator;
        Data m_data;
        Status m_status;
        util::NumberFormatter m_formatter;
        afl::base::Ptr<gfx::Canvas> m_image;
        afl::base::SignalConnection conn_imageChange;

        void onImageChange();

        void drawMainColumn(gfx::Canvas& can, gfx::Rectangle r);
        void drawWeaponColumn(gfx::Canvas& can, gfx::Rectangle r);
        void drawWeaponBar(gfx::Context<uint8_t>& ctx, gfx::Rectangle r, int level);

        int* getProperty(Property p);
        WeaponStatus* getWeapon(Weapon w, int slot);

        static bool unblockWeapons(std::vector<WeaponStatus>& w);
    };

} }

#endif
