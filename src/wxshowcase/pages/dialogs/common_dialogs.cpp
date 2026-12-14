#include "wxshowcase/ui/demo_page.hpp"
#include "wxshowcase/ui/register_page.hpp"

#include <wx/colordlg.h>
#include <wx/dirdlg.h>
#include <wx/fdrepdlg.h>
#include <wx/filedlg.h>
#include <wx/filedlgcustomize.h>
#include <wx/fontdlg.h>
#include <wx/log.h>
#include <wx/stdpaths.h>

#include <memory>

namespace {

using namespace wxshowcase;

// Adds controls of the program to the native file dialog. The hook only
// describes them; wxFileDialog places them where the platform wants them.
class EncodingHook : public wxFileDialogCustomizeHook {
public:
    void AddCustomControls(wxFileDialogCustomize& customizer) override
    {
        customizer.AddStaticText("Encoding:");
        const wxString encodings[] = {"UTF-8", "UTF-16", "ISO 8859-1"};
        m_choice = customizer.AddChoice(WXSIZEOF(encodings), encodings);
        m_choice->SetSelection(0);
        m_bom = customizer.AddCheckBox("Write a byte order mark");
    }

    // Called when the dialog is accepted, while the controls still exist.
    void TransferDataFromCustomControls() override
    {
        m_encoding = m_choice->GetSelection();
        m_writeBom = m_bom->GetValue();
    }

    int GetEncoding() const { return m_encoding; }
    bool WriteBom() const { return m_writeBom; }

private:
    wxFileDialogChoice* m_choice = nullptr;
    wxFileDialogCheckBox* m_bom = nullptr;
    int m_encoding = 0;
    bool m_writeBom = false;
};

class CommonDialogsPage : public ui::DemoPage {
public:
    explicit CommonDialogsPage(wxWindow* parent);

private:
    void ShowFindDialog(bool replace);
    void OnFind(wxFindDialogEvent& event);

