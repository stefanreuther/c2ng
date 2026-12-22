/**
  *  \file client/vcr/flak/arenawidget.cpp
  *  \brief Class client::vcr::flak::ArenaWidget
  */

#include "client/vcr/flak/arenawidget.hpp"
#include "client/vcr/flak/flatrenderer.hpp"
#include "client/vcr/flak/renderer.hpp"
#include "client/vcr/flak/threedrenderer.hpp"
#include "ui/draw.hpp"
#include "ui/res/resid.hpp"

using game::TeamSettings;
using game::config::UserConfiguration;
using game::vcr::flak::VisualisationState;

namespace {
    const size_t nil = static_cast<size_t>(-1);
}

client::vcr::flak::ArenaWidget::ArenaWidget(ui::Root& root,
                                            game::vcr::flak::VisualisationState& state,
                                            game::vcr::flak::VisualisationSettings& settings,
                                            afl::string::Translator& tx)
    : Widget(),
      m_root(root),
      m_state(state),
      m_settings(settings),
      m_playerNames(),
      m_teamSettings(),
      m_gestureDecoder(root, *this),
      m_renderers(),
      m_currentRenderer(),
      m_colorScheme(ui::BLACK_COLOR_SET, root.colorScheme()),
      m_leftStatus(root, tx),
      m_rightStatus(root, tx),
      m_grid(true),
      m_dragX(),
      m_dragY()
{
    m_statusIndex[0] = m_statusIndex[1] = nil;
    m_renderers.pushBackNew(new ThreeDRenderer(root, state, settings));
    m_renderers.pushBackNew(new FlatRenderer(root, state, settings));
    m_leftStatus.setColorScheme(m_colorScheme);
    m_rightStatus.setColorScheme(m_colorScheme);
}

client::vcr::flak::ArenaWidget::~ArenaWidget()
{ }

void
client::vcr::flak::ArenaWidget::init()
{
    for (size_t i = 0, n = m_renderers.size(); i < n; ++i) {
        m_renderers[i]->init();
    }
}

void
client::vcr::flak::ArenaWidget::setGrid(bool flag)
{
    if (m_grid != flag) {
        m_grid = flag;
        requestRedraw();
    }
}

bool
client::vcr::flak::ArenaWidget::hasGrid() const
{
    return m_grid;
}

void
client::vcr::flak::ArenaWidget::setMode(Mode_t m)
{
    if (m != m_currentRenderer) {
        m_currentRenderer = m;
        requestRedraw();
    }
}

client::vcr::flak::ArenaWidget::Mode_t
client::vcr::flak::ArenaWidget::getMode() const
{
    return m_currentRenderer;
}

void
client::vcr::flak::ArenaWidget::setObserve(Side side, size_t index)
{
    UnitStatusWidget& w = (side == LeftSide ? m_leftStatus : m_rightStatus);

    size_t old = m_statusIndex[side];
    m_statusIndex[side] = index;

    if (index == nil) {
        if (old != nil) {
            // Remove a panel
            removeChild(w);
        }
    } else {
        if (old == nil) {
            // Add a panel
            addChild(w, 0);
            placeChildren();
        }
        initStatus(w, index);
    }
}

void
client::vcr::flak::ArenaWidget::toggleObserve(Side side, size_t index)
{
    if (index == m_statusIndex[side]) {
        setObserve(side, nil);
    } else {
        setObserve(side, index);

        // If other side now shows the same, disable it
        Side other = static_cast<Side>(!side);
        if (m_statusIndex[other] == index) {
            setObserve(other, nil);
        }
    }
}

void
client::vcr::flak::ArenaWidget::updateObservers()
{
    updateStatus(m_leftStatus, m_statusIndex[LeftSide]);
    updateStatus(m_rightStatus, m_statusIndex[RightSide]);
}

void
client::vcr::flak::ArenaWidget::setNumberFormatter(util::NumberFormatter fmt)
{
    m_leftStatus.setNumberFormatter(fmt);
    m_rightStatus.setNumberFormatter(fmt);
}

void
client::vcr::flak::ArenaWidget::setPlayerNames(const game::PlayerArray<String_t>& names)
{
    m_playerNames = names;
}

void
client::vcr::flak::ArenaWidget::setTeamSettings(const game::TeamSettings& teams)
{
    m_teamSettings.copyFrom(teams);
}

String_t
client::vcr::flak::ArenaWidget::toString(Mode_t m, afl::string::Translator& tx)
{
    switch (m) {
     case UserConfiguration::FlatMode:   return tx("flat");
     case UserConfiguration::ThreeDMode: return tx("3-D");
    }
    return String_t();
}

void
client::vcr::flak::ArenaWidget::draw(gfx::Canvas& can)
{
    size_t index = m_currentRenderer;
    if (index < m_renderers.size()) {
        m_renderers[index]->draw(can, getExtent(), m_grid);
    }
    defaultDrawChildren(can);
}

void
client::vcr::flak::ArenaWidget::handleStateChange(State st, bool enable)
{
    if (st == ActiveState && !enable) {
        m_gestureDecoder.cancelGesture();
    }
}

void
client::vcr::flak::ArenaWidget::requestChildRedraw(Widget& /*child*/, const gfx::Rectangle& area)
{
    requestRedraw(area);
}

void
client::vcr::flak::ArenaWidget::handleChildAdded(Widget& /*child*/)
{
    requestRedraw();
}

void
client::vcr::flak::ArenaWidget::handleChildRemove(Widget& /*child*/)
{
    requestRedraw();
}

