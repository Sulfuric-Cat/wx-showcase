#include "wxshowcase/ui/demo_page.hpp"
#include "wxshowcase/ui/register_page.hpp"

#include <wx/cursor.h>
#include <wx/dcbuffer.h>
#include <wx/image.h>
#include <wx/log.h>
#include <wx/menu.h>
#include <wx/settings.h>
#include <wx/utils.h>

#include <cmath>

namespace {

using namespace wxshowcase;

// Shows the mouse events it receives.
class MousePad : public wxWindow {
public:
    explicit MousePad(wxWindow* parent)
        : wxWindow(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize,
                   wxFULL_REPAINT_ON_RESIZE | wxBORDER_THEME)
    {
        SetBackgroundStyle(wxBG_STYLE_PAINT);
        SetMinSize(FromDIP(wxSize(320, 200)));
        SetCursor(wxCursor(wxCURSOR_CROSS));
        Bind(wxEVT_PAINT, &MousePad::OnPaint, this);

        // One handler for all the events of the mouse. Event types are typed
        // tags, which is what lets Bind() check the handler's signature.
        for (const wxEventTypeTag<wxMouseEvent>& type :
             {wxEVT_LEFT_DOWN, wxEVT_LEFT_UP, wxEVT_LEFT_DCLICK, wxEVT_MIDDLE_DOWN,
              wxEVT_MIDDLE_UP, wxEVT_MIDDLE_DCLICK, wxEVT_RIGHT_DOWN, wxEVT_RIGHT_UP,
              wxEVT_RIGHT_DCLICK, wxEVT_AUX1_DOWN, wxEVT_AUX2_DOWN, wxEVT_MOTION,
              wxEVT_ENTER_WINDOW, wxEVT_LEAVE_WINDOW, wxEVT_MOUSEWHEEL})
            Bind(type, &MousePad::OnMouse, this);

        // Sent for a right click, but also for the menu key.
        Bind(wxEVT_CONTEXT_MENU, [this](wxContextMenuEvent& event) {
            wxMenu menu;
            menu.Append(wxID_ANY, event.GetPosition() == wxDefaultPosition
                                      ? "Opened from the keyboard"
                                      : "Opened with the mouse");
            menu.Append(wxID_CLEAR, "Reset the wheel total");
            if (GetPopupMenuSelectionFromUser(menu) == wxID_CLEAR) {
                m_wheel = 0;
                Refresh();
            }
        });

        // Touch pads and touch screens: ask for gestures, where supported.
        if (EnableTouchEvents(wxTOUCH_ZOOM_GESTURE | wxTOUCH_ROTATE_GESTURE |
                              wxTOUCH_PRESS_GESTURES)) {
            Bind(wxEVT_GESTURE_ZOOM, [](wxZoomGestureEvent& event) {
                wxLogMessage("wxEVT_GESTURE_ZOOM: factor %.2f", event.GetZoomFactor());
            });
            Bind(wxEVT_GESTURE_ROTATE, [](wxRotateGestureEvent& event) {
                wxLogMessage("wxEVT_GESTURE_ROTATE: %.2f rad", event.GetRotationAngle());
            });
            Bind(wxEVT_LONG_PRESS, [](wxLongPressEvent&) { wxLogMessage("wxEVT_LONG_PRESS"); });
            Bind(wxEVT_TWO_FINGER_TAP,
                 [](wxTwoFingerTapEvent&) { wxLogMessage("wxEVT_TWO_FINGER_TAP"); });
        }
    }

private:
    void OnMouse(wxMouseEvent& event)
    {
        const wxEventType type = event.GetEventType();
        m_inside = type != wxEVT_LEAVE_WINDOW;
        m_position = event.GetPosition();

        if (type == wxEVT_MOUSEWHEEL) {
            // The rotation is in units of GetWheelDelta() per notch.
            m_wheel += event.GetWheelRotation();
            wxLogMessage("wxEVT_MOUSEWHEEL: rotation %d, %s axis%s", event.GetWheelRotation(),
                         event.GetWheelAxis() == wxMOUSE_WHEEL_VERTICAL ? "vertical"
                                                                        : "horizontal",
                         event.IsPageScroll() ? ", by pages" : "");
        } else if (type != wxEVT_MOTION) {
            static const std::pair<wxEventType, const char*> names[] = {
                {wxEVT_LEFT_DOWN, "wxEVT_LEFT_DOWN"},     {wxEVT_LEFT_UP, "wxEVT_LEFT_UP"},
                {wxEVT_LEFT_DCLICK, "wxEVT_LEFT_DCLICK"}, {wxEVT_MIDDLE_DOWN, "wxEVT_MIDDLE_DOWN"},
                {wxEVT_MIDDLE_UP, "wxEVT_MIDDLE_UP"},     {wxEVT_MIDDLE_DCLICK, "wxEVT_MIDDLE_DCLICK"},
                {wxEVT_RIGHT_DOWN, "wxEVT_RIGHT_DOWN"},   {wxEVT_RIGHT_UP, "wxEVT_RIGHT_UP"},
                {wxEVT_RIGHT_DCLICK, "wxEVT_RIGHT_DCLICK"}, {wxEVT_AUX1_DOWN, "wxEVT_AUX1_DOWN"},
                {wxEVT_AUX2_DOWN, "wxEVT_AUX2_DOWN"},     {wxEVT_ENTER_WINDOW, "wxEVT_ENTER_WINDOW"},
                {wxEVT_LEAVE_WINDOW, "wxEVT_LEAVE_WINDOW"},
            };
            for (const auto& [eventType, name] : names) {
                if (eventType == type) {
                    wxLogMessage("%s at (%d, %d)%s%s%s", name, m_position.x, m_position.y,
                                 event.ControlDown() ? " +Ctrl" : "",
                                 event.ShiftDown() ? " +Shift" : "",
                                 event.AltDown() ? " +Alt" : "");
                }
            }
        }
        Refresh();
        event.Skip();  // keep the default behaviour (focus, context menu)
    }