    wxStaticText* m_sample = nullptr;
    wxTextCtrl* m_text = nullptr;
    wxColourData m_colourData;  // remembers the custom colours between calls
    wxFindReplaceData m_findData{wxFR_DOWN};
    wxFindReplaceDialog* m_findDialog = nullptr;
};

CommonDialogsPage::CommonDialogsPage(wxWindow* parent) : DemoPage(parent)
{
    const auto add = [](wxStaticBoxSizer* section, const wxString& label,
                            std::function<void()> action) {
        section->Add(ui::ActionButton(Box(section), label, std::move(action)), ui::Cell());
    };
    const wxString wildcard = "C++ files (*.cpp;*.hpp;*.h)|*.cpp;*.hpp;*.h|"
                              "Text files (*.txt)|*.txt|All files (*.*)|*.*";

    // --- Files -------------------------------------------------------------
    auto* files = AddSection("wxFileDialog", wxHORIZONTAL);
    add(files, "Open", [this, wildcard] {
        wxFileDialog dialog(this, "Open a file", wxString(), wxString(), wildcard,
                            wxFD_OPEN | wxFD_FILE_MUST_EXIST);
        if (dialog.ShowModal() == wxID_OK)
            wxLogMessage("Open: %s (filter %d)", dialog.GetPath(), dialog.GetFilterIndex());
    });
    add(files, "Open several", [this, wildcard] {
        wxFileDialog dialog(this, "Open files", wxString(), wxString(), wildcard,
                            wxFD_OPEN | wxFD_FILE_MUST_EXIST | wxFD_MULTIPLE | wxFD_SHOW_HIDDEN);
        // An extra entry in the list of places of the dialog.
        dialog.AddShortcut(wxStandardPaths::Get().GetTempDir());
        if (dialog.ShowModal() != wxID_OK)
            return;
        wxArrayString paths;
        dialog.GetPaths(paths);
        wxLogMessage("%zu file(s) chosen", paths.size());
        for (const wxString& path : paths)
            wxLogMessage("    %s", path);
    });
    add(files, "Save", [this, wildcard] {
        wxFileDialog dialog(this, "Save the file as", wxString(), "untitled.cpp", wildcard,
                            wxFD_SAVE | wxFD_OVERWRITE_PROMPT);
        if (dialog.ShowModal() == wxID_OK)
            wxLogMessage("Save as: %s", dialog.GetPath());
    });
    add(files, "Save with extra controls", [this] {
        wxFileDialog dialog(this, "Export as text", wxString(), "export.txt",
                            "Text files (*.txt)|*.txt", wxFD_SAVE | wxFD_OVERWRITE_PROMPT);
        EncodingHook hook;
        dialog.SetCustomizeHook(hook);
        if (dialog.ShowModal() == wxID_OK) {
            static const char* const names[] = {"UTF-8", "UTF-16", "ISO 8859-1"};
            wxLogMessage("Export to %s as %s, %s a BOM", dialog.GetPath(),
                         names[hook.GetEncoding()], hook.WriteBom() ? "with" : "without");
        }
    });

    // --- Directories -------------------------------------------------------
    auto* dirs = AddSection("wxDirDialog", wxHORIZONTAL);
    add(dirs, "Choose a directory", [this] {
        wxDirDialog dialog(this, "Choose a directory", wxStandardPaths::Get().GetDocumentsDir(),
                           wxDD_DEFAULT_STYLE | wxDD_DIR_MUST_EXIST);
        if (dialog.ShowModal() == wxID_OK)
            wxLogMessage("Directory: %s", dialog.GetPath());
    });
    add(dirs, "Choose several", [this] {
        wxDirDialog dialog(this, "Choose directories", wxString(),
                           wxDD_DEFAULT_STYLE | wxDD_MULTIPLE);
        if (dialog.ShowModal() != wxID_OK)
            return;
        wxArrayString paths;
        dialog.GetPaths(paths);
        for (const wxString& path : paths)
            wxLogMessage("Directory: %s", path);
    });

    // --- Colour and font ---------------------------------------------------
    auto* looks = AddSection("wxColourDialog and wxFontDialog", wxHORIZONTAL);
    m_colourData.SetChooseAlpha(true);
    m_colourData.SetColour(wxColour(41, 128, 185));
    for (int i = 0; i < wxColourData::NUM_CUSTOM; ++i) {
        const auto level = static_cast<unsigned char>(255 - i * 15);
        m_colourData.SetCustomColour(i, wxColour(level, static_cast<unsigned char>(i * 15), 128));
    }
    add(looks, "Colour", [this] {
        wxColourDialog dialog(this, &m_colourData);
        dialog.SetTitle("wxColourDialog");
        // Sent while the dialog is open, where the platform supports it,
        // allowing a live preview.
        dialog.Bind(wxEVT_COLOUR_CHANGED, [this](wxColourDialogEvent& event) {
            m_sample->SetForegroundColour(event.GetColour());
            m_sample->Refresh();
        });
        const wxColour before = m_sample->GetForegroundColour();
        if (dialog.ShowModal() == wxID_OK) {
            m_colourData = dialog.GetColourData();
            m_sample->SetForegroundColour(m_colourData.GetColour());
            wxLogMessage("Colour: %s", m_colourData.GetColour().GetAsString(wxC2S_HTML_SYNTAX));
        } else {
            m_sample->SetForegroundColour(before);
        }
        m_sample->Refresh();
    });
    add(looks, "Font", [this] {
        wxFontData data;
        data.SetInitialFont(m_sample->GetFont());
        data.SetColour(m_sample->GetForegroundColour());
        data.EnableEffects(true);  // underline, strike-through, colour
        data.SetRange(6, 48);
        wxFontDialog dialog(this, data);
        if (dialog.ShowModal() == wxID_OK) {
            const wxFontData& chosen = dialog.GetFontData();
            m_sample->SetFont(chosen.GetChosenFont());
            if (chosen.GetColour().IsOk())
                m_sample->SetForegroundColour(chosen.GetColour());
            FitInside();
            wxLogMessage("Font: %s", chosen.GetChosenFont().GetNativeFontInfoUserDesc());
        }
    });
    add(looks, "Fixed-pitch fonts only", [this] {
        wxFontData data;
        data.RestrictSelection(wxFONTRESTRICT_FIXEDPITCH);
        wxFontDialog dialog(this, data);
        if (dialog.ShowModal() == wxID_OK)
            wxLogMessage("Font: %s", dialog.GetFontData().GetChosenFont().GetFaceName());
    });
    m_sample = new wxStaticText(Box(looks), wxID_ANY, "Sample text");
    looks->Add(m_sample, ui::Cell());

    // --- Find and replace --------------------------------------------------
    auto* find = AddSection("wxFindReplaceDialog: modeless, talks to the program with events",
                            wxVERTICAL, 1);
    auto* findButtons = new wxBoxSizer(wxHORIZONTAL);
    findButtons->Add(ui::ActionButton(Box(find), "Find...", [this] { ShowFindDialog(false); }),
                     wxSizerFlags().Border(wxRIGHT));
    findButtons->Add(ui::ActionButton(Box(find), "Replace...", [this] { ShowFindDialog(true); }));
    find->Add(findButtons, wxSizerFlags().Border());
    m_text = new wxTextCtrl(Box(find), wxID_ANY,
                            "The find dialog does not search anything itself: it sends "
                            "wxEVT_FIND, wxEVT_FIND_NEXT, wxEVT_FIND_REPLACE and "
                            "wxEVT_FIND_REPLACE_ALL events with the text and the options, and "
                            "the program does the searching.\n\n"
                            "Try to find the word \"find\" in this text, in both directions, "
                            "with and without matching the case, then replace it.",
                            wxDefaultPosition, FromDIP(wxSize(-1, 120)),
                            wxTE_MULTILINE | wxTE_RICH2 | wxTE_NOHIDESEL);
    find->Add(m_text, ui::Fill(1));
    m_findData.SetFindString("find");

    Bind(wxEVT_FIND, &CommonDialogsPage::OnFind, this);
    Bind(wxEVT_FIND_NEXT, &CommonDialogsPage::OnFind, this);
    Bind(wxEVT_FIND_REPLACE, &CommonDialogsPage::OnFind, this);
    Bind(wxEVT_FIND_REPLACE_ALL, &CommonDialogsPage::OnFind, this);
    Bind(wxEVT_FIND_CLOSE, [this](wxFindDialogEvent&) {
        m_findDialog->Destroy();
        m_findDialog = nullptr;
    });
}

void CommonDialogsPage::ShowFindDialog(bool replace)
{
    if (m_findDialog) {
        m_findDialog->Destroy();
        m_findDialog = nullptr;
    }
    // The dialog keeps a pointer to m_findData and updates it, so the last
    // search is remembered the next time.
    m_findDialog = new wxFindReplaceDialog(this, &m_findData,
                                           replace ? "Find and replace" : "Find",
                                           replace ? wxFR_REPLACEDIALOG : 0);
    m_findDialog->Show();
}

void CommonDialogsPage::OnFind(wxFindDialogEvent& event)
{
    const wxEventType type = event.GetEventType();
    const bool matchCase = (event.GetFlags() & wxFR_MATCHCASE) != 0;
    const bool down = (event.GetFlags() & wxFR_DOWN) != 0;
    wxString text = m_text->GetValue();
    wxString what = event.GetFindString();
    if (what.empty())
        return;

    if (type == wxEVT_FIND_REPLACE_ALL) {
        // wxString::Replace() is case sensitive, which is good enough here.
        const size_t count = text.Replace(what, event.GetReplaceString());
        m_text->SetValue(text);
        wxLogMessage("wxEVT_FIND_REPLACE_ALL: %zu replacement(s)", count);
        return;
    }

    long from = 0, to = 0;
    m_text->GetSelection(&from, &to);
    if (type == wxEVT_FIND_REPLACE && from != to) {
        const wxString selected = m_text->GetStringSelection();
        if (matchCase ? selected == what : selected.IsSameAs(what, false)) {
            m_text->Replace(from, to, event.GetReplaceString());
            text = m_text->GetValue();
            to = from + static_cast<long>(event.GetReplaceString().length());
        }
    }

    if (!matchCase) {
        text.MakeLower();
        what.MakeLower();
    }
    size_t position;
    if (down) {
        position = text.find(what, static_cast<size_t>(to));
    } else {
        position = from > 0 ? text.rfind(what, static_cast<size_t>(from - 1)) : wxString::npos;
        // rfind() finds matches starting at or before the given position.
        if (position != wxString::npos && position + what.length() > static_cast<size_t>(from))
            position = position > 0 ? text.rfind(what, position - 1) : wxString::npos;
    }

    if (position == wxString::npos) {
        wxLogMessage("\"%s\" was not found %s the cursor", event.GetFindString(),
                     down ? "after" : "before");
        wxBell();
        return;
    }
    m_text->SetSelection(static_cast<long>(position),
                         static_cast<long>(position + what.length()));
    m_text->ShowPosition(static_cast<long>(position));
    wxLogMessage("Found at position %zu", position);
}

WXSHOWCASE_PAGE(CommonDialogsPage, core::category::kDialogs, 30, "Common dialogs",
                "The dialogs provided by the platform: file dialogs (also with extra controls "
                "added by the program), directory, colour and font choosers, and the modeless "
                "find and replace dialog.",
                "wxFileDialog", "wxFileDialogCustomizeHook", "wxFileDialogCustomize",
                "wxDirDialog", "wxColourDialog", "wxColourData", "wxFontDialog", "wxFontData",
                "wxFindReplaceDialog", "wxFindReplaceData", "wxFindDialogEvent");

}  // namespace
