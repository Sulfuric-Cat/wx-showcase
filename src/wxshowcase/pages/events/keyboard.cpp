#include "wxshowcase/ui/demo_page.hpp"
#include "wxshowcase/ui/register_page.hpp"

#include <wx/accel.h>
#include <wx/dcbuffer.h>
#include <wx/log.h>
#include <wx/settings.h>
#include <wx/timer.h>

namespace {

using namespace wxshowcase;

enum { ID_AccelSave = wxID_HIGHEST + 400, ID_AccelFind, ID_AccelF5 };

// "Ctrl+Shift+A" and the like, as wxWidgets itself writes accelerators.
wxString DescribeKey(const wxKeyEvent& event)
{
    int flags = wxACCEL_NORMAL;
    if (event.ControlDown())
        flags |= wxACCEL_CTRL;
    if (event.AltDown())
        flags |= wxACCEL_ALT;
    if (event.ShiftDown())
        flags |= wxACCEL_SHIFT;
    if (event.RawControlDown() && !event.ControlDown())
        flags |= wxACCEL_RAW_CTRL;
    return wxAcceleratorEntry(flags, event.GetKeyCode()).ToString();
}

// A window that takes the keyboard focus and shows the keys it receives.
class KeyPad : public wxWindow {
public:
    explicit KeyPad(wxWindow* parent)
        : wxWindow(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize,
                   // wxWANTS_CHARS: also receive Tab, Enter and the arrows,
                   // which are otherwise used for navigation.
                   wxWANTS_CHARS | wxFULL_REPAINT_ON_RESIZE | wxBORDER_THEME)
    {
        SetBackgroundStyle(wxBG_STYLE_PAINT);
        SetMinSize(FromDIP(wxSize(300, 150)));
        Bind(wxEVT_PAINT, &KeyPad::OnPaint, this);
        Bind(wxEVT_KEY_DOWN, [this](wxKeyEvent& event) {
            m_key = DescribeKey(event);
            m_char.clear();
            wxLogMessage("wxEVT_KEY_DOWN: key code %d (%s), raw code 0x%X", event.GetKeyCode(),
                         m_key, static_cast<unsigned>(event.GetRawKeyCode()));
            Refresh();
            event.Skip();  // otherwise no wxEVT_CHAR would follow
        });
        Bind(wxEVT_CHAR, [this](wxKeyEvent& event) {
            // The character produced, after applying the keyboard layout,
            // dead keys and the input method.
            const wxChar ch = event.GetUnicodeKey();
            if (ch != WXK_NONE && ch >= 32) {
                m_char = wxString(wxUniChar(ch));
                wxLogMessage("wxEVT_CHAR: '%s' (U+%04X)", m_char, static_cast<unsigned>(ch));
            } else {
                wxLogMessage("wxEVT_CHAR: no printable character, key code %d",
                             event.GetKeyCode());
            }
            Refresh();
        });
        Bind(wxEVT_KEY_UP, [](wxKeyEvent& event) {
            wxLogMessage("wxEVT_KEY_UP: %s", DescribeKey(event));
        });
        Bind(wxEVT_LEFT_DOWN, [this](wxMouseEvent&) { SetFocus(); });
        Bind(wxEVT_SET_FOCUS, [this](wxFocusEvent&) { Refresh(); });
        Bind(wxEVT_KILL_FOCUS, [this](wxFocusEvent&) { Refresh(); });
    }

    bool AcceptsFocus() const override { return true; }

private:
    void OnPaint(wxPaintEvent&)
    {
        wxAutoBufferedPaintDC dc(this);
        dc.SetBackground(wxBrush(wxSystemSettings::GetColour(wxSYS_COLOUR_WINDOW)));
        dc.Clear();
        const wxRect area = GetClientRect();
        if (!HasFocus()) {
            dc.SetTextForeground(wxSystemSettings::GetColour(wxSYS_COLOUR_GRAYTEXT));
            dc.DrawLabel("Click here, then press keys", area, wxALIGN_CENTRE);
            return;
        }
        dc.SetTextForeground(wxSystemSettings::GetColour(wxSYS_COLOUR_WINDOWTEXT));
        dc.SetFont(GetFont().Scaled(2.2f).Bold());
        dc.DrawLabel(m_key.empty() ? wxString("Press a key") : m_key,
                     wxRect(area.x, area.y, area.width, area.height * 2 / 3), wxALIGN_CENTRE);
        dc.SetFont(GetFont());
        dc.DrawLabel(m_char.empty() ? wxString("(no character)")
                                    : wxString::Format("character: %s", m_char),
                     wxRect(area.x, area.height * 2 / 3, area.width, area.height / 3),
                     wxALIGN_CENTRE_HORIZONTAL | wxALIGN_TOP);
    }

