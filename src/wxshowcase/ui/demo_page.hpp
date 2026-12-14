// Building blocks shared by the demo pages.
#pragma once

#include <wx/bitmap.h>
#include <wx/button.h>
#include <wx/font.h>
#include <wx/panel.h>
#include <wx/scrolwin.h>
#include <wx/sizer.h>
#include <wx/statbox.h>
#include <wx/stattext.h>
#include <wx/string.h>
#include <wx/textctrl.h>
#include <wx/wrapsizer.h>

#include <functional>
#include <utility>
#include <vector>

namespace wxshowcase::ui {

// Base class of most pages: a scrollable panel with a vertical sizer to which
// the page adds labelled sections.
class DemoPage : public wxScrolled<wxPanel> {
public:
    explicit DemoPage(wxWindow* parent);

protected:
    wxBoxSizer* Root() const { return m_root; }

    // Adds a titled group. The controls that go into it must be created with
    // Box(section) as their parent.
    wxStaticBoxSizer* AddSection(const wxString& title, int orient = wxVERTICAL,
                                 int proportion = 0);

    // The window that the controls of a section must be created in.
    static wxWindow* Box(wxStaticBoxSizer* section) { return section->GetStaticBox(); }

    // Adds explanatory text directly to the page. It is wrapped to the width
    // of the page, however long it is.
    wxStaticText* AddNote(const wxString& text);

private:
    void WrapNotes();

    wxBoxSizer* m_root;
    std::vector<std::pair<wxStaticText*, wxString>> m_notes;
    int m_wrapWidth = -1;
};

// Sizer flags used all over the pages: default border, vertically centred.
inline wxSizerFlags Cell(int proportion = 0)
{
    return wxSizerFlags(proportion).Border().CentreVertical();
}
// The same for items that should also grow in the other direction.
inline wxSizerFlags Fill(int proportion = 0)
{
    return wxSizerFlags(proportion).Border().Expand();
}

wxStaticText* Label(wxWindow* parent, const wxString& text);
// Secondary (greyed) text.
wxStaticText* Note(wxWindow* parent, const wxString& text);

// A button that runs the given function when clicked.
wxButton* ActionButton(wxWindow* parent, const wxString& label, std::function<void()> action);

wxFont MonospaceFont();

// A read-only multi-line text control with a fixed-pitch font, for showing
// textual results.
wxTextCtrl* NewOutput(wxWindow* parent, int rows = 8);

// Stands in for a page whose subject is not available in this build.
class UnavailablePage : public wxPanel {
public:
    UnavailablePage(wxWindow* parent, const wxString& what, const wxString& why);
};

// Directory holding the contents of the project's data/ directory at run time.
wxString DataDir();
// Full path of a file below DataDir(); the argument uses '/' as separator.
wxString DataPath(const wxString& relative);

// Whether CaptureWindow() works on this platform.
bool CanCaptureWindows();
// Copies what is currently on screen in the area of the window to a bitmap.
// Returns an invalid bitmap where that is not possible.
wxBitmap CaptureWindow(wxWindow* window);

}  // namespace wxshowcase::ui
