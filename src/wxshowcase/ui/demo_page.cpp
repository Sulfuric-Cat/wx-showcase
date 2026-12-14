#include "wxshowcase/ui/demo_page.hpp"

#include <wx/dcmemory.h>
#include <wx/dcscreen.h>
#include <wx/filename.h>
#include <wx/settings.h>
#include <wx/stdpaths.h>

namespace wxshowcase::ui {

DemoPage::DemoPage(wxWindow* parent)
    : wxScrolled<wxPanel>(parent, wxID_ANY), m_root(new wxBoxSizer(wxVERTICAL))
{
    SetScrollRate(FromDIP(10), FromDIP(10));
    SetSizer(m_root);
    Bind(wxEVT_SIZE, [this](wxSizeEvent& event) {
        event.Skip();
        WrapNotes();
    });
}

wxStaticBoxSizer* DemoPage::AddSection(const wxString& title, int orient, int proportion)
{
    auto* section = new wxStaticBoxSizer(orient, this, title);
    m_root->Add(section, wxSizerFlags(proportion).Expand().Border());
    return section;
}

wxStaticText* DemoPage::AddNote(const wxString& text)
{
    wxStaticText* note = Note(this, text);
    // Until the real width is known, don't let a long text make the page wide.
    note->Wrap(FromDIP(500));
    m_root->Add(note, wxSizerFlags().Border(wxLEFT | wxRIGHT | wxTOP));
    m_notes.emplace_back(note, text);
    return note;
}

void DemoPage::WrapNotes()
{
    const int width = GetClientSize().x - 2 * wxSizerFlags::GetDefaultBorder() - FromDIP(4);
    if (m_notes.empty() || width <= 0 || width == m_wrapWidth)
        return;
    m_wrapWidth = width;
    for (const auto& [note, text] : m_notes) {
        note->SetLabel(text);
        note->Wrap(width);
    }
    FitInside();
}

wxStaticText* Label(wxWindow* parent, const wxString& text)
{
    return new wxStaticText(parent, wxID_ANY, text);
}

wxStaticText* Note(wxWindow* parent, const wxString& text)
{
    auto* note = new wxStaticText(parent, wxID_ANY, text);
    note->SetForegroundColour(wxSystemSettings::GetColour(wxSYS_COLOUR_GRAYTEXT));
    return note;
}

wxButton* ActionButton(wxWindow* parent, const wxString& label, std::function<void()> action)
{
    auto* button = new wxButton(parent, wxID_ANY, label);
    button->Bind(wxEVT_BUTTON, [action = std::move(action)](wxCommandEvent&) { action(); });
    return button;
}

wxFont MonospaceFont()
{
    return wxFont(wxFontInfo(wxNORMAL_FONT->GetPointSize()).Family(wxFONTFAMILY_TELETYPE));
}

wxTextCtrl* NewOutput(wxWindow* parent, int rows)
{
    auto* text = new wxTextCtrl(parent, wxID_ANY, wxString(), wxDefaultPosition, wxDefaultSize,
                                wxTE_MULTILINE | wxTE_READONLY | wxTE_DONTWRAP | wxTE_RICH2);
    text->SetFont(MonospaceFont());
    text->SetMinSize(wxSize(-1, rows * text->GetCharHeight() + text->FromDIP(12)));
    return text;
}

UnavailablePage::UnavailablePage(wxWindow* parent, const wxString& what, const wxString& why)
    : wxPanel(parent)
{
    auto* title = new wxStaticText(this, wxID_ANY, what + " is not available in this build");
    title->SetFont(title->GetFont().Bold());

    auto* sizer = new wxBoxSizer(wxVERTICAL);
    sizer->AddStretchSpacer();
    sizer->Add(title, wxSizerFlags().Centre().Border());
    sizer->Add(Note(this, why), wxSizerFlags().Centre().Border());
    sizer->AddStretchSpacer();
    SetSizer(sizer);
}

wxString DataDir()
{
    static wxString dir;
    if (!dir.empty())
        return dir;

    const wxStandardPaths& paths = wxStandardPaths::Get();
    const wxFileName exe(paths.GetExecutablePath());

    wxArrayString candidates;
    // Build tree and portable installations: data/ next to the executable.
    candidates.push_back(exe.GetPath() + wxFILE_SEP_PATH + "data");
    // Unix-style installation: <prefix>/bin + <prefix>/share/wxshowcase.
    wxFileName share = wxFileName::DirName(exe.GetPath());
    share.RemoveLastDir();
    share.AppendDir("share");
    share.AppendDir("wxshowcase");
    candidates.push_back(share.GetPath());
    // Whatever the platform convention is (app bundle resources on macOS).
    candidates.push_back(paths.GetResourcesDir());
#ifdef WXSHOWCASE_SOURCE_DATA_DIR
    // Last resort when running an executable that was moved around.
    candidates.push_back(wxString::FromUTF8(WXSHOWCASE_SOURCE_DATA_DIR));
#endif

    for (const wxString& candidate : candidates) {
        if (wxFileName::DirExists(candidate + wxFILE_SEP_PATH + "xrc")) {
            dir = candidate;
            return dir;
        }
    }
    dir = candidates.front();
    return dir;
}

wxString DataPath(const wxString& relative)
{
    wxString path = DataDir() + wxFILE_SEP_PATH + relative;
    path.Replace("/", wxString(wxFILE_SEP_PATH));
    return path;
}

bool CanCaptureWindows()
{
#ifdef __WXGTK__
    // wxScreenDC reads the root window through a cairo surface that keeps a
    // cached copy of the screen: the first capture is right, the following
    // ones repeat it. Better not to offer the function at all.
    return false;
#else
    return true;
#endif
}

wxBitmap CaptureWindow(wxWindow* window)
{
    const wxRect rect = window->GetScreenRect();
    if (!CanCaptureWindows() || rect.IsEmpty())
        return wxBitmap();

    wxBitmap bitmap(rect.GetSize());
    wxScreenDC screen;
    wxMemoryDC memory(bitmap);
    memory.Blit(0, 0, rect.width, rect.height, &screen, rect.x, rect.y);
    memory.SelectObject(wxNullBitmap);
    return bitmap;
}

}  // namespace wxshowcase::ui