void
client::vcr::flak::ArenaWidget::handlePositionChange()
{
    placeChildren();
    requestRedraw();
}

void
client::vcr::flak::ArenaWidget::handleChildPositionChange(Widget& /*child*/, const gfx::Rectangle& /*oldPosition*/)
{
    requestRedraw();
}

ui::layout::Info
client::vcr::flak::ArenaWidget::getLayoutInfo() const
{
    return ui::layout::Info(gfx::Point(400, 400), ui::layout::Info::GrowBoth);
}

bool
client::vcr::flak::ArenaWidget::handleKey(util::Key_t key, int prefix)
{
    return defaultHandleKey(key, prefix);
}

bool
client::vcr::flak::ArenaWidget::handleMouse(gfx::Point pt, MouseButtons_t pressedButtons)
{
    uint32_t now = afl::sys::Time::getTickCounter();
    if (m_gestureDecoder.isActive()) {
        return m_gestureDecoder.handleMouse(pt, pressedButtons, now);
    }

    if (defaultHandleMouse(pt, pressedButtons)) {
        return true;
    }

    if (getExtent().contains(pt) && m_gestureDecoder.handleMouse(pt, pressedButtons, now)) {
        requestActive();
        return true;
    }

    return false;
}

void
client::vcr::flak::ArenaWidget::placeChildren()
{
    if (m_statusIndex[LeftSide] != nil) {
        gfx::Rectangle r(gfx::Point(), m_leftStatus.getLayoutInfo().getPreferredSize());
        r.moveToEdge(getExtent(), gfx::LeftAlign, gfx::BottomAlign, 5);
        if (m_leftStatus.getExtent() != r) {
            m_leftStatus.setExtent(r);
        }
    }

    if (m_statusIndex[RightSide] != nil) {
        gfx::Rectangle r(gfx::Point(), m_rightStatus.getLayoutInfo().getPreferredSize());
        r.moveToEdge(getExtent(), gfx::RightAlign, gfx::BottomAlign, 5);
        if (m_rightStatus.getExtent() != r) {
            m_rightStatus.setExtent(r);
        }
    }
}

void
client::vcr::flak::ArenaWidget::initStatus(UnitStatusWidget& w, size_t index)
{
    if (index != nil) {
        if (const VisualisationState::Ship* sh = m_state.ships().at(index)) {
            UnitStatusWidget::Data data;
            data.unitName      = sh->name;
            data.ownerName     = m_playerNames.get(sh->player);
            data.beamName      = sh->beamName;
            data.launcherName  = sh->torpedoName;
            data.unitImageName = sh->isPlanet
                ? ui::res::PLANET
                : sh->hullPictureNr != 0
                ? sh->hullNr != 0
                ? ui::res::makeResourceId(ui::res::SHIP, sh->hullPictureNr, sh->hullNr)
                : ui::res::makeResourceId(ui::res::SHIP, sh->hullPictureNr)
                : ui::res::SHIP;
            data.numBeams      = sh->numBeams;
            data.numLaunchers  = sh->numLaunchers;
            data.numBays       = sh->numBays;
            data.relation      = m_teamSettings.getPlayerRelation(sh->player);
            data.isPlanet      = sh->isPlanet;
            w.setData(data);
            updateStatus(w, index);
        }
    }
}

void
client::vcr::flak::ArenaWidget::updateStatus(UnitStatusWidget& w, size_t index)
{
    if (index != nil) {
        if (const VisualisationState::Ship* sh = m_state.ships().at(index)) {
            w.setProperty(UnitStatusWidget::NumFighters,  sh->numFighters);
            w.setProperty(UnitStatusWidget::NumTorpedoes, sh->numTorpedoes);
            w.setProperty(UnitStatusWidget::Shield,       sh->shield);
            w.setProperty(UnitStatusWidget::Damage,       sh->damage);
            w.setProperty(UnitStatusWidget::Crew,         sh->crew);

            for (int i = 0, n = int(sh->beamCharge.size()); i < n; ++i) {
                w.setWeaponLevel(UnitStatusWidget::Beam, i, sh->beamCharge[i]);
            }

            for (int i = 0, n = int(sh->launcherCharge.size()); i < n; ++i) {
                w.setWeaponLevel(UnitStatusWidget::Launcher, i, sh->launcherCharge[i]);
            }
        }
    }
}

void
client::vcr::flak::ArenaWidget::onTap(int x, int y, int /*seq*/)
{
    size_t index = m_currentRenderer;
    if (index < m_renderers.size()) {
        std::pair<Renderer::What,size_t> obj = m_renderers[index]->findObject(x, y, getExtent());
        switch (obj.first) {
         case Renderer::NoObject:
            break;
         case Renderer::ShipObject:
            sig_shipClick.raise(obj.second);
            break;
         case Renderer::FleetObject:
            sig_fleetClick.raise(obj.second);
            break;
        }
    }
}

bool
client::vcr::flak::ArenaWidget::onDragStart(int x, int y)
{
    m_dragX = x;
    m_dragY = y;
    return true;
}

void
client::vcr::flak::ArenaWidget::onDrag(int x, int y)
{
    int dx = x - m_dragX;
    int dy = y - m_dragY;
    m_dragX = x;
    m_dragY = y;

    size_t index = m_currentRenderer;
    if (index < m_renderers.size()) {
        sig_change.raise(m_renderers[index]->drag(dx, dy, getExtent()));
    }
}

void
client::vcr::flak::ArenaWidget::onDragEnd()
{ }