    wxString m_key;
    wxString m_char;
};

class KeyboardPage : public ui::DemoPage {
public:
    explicit KeyboardPage(wxWindow* parent);

private:
    wxTimer m_timer;
};

KeyboardPage::KeyboardPage(wxWindow* parent) : DemoPage(parent), m_timer(this)
{
    auto* keys = AddSection("wxKeyEvent: wxEVT_KEY_DOWN, wxEVT_CHAR and wxEVT_KEY_UP", wxVERTICAL,
                            1);
    keys->Add(new KeyPad(Box(keys)), ui::Fill(1));
    keys->Add(ui::Note(Box(keys),
                       "Key codes identify keys (\"A\" whatever the Shift state); wxEVT_CHAR "
                       "carries the resulting character (\"a\", \"A\", or an accented letter)."),
              wxSizerFlags().Border(wxLEFT | wxRIGHT | wxBOTTOM));

    // --- Accelerators ------------------------------------------------------
    auto* accelerators = AddSection("wxAcceleratorTable: shortcuts without a menu");
    accelerators->Add(ui::Label(Box(accelerators),
                                "While the focus is anywhere on this page: Ctrl+S, "
                                "Ctrl+Shift+F and F5 send command events."),
                      wxSizerFlags().Border());
    const wxAcceleratorEntry entries[] = {
        {wxACCEL_CTRL, 'S', ID_AccelSave},
        {wxACCEL_CTRL | wxACCEL_SHIFT, 'F', ID_AccelFind},
        {wxACCEL_NORMAL, WXK_F5, ID_AccelF5},
    };
    SetAcceleratorTable(wxAcceleratorTable(WXSIZEOF(entries), entries));
    Bind(wxEVT_MENU, [](wxCommandEvent&) { wxLogMessage("Accelerator Ctrl+S"); }, ID_AccelSave);
    Bind(wxEVT_MENU, [](wxCommandEvent&) { wxLogMessage("Accelerator Ctrl+Shift+F"); },
         ID_AccelFind);
    Bind(wxEVT_MENU, [](wxCommandEvent&) { wxLogMessage("Accelerator F5"); }, ID_AccelF5);

    // --- Char hook ---------------------------------------------------------
    auto* hook = AddSection("wxEVT_CHAR_HOOK: a parent sees keys before its children",
                            wxHORIZONTAL);
    auto* field = new wxTextCtrl(Box(hook), wxID_ANY, "Press F1 or Escape in this field",
                                 wxDefaultPosition, FromDIP(wxSize(280, -1)));
    hook->Add(field, ui::Cell());
    // Bound on the page, not on the text control.
    Bind(wxEVT_CHAR_HOOK, [](wxKeyEvent& event) {
        if (event.GetKeyCode() == WXK_F1)
            wxLogMessage("wxEVT_CHAR_HOOK: F1 intercepted by the page");
        else if (event.GetKeyCode() == WXK_ESCAPE)
            wxLogMessage("wxEVT_CHAR_HOOK: Escape intercepted by the page");
        else
            event.Skip();  // everything else goes on to the focused control
    });

    // --- Key state ---------------------------------------------------------
    auto* state = AddSection("wxGetKeyState(): the state of a key at any time", wxHORIZONTAL);
    const std::pair<const char*, wxKeyCode> watched[] = {
        {"Shift", WXK_SHIFT},         {"Ctrl", WXK_CONTROL},   {"Alt", WXK_ALT},
        {"Caps Lock", WXK_CAPITAL},   {"Num Lock", WXK_NUMLOCK},
    };
    std::vector<std::pair<wxStaticText*, wxKeyCode>> labels;
    for (const auto& [name, code] : watched) {
        auto* label = new wxStaticText(Box(state), wxID_ANY, name, wxDefaultPosition,
                                       wxDefaultSize, wxALIGN_CENTRE_HORIZONTAL | wxBORDER_SIMPLE);
        label->SetMinSize(FromDIP(wxSize(90, -1)));
        state->Add(label, ui::Cell());
        labels.emplace_back(label, code);
    }
    Bind(wxEVT_TIMER, [this, labels](wxTimerEvent&) {
        if (!IsShownOnScreen())
            return;
        for (const auto& [label, code] : labels) {
            // For the lock keys this is whether the lock is on.
            const bool down = wxGetKeyState(code);
            const wxFont font = down ? GetFont().Bold() : GetFont();
            if (label->GetFont() != font) {
                label->SetFont(font);
                label->SetForegroundColour(down ? wxColour(192, 57, 43)
                                                : GetForegroundColour());
                label->Refresh();
            }
        }
    });
    m_timer.Start(100);
}

WXSHOWCASE_PAGE(KeyboardPage, core::category::kEvents, 20, "Keyboard",
                "Key events with their codes, characters and modifiers, accelerator tables, "
                "intercepting keys in a parent window and polling the state of keys.",
                "wxKeyEvent", "wxAcceleratorTable", "wxAcceleratorEntry", "wxFocusEvent");

}  // namespace
