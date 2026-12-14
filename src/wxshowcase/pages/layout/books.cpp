#include "wxshowcase/ui/demo_page.hpp"
#include "wxshowcase/ui/register_page.hpp"

#include <wx/artprov.h>
#include <wx/button.h>
#include <wx/choicebk.h>
#include <wx/listbook.h>
#include <wx/log.h>
#include <wx/notebook.h>
#include <wx/simplebook.h>
#include <wx/toolbook.h>
#include <wx/treebook.h>

namespace {

using namespace wxshowcase;

wxWindow* NewBookPage(wxWindow* book, const wxString& text)
{
    auto* page = new wxPanel(book);
    auto* sizer = new wxBoxSizer(wxVERTICAL);
    sizer->AddStretchSpacer();
    sizer->Add(new wxStaticText(page, wxID_ANY, text), wxSizerFlags().Centre().Border());
    sizer->AddStretchSpacer();
    page->SetSizer(sizer);
    return page;
}

wxBookCtrlBase::Images BookImages()
{
    wxBookCtrlBase::Images images;
    for (const char* id : {wxART_NORMAL_FILE, wxART_FOLDER, wxART_HELP_BOOK})
        images.push_back(wxArtProvider::GetBitmapBundle(id, wxART_OTHER, wxSize(24, 24)));
    return images;
}

// All book controls share the wxBookCtrlBase interface, so they can be
// filled by the same code.
void Fill(wxBookCtrlBase* book, const wxString& kind)
{
    book->SetImages(BookImages());
    const char* const titles[] = {"Document", "Folder", "Help"};
    for (int i = 0; i < 3; ++i) {
        book->AddPage(NewBookPage(book, wxString::Format("%s page \"%s\"", kind, titles[i])),
                      titles[i], i == 0, i);
    }
}

class BooksPage : public wxPanel {
public:
    explicit BooksPage(wxWindow* parent);

private:
    wxStaticBoxSizer* NewCell(const wxString& title)
    {
        auto* cell = new wxStaticBoxSizer(wxVERTICAL, this, title);
        m_grid->Add(cell, wxSizerFlags(1).Expand().Border());
        return cell;
    }

