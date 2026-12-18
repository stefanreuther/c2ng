/**
  *  \file client/dialogs/newdrawing.cpp
  *  \brief "New Drawing" dialog
  */

#include "client/dialogs/newdrawing.hpp"
#include "afl/base/deleter.hpp"
#include "afl/string/format.hpp"
#include "client/dialogs/newdrawingtag.hpp"
#include "client/downlink.hpp"
#include "client/widgets/helpwidget.hpp"
#include "game/proxy/drawingproxy.hpp"
#include "ui/eventloop.hpp"
#include "ui/group.hpp"
#include "ui/layout/hbox.hpp"
#include "ui/layout/vbox.hpp"
#include "ui/spacer.hpp"
#include "ui/widgets/button.hpp"
#include "ui/widgets/framegroup.hpp"
#include "ui/widgets/optiongrid.hpp"
#include "ui/widgets/quit.hpp"
#include "ui/widgets/statictext.hpp"
#include "ui/window.hpp"

using game::map::Drawing;
using ui::widgets::Button;
using ui::widgets::FrameGroup;
using ui::widgets::OptionGrid;

namespace {
    const int IdTag = 42;

    class NewDrawingDialog {
     public:
        NewDrawingDialog(client::dialogs::NewDrawingInfo& result,
                         ui::Root& root,
                         util::RequestSender<game::Session> gameSender,
                         afl::string::Translator& tx)
            : m_result(result),
              m_root(root),
              m_gameSender(gameSender),
              m_translator(tx),
              m_loop(root),
              m_tag(0, 0, root)
            {
                m_tag.addItem(IdTag, 't', m_translator("Tag"));
                m_tag.sig_click.add(this, &NewDrawingDialog::onTag);
                renderTag();
            }

        bool run()
            {
                // ex WNewDrawingDialog::buildDialog, CPaintWindow.DrawInterior
                afl::base::Deleter del;
                // VBox
                //   FrameGroup/VBox
                //     "What do you want to draw?"
                //     OptionGrid
                //       P | Polygon
                //       R | Rectangle
                //       C | Circle
                //       M | Marker
                //   FrameGroup/HBox
                //     OptionGrid
                //       T | Tag
                //   HBox
                //     ESC, H

                ui::Window& win = del.addNew(new ui::Window(m_translator("Starchart Drawing"), m_root.provider(), m_root.colorScheme(), ui::BLUE_WINDOW, ui::layout::VBox::instance5));

                FrameGroup& g1 = del.addNew(new FrameGroup(ui::layout::VBox::instance5, m_root.colorScheme(), ui::LoweredFrame));
                g1.setPadding(5);

                OptionGrid& g12 = del.addNew(new OptionGrid(0, 0, m_root));
                g12.addItem(Drawing::LineDrawing,      'p', m_translator("Polygon: set of lines, starting here"));
                g12.addItem(Drawing::RectangleDrawing, 'r', m_translator("Rectangle"));
                g12.addItem(Drawing::CircleDrawing,    'c', m_translator("Circle centered here"));
                g12.addItem(Drawing::MarkerDrawing,    'm', m_translator("Marker"));
                g12.sig_click.add(this, &NewDrawingDialog::onConfirm);

                FrameGroup& g2 = del.addNew(new FrameGroup(ui::layout::HBox::instance5, m_root.colorScheme(), ui::LoweredFrame));
                g2.setPadding(5);
                g2.add(m_tag);

                ui::Group& g3 = del.addNew(new ui::Group(ui::layout::HBox::instance5));
                ui::Widget& help = del.addNew(new client::widgets::HelpWidget(m_root, m_translator, m_gameSender, "pcc2:draw"));
                Button& btnCancel = del.addNew(new Button(m_translator("Cancel"), util::Key_Escape, m_root));
                Button& btnHelp   = del.addNew(new Button(m_translator("Help"), 'h', m_root));
                g3.add(btnHelp);
                g3.add(del.addNew(new ui::Spacer()));
                g3.add(btnCancel);

                g1.add(del.addNew(new ui::widgets::StaticText(m_translator("What do you want to draw into the starcharts?"), util::SkinColor::Static, "+", m_root.provider())));
                g1.add(g12);
                win.add(g1);
                win.add(g2);
                win.add(g3);
                win.add(help);
                win.add(del.addNew(new ui::widgets::Quit(m_root, m_loop)));
                win.pack();

                btnHelp.dispatchKeyTo(help);
                btnCancel.sig_fire.addNewClosure(m_loop.makeStop(0));

                m_root.centerWidget(win);
                m_root.add(win);
                return m_loop.run() != 0;
            }

        void onTag()
            {
                // Fetch tag list. Use our own DrawingProxy for simplicity.
                util::StringList tagList;
                client::Downlink link(m_root, m_translator);
                game::proxy::DrawingProxy(m_gameSender, m_root.engine().dispatcher())
                    .getTagList(link, tagList);
                tagList.sortAlphabetically();

                // Dialog
                client::dialogs::NewDrawingTag dlg(tagList, m_root, m_gameSender);
                dlg.setTagName(m_result.tagName);
                if (dlg.run(m_translator("Starchart Drawing"), m_translator, 0)) {
                    m_result.tagName = dlg.getTagName();
                    renderTag();
                }
            }

        void renderTag()
            {
                m_tag.findItem(IdTag).setValue(m_result.tagName.empty() ? String_t("none") : m_result.tagName);
            }

        void onConfirm(int type)
            {
                m_result.type = static_cast<Drawing::Type>(type);
                m_loop.stop(1);
            }

     private:
        client::dialogs::NewDrawingInfo& m_result;
        ui::Root& m_root;
        util::RequestSender<game::Session> m_gameSender;
        afl::string::Translator& m_translator;

        ui::EventLoop m_loop;
        OptionGrid m_tag;
    };
}

bool
client::dialogs::chooseNewDrawingParameters(NewDrawingInfo& result,
                                            ui::Root& root,
                                            util::RequestSender<game::Session> gameSender,
                                            afl::string::Translator& tx)
{
    return NewDrawingDialog(result, root, gameSender, tx).run();
}
