/**
  *  \file client/vcr/flak/arenawidget.hpp
  *  \brief Class client::vcr::flak::ArenaWidget
  */
#ifndef C2NG_CLIENT_VCR_FLAK_ARENAWIDGET_HPP
#define C2NG_CLIENT_VCR_FLAK_ARENAWIDGET_HPP

#include "afl/container/ptrvector.hpp"
#include "afl/string/translator.hpp"
#include "client/vcr/unitstatuswidget.hpp"
#include "game/config/userconfiguration.hpp"
#include "game/vcr/flak/visualisationsettings.hpp"
#include "game/vcr/flak/visualisationstate.hpp"
#include "ui/root.hpp"
#include "ui/widget.hpp"
#include "ui/skincolorscheme.hpp"
#include "util/numberformatter.hpp"
#include "game/playerarray.hpp"
#include "game/teamsettings.hpp"
#include "ui/gesturedecoder.hpp"
#include "afl/base/signal.hpp"

namespace client { namespace vcr { namespace flak {

    class Renderer;

    /** FLAK combat arena display.
        Renders a VisualisationState, using VisualisationSettings.

        Since both of those inputs are passive,
        the integrator is responsible to redraw when anything changes.

        To use:
        - construct
        - after initial state has been prepared in VisualisationState, call init()
        - repeatedly call requestRedraw() as needed */
    class ArenaWidget : public ui::Widget, private ui::GestureDecoder::Listener {
     public:
        enum Side {
            LeftSide,
            RightSide
        };
        typedef game::config::UserConfiguration::FlakRendererMode Mode_t;

        /** Constructor.
            \param root     Root
            \param state    State (can be empty at construction time; must out-live the ArenaWidget)
            \param settings Settings (must out-live the ArenaWidget)
            \param tx       Translator */
        ArenaWidget(ui::Root& root,
                    game::vcr::flak::VisualisationState& state,
                    game::vcr::flak::VisualisationSettings& settings,
                    afl::string::Translator& tx);
        ~ArenaWidget();

        /** Initialize.
            Requires that the VisualisationState object has been prepared. */
        void init();

        /** Set whether grid is enabled.
            \param flag Flag */
        void setGrid(bool flag);

        /** Check whether grid is enabled.
            \return status */
        bool hasGrid() const;

        /** Set mode.
            \param m New mode */
        void setMode(Mode_t m);

        /** Get current mode.
            \return mode */
        Mode_t getMode() const;

        /** Set observation of a ship.
            \param side Side
            \param index Index */
        void setObserve(Side side, size_t index);

        /** Toggle observation of a ship.
            \param side Side
            \param index Index */
        void toggleObserve(Side side, size_t index);

        /** Update observer widgets.
            Call after every battle tick to update running status (damage levels, weapon charge, etc.). */
        void updateObservers();

        /** Set number formatter.
            This is used for numeric displays (e.g. crew).
            \param fmt Formatter */
        void setNumberFormatter(util::NumberFormatter fmt);

        /** Set player names.
            Used for detail display.
            \param names Names. Use VcrDatabaseProxy::getPlayerNames(Player::ShortName). */
        void setPlayerNames(const game::PlayerArray<String_t>& names);

        /** Set team settings.
            Used for detail display.
            \param teams Team settings. Use VcrDatabaseProxy::getTeamSettings(). */
        void setTeamSettings(const game::TeamSettings& teams);

        /** Get mode name.
            \param m Mode
            \param tx Translator */
        static String_t toString(Mode_t m, afl::string::Translator& tx);

        // Widget / SimpleWidget:
        virtual void draw(gfx::Canvas& can);
        virtual void handleStateChange(State st, bool enable);
        virtual void requestChildRedraw(Widget& child, const gfx::Rectangle& area);
        virtual void handleChildAdded(Widget& child);
        virtual void handleChildRemove(Widget& child);
        virtual void handlePositionChange();
        virtual void handleChildPositionChange(Widget& child, const gfx::Rectangle& oldPosition);
        virtual ui::layout::Info getLayoutInfo() const;
        virtual bool handleKey(util::Key_t key, int prefix);
        virtual bool handleMouse(gfx::Point pt, MouseButtons_t pressedButtons);

        /** Signal: arena-initiated settings change.
            Raised by ArenaWidget if an interaction with the widget caused some settings to change. */
        afl::base::Signal<void(game::vcr::flak::VisualisationSettings::Changes_t)> sig_change;

        /** Signal: a ship has been clicked. */
        afl::base::Signal<void(size_t)> sig_shipClick;

        /** Signal: a fleet has been clicked. */
        afl::base::Signal<void(size_t)> sig_fleetClick;

     private:
        // Integration
        ui::Root& m_root;
        game::vcr::flak::VisualisationState& m_state;
        game::vcr::flak::VisualisationSettings& m_settings;
        game::PlayerArray<String_t> m_playerNames;
        game::TeamSettings m_teamSettings;
        ui::GestureDecoder m_gestureDecoder;

        afl::container::PtrVector<Renderer> m_renderers;
        Mode_t m_currentRenderer;

        ui::SkinColorScheme m_colorScheme;
        UnitStatusWidget m_leftStatus;
        UnitStatusWidget m_rightStatus;
        size_t m_statusIndex[2];

        bool m_grid;

        int m_dragX;
        int m_dragY;

        void placeChildren();
        void initStatus(UnitStatusWidget& w, size_t index);
        void updateStatus(UnitStatusWidget& w, size_t index);

        // GestureDecoder::Listener:
        virtual void onTap(int x, int y, int seq);
        virtual bool onDragStart(int x, int y);
        virtual void onDrag(int x, int y);
        virtual void onDragEnd();
    };

} } }

#endif