    wxGridSizer* m_grid;
};

BooksPage::BooksPage(wxWindow* parent) : wxPanel(parent), m_grid(new wxGridSizer(3, 0, 0))
{
    auto* cell = NewCell("wxNotebook");
    auto* notebook = new wxNotebook(cell->GetStaticBox(), wxID_ANY);
    Fill(notebook, "wxNotebook");
    cell->Add(notebook, ui::Fill(1));

    cell = NewCell("wxNotebook with wxNB_BOTTOM");
    auto* bottom = new wxNotebook(cell->GetStaticBox(), wxID_ANY, wxDefaultPosition, wxDefaultSize,
                                  wxNB_BOTTOM);
    Fill(bottom, "wxNotebook");
    cell->Add(bottom, ui::Fill(1));

    cell = NewCell("wxListbook");
    auto* listbook = new wxListbook(cell->GetStaticBox(), wxID_ANY, wxDefaultPosition,
                                    wxDefaultSize, wxLB_LEFT);
    Fill(listbook, "wxListbook");
    cell->Add(listbook, ui::Fill(1));

    cell = NewCell("wxChoicebook");
    auto* choicebook = new wxChoicebook(cell->GetStaticBox(), wxID_ANY);
    Fill(choicebook, "wxChoicebook");
    cell->Add(choicebook, ui::Fill(1));

    cell = NewCell("wxTreebook");
    auto* treebook = new wxTreebook(cell->GetStaticBox(), wxID_ANY);
    treebook->AddPage(NewBookPage(treebook, "General settings"), "General");
    treebook->AddPage(NewBookPage(treebook, "Editor settings"), "Editor");
    // Sub-pages are children of the last top-level page.
    treebook->AddSubPage(NewBookPage(treebook, "Fonts and colours"), "Fonts");
    treebook->AddSubPage(NewBookPage(treebook, "Indentation"), "Indentation");
    treebook->AddPage(NewBookPage(treebook, "Network settings"), "Network");
    treebook->ExpandNode(1);
    cell->Add(treebook, ui::Fill(1));

    cell = NewCell("wxToolbook");
    auto* toolbook = new wxToolbook(cell->GetStaticBox(), wxID_ANY);
    Fill(toolbook, "wxToolbook");
    cell->Add(toolbook, ui::Fill(1));

    // wxSimplebook has no control for changing pages: the program does it.
    cell = NewCell("wxSimplebook");
    auto* simplebook = new wxSimplebook(cell->GetStaticBox(), wxID_ANY);
    for (int i = 1; i <= 4; ++i) {
        simplebook->AddPage(
            NewBookPage(simplebook, wxString::Format("Step %d of 4 (no tabs at all)", i)),
            wxString::Format("Step %d", i));
    }
    // Pages can slide or fade in where the platform supports it.
    simplebook->SetEffects(wxSHOW_EFFECT_SLIDE_TO_LEFT, wxSHOW_EFFECT_SLIDE_TO_RIGHT);
    auto* back = new wxButton(cell->GetStaticBox(), wxID_BACKWARD);
    auto* next = new wxButton(cell->GetStaticBox(), wxID_FORWARD);
    back->Bind(wxEVT_BUTTON, [simplebook](wxCommandEvent&) { simplebook->AdvanceSelection(false); });
    next->Bind(wxEVT_BUTTON, [simplebook](wxCommandEvent&) { simplebook->AdvanceSelection(true); });
    auto* buttons = new wxBoxSizer(wxHORIZONTAL);
    buttons->Add(back);
    buttons->AddStretchSpacer();
    buttons->Add(next);
    cell->Add(simplebook, ui::Fill(1));
    cell->Add(buttons, wxSizerFlags().Expand().Border(wxLEFT | wxRIGHT | wxBOTTOM));

    cell = NewCell("About the book controls");
    cell->Add(ui::Note(cell->GetStaticBox(),
                       "All of them derive from wxBookCtrlBase:\n"
                       "AddPage(), InsertPage(), DeletePage(),\n"
                       "SetSelection(), SetPageText(), SetPageImage()...\n\n"
                       "wxAuiNotebook, with closable, draggable and\n"
                       "pinnable tabs, is on the wxAUI page."),
              ui::Fill(1));

    SetSizer(m_grid);

    Bind(wxEVT_NOTEBOOK_PAGE_CHANGING, [](wxBookCtrlEvent& event) {
        // Calling event.Veto() here would keep the old page selected.
        event.Skip();
    });
    const auto log = [](wxBookCtrlEvent& event) {
        const auto* book = wxStaticCast(event.GetEventObject(), wxBookCtrlBase);
        wxLogMessage("%s: page changed from %d to %d (\"%s\")",
                     book->GetClassInfo()->GetClassName(), event.GetOldSelection(),
                     event.GetSelection(),
                     book->GetPageText(static_cast<size_t>(event.GetSelection())));
        event.Skip();
    };
    Bind(wxEVT_NOTEBOOK_PAGE_CHANGED, log);
    Bind(wxEVT_LISTBOOK_PAGE_CHANGED, log);
    Bind(wxEVT_CHOICEBOOK_PAGE_CHANGED, log);
    Bind(wxEVT_TREEBOOK_PAGE_CHANGED, log);
    Bind(wxEVT_TOOLBOOK_PAGE_CHANGED, log);
}

WXSHOWCASE_PAGE(BooksPage, core::category::kLayout, 20, "Book controls",
                "Controls showing one page at a time, which differ in how the page is chosen: "
                "tabs, a list, a drop-down, a tree, a toolbar or nothing at all.",
                "wxNotebook", "wxListbook", "wxChoicebook", "wxTreebook", "wxToolbook",
                "wxSimplebook", "wxBookCtrlBase", "wxBookCtrlEvent");

}  // namespace