    void OnPaint(wxPaintEvent&)
    {
        wxAutoBufferedPaintDC dc(this);
        dc.SetBackground(wxBrush(wxSystemSettings::GetColour(wxSYS_COLOUR_WINDOW)));
        dc.Clear();
        dc.SetTextForeground(wxSystemSettings::GetColour(wxSYS_COLOUR_WINDOWTEXT));
        const wxSize size = GetClientSize();

        if (!m_inside) {
            dc.DrawLabel("Move the mouse here, click, double-click, right-click, turn the wheel",
                         wxRect(size), wxALIGN_CENTRE);
            return;
        }
        // wxGetMouseState() tells which buttons and modifiers are down now.
        const wxMouseState state = wxGetMouseState();
        dc.SetPen(wxPen(wxColour(41, 128, 185), 1, wxPENSTYLE_SHORT_DASH));
        dc.DrawLine(0, m_position.y, size.x, m_position.y);
        dc.DrawLine(m_position.x, 0, m_position.x, size.y);
        dc.SetPen(wxPen(wxColour(192, 57, 43), FromDIP(2)));
        dc.SetBrush(state.LeftIsDown() ? wxBrush(wxColour(192, 57, 43)) : *wxTRANSPARENT_BRUSH);
        dc.DrawCircle(m_position, FromDIP(state.LeftIsDown() ? 12 : 8));

        dc.DrawText(wxString::Format("position (%d, %d)   buttons: %s%s%s   wheel total: %d",
                                     m_position.x, m_position.y,
                                     state.LeftIsDown() ? "left " : "",
                                     state.MiddleIsDown() ? "middle " : "",
                                     state.RightIsDown() ? "right " : "", m_wheel),
                    FromDIP(8), FromDIP(6));
    }

    wxPoint m_position;
    bool m_inside = false;
    int m_wheel = 0;
};

// A cursor made by the program: a circle with a dot, hot spot in the centre.
wxCursor MakeTargetCursor()
{
    const int size = 32;
    wxImage image(size, size);
    image.InitAlpha();
    for (int y = 0; y < size; ++y) {
        for (int x = 0; x < size; ++x) {
            const double distance = std::hypot(x - 15.5, y - 15.5);
            const bool ring = distance > 10.5 && distance < 13.5;
            const bool dot = distance < 2.5;
            image.SetRGB(x, y, 220, 40, 40);
            image.SetAlpha(x, y, ring || dot ? 255 : 0);
        }
    }
    image.SetOption(wxIMAGE_OPTION_CUR_HOTSPOT_X, 16);
    image.SetOption(wxIMAGE_OPTION_CUR_HOTSPOT_Y, 16);
    return wxCursor(image);
}

class MousePage : public ui::DemoPage {
public:
    explicit MousePage(wxWindow* parent);
};

MousePage::MousePage(wxWindow* parent) : DemoPage(parent)
{
    auto* events = AddSection("wxMouseEvent", wxVERTICAL, 1);
    events->Add(new MousePad(Box(events)), ui::Fill(1));

    auto* cursors = AddSection("wxCursor: move the mouse over a name to see the cursor");
    auto* grid = new wxWrapSizer(wxHORIZONTAL, wxREMOVE_LEADING_SPACES);
    cursors->Add(grid, wxSizerFlags().Expand());
    const std::pair<const char*, wxStockCursor> stock[] = {
        {"ARROW", wxCURSOR_ARROW},           {"HAND", wxCURSOR_HAND},
        {"IBEAM", wxCURSOR_IBEAM},           {"CROSS", wxCURSOR_CROSS},
        {"WAIT", wxCURSOR_WAIT},             {"ARROWWAIT", wxCURSOR_ARROWWAIT},
        {"SIZENS", wxCURSOR_SIZENS},         {"SIZEWE", wxCURSOR_SIZEWE},
        {"SIZENESW", wxCURSOR_SIZENESW},     {"SIZENWSE", wxCURSOR_SIZENWSE},
        {"SIZING", wxCURSOR_SIZING},         {"NO_ENTRY", wxCURSOR_NO_ENTRY},
        {"QUESTION_ARROW", wxCURSOR_QUESTION_ARROW}, {"MAGNIFIER", wxCURSOR_MAGNIFIER},
        {"PENCIL", wxCURSOR_PENCIL},         {"PAINT_BRUSH", wxCURSOR_PAINT_BRUSH},
        {"SPRAYCAN", wxCURSOR_SPRAYCAN},     {"BULLSEYE", wxCURSOR_BULLSEYE},
        {"OPEN_HAND", wxCURSOR_OPEN_HAND},   {"CLOSED_HAND", wxCURSOR_CLOSED_HAND},
        {"POINT_LEFT", wxCURSOR_POINT_LEFT}, {"POINT_RIGHT", wxCURSOR_POINT_RIGHT},
        {"RIGHT_ARROW", wxCURSOR_RIGHT_ARROW}, {"BLANK", wxCURSOR_BLANK},
    };
    const auto addCell = [&](const wxString& name, const wxCursor& cursor) {
        auto* cell = new wxStaticText(Box(cursors), wxID_ANY, name, wxDefaultPosition,
                                      FromDIP(wxSize(132, 26)),
                                      wxALIGN_CENTRE_HORIZONTAL | wxST_NO_AUTORESIZE |
                                          wxBORDER_SIMPLE);
        cell->SetFont(cell->GetFont().Smaller());
        cell->SetCursor(cursor);
        grid->Add(cell, wxSizerFlags().Border(wxALL, FromDIP(2)));
    };
    for (const auto& [name, id] : stock)
        addCell(name, wxCursor(id));
    addCell("made from a wxImage", MakeTargetCursor());

    auto* global = AddSection("Changing the cursor for the whole application", wxHORIZONTAL);
    global->Add(ui::ActionButton(Box(global), "wxBusyCursor for 2 seconds", [] {
                    const wxBusyCursor busy;
                    wxMilliSleep(2000);
                }),
                ui::Cell());
    global->Add(ui::ActionButton(Box(global), "Where is the mouse?", [] {
                    const wxPoint screen = wxGetMousePosition();
                    const wxWindow* under = wxFindWindowAtPoint(screen);
                    wxLogMessage("Mouse at (%d, %d) on the screen, over a %s", screen.x, screen.y,
                                 under ? under->GetClassInfo()->GetClassName() : wxS("nothing"));
                }),
                ui::Cell());
}

WXSHOWCASE_PAGE(MousePage, core::category::kEvents, 30, "Mouse and cursors",
                "All the mouse events with their position, buttons, modifiers and wheel, "
                "context menus, touch gestures, the stock cursors and a cursor created from "
                "an image.",
                "wxMouseEvent", "wxMouseState", "wxContextMenuEvent", "wxCursor",
                "wxBusyCursor", "wxZoomGestureEvent", "wxRotateGestureEvent");

}  // namespace
