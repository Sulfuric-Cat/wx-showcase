#include "wxshowcase/ui/demo_page.hpp"
#include "wxshowcase/ui/register_page.hpp"

#include <wx/addremovectrl.h>
#include <wx/artprov.h>
#include <wx/bmpcbox.h>
#include <wx/checklst.h>
#include <wx/choice.h>
#include <wx/combo.h>
#include <wx/combobox.h>
#include <wx/dc.h>
#include <wx/editlbox.h>
#include <wx/listbox.h>
#include <wx/listctrl.h>
#include <wx/log.h>
#include <wx/odcombo.h>
#include <wx/rearrangectrl.h>
#include <wx/textdlg.h>

namespace {

using namespace wxshowcase;

wxArrayString Planets()
{
    wxArrayString planets;
    for (const char* name :
         {"Mercury", "Venus", "Earth", "Mars", "Jupiter", "Saturn", "Uranus", "Neptune"})
        planets.push_back(name);
    return planets;
}

// wxOwnerDrawnComboBox: the program draws the items itself, here as samples
// of the pen styles.
class PenStyleComboBox : public wxOwnerDrawnComboBox {
public:
    explicit PenStyleComboBox(wxWindow* parent)
    {
        Create(parent, wxID_ANY, wxString(), wxDefaultPosition, wxDefaultSize, 0, nullptr,
               wxCB_READONLY);
        for (const char* name : {"Solid", "Dot", "Long dash", "Short dash", "Dot dash"})
            Append(name);
        SetSelection(0);
    }

protected:
    void OnDrawItem(wxDC& dc, const wxRect& rect, int item, int flags) const override
    {
        if (item == wxNOT_FOUND)
            return;
        static const wxPenStyle styles[] = {wxPENSTYLE_SOLID, wxPENSTYLE_DOT, wxPENSTYLE_LONG_DASH,
                                            wxPENSTYLE_SHORT_DASH, wxPENSTYLE_DOT_DASH};
        const wxColour colour = dc.GetTextForeground();
        dc.SetPen(wxPen(colour, FromDIP(2), styles[item]));
        const int y = rect.y + rect.height / 2;
        if (flags & wxODCB_PAINTING_CONTROL) {
            // The item shown in the control itself: only the line.
            dc.DrawLine(rect.x + FromDIP(4), y, rect.GetRight() - FromDIP(4), y);
        } else {
            dc.DrawText(GetString(item), rect.x + FromDIP(4),
                        rect.y + (rect.height - dc.GetCharHeight()) / 2);
            dc.DrawLine(rect.x + rect.width / 2, y, rect.GetRight() - FromDIP(4), y);
        }
    }

    wxCoord OnMeasureItem(size_t) const override { return FromDIP(26); }
    wxCoord OnMeasureItemWidth(size_t) const override { return FromDIP(200); }
};

// wxComboCtrl: any window can be the popup, here a multi-column list.
class ListViewPopup : public wxListView, public wxComboPopup {
public:
    bool Create(wxWindow* parent) override
    {
        if (!wxListView::Create(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize,
                                wxLC_REPORT | wxLC_SINGLE_SEL | wxBORDER_NONE))
            return false;
        AppendColumn("Element", wxLIST_FORMAT_LEFT, FromDIP(110));
        AppendColumn("Symbol", wxLIST_FORMAT_LEFT, FromDIP(70));
        AppendColumn("Number", wxLIST_FORMAT_RIGHT, FromDIP(70));
        static const char* const elements[][2] = {{"Hydrogen", "H"}, {"Helium", "He"},
                                                  {"Lithium", "Li"}, {"Beryllium", "Be"},
                                                  {"Boron", "B"},    {"Carbon", "C"},
                                                  {"Nitrogen", "N"}, {"Oxygen", "O"}};
        for (long i = 0; i < static_cast<long>(WXSIZEOF(elements)); ++i) {
            InsertItem(i, elements[i][0]);
            SetItem(i, 1, elements[i][1]);
            SetItem(i, 2, wxString::Format("%ld", i + 1));
        }
        Bind(wxEVT_LIST_ITEM_ACTIVATED, [this](wxListEvent&) { Dismiss(); });
        Bind(wxEVT_LEFT_UP, [this](wxMouseEvent& event) {
            event.Skip();
            if (GetFirstSelected() != wxNOT_FOUND)
                Dismiss();
        });
        return true;
    }

    wxWindow* GetControl() override { return this; }

    wxString GetStringValue() const override
    {
        const long item = GetFirstSelected();
        return item == wxNOT_FOUND ? wxString() : GetItemText(item);
    }

    void SetStringValue(const wxString& value) override
    {
        const long item = wxListView::FindItem(-1, value);
        if (item != wxNOT_FOUND)
            Select(item);
    }

    wxSize GetAdjustedSize(int minWidth, int, int maxHeight) override
    {
        return wxSize(wxMax(minWidth, FromDIP(270)), wxMin(maxHeight, FromDIP(220)));
    }
};

// wxAddRemoveCtrl only provides the "+" and "-" buttons in the platform
// style; this adaptor tells it how to add and remove items of a list box.
class ListBoxAdaptor : public wxAddRemoveAdaptor {
public:
    explicit ListBoxAdaptor(wxListBox* list) : m_list(list) {}

    wxWindow* GetItemsCtrl() const override { return m_list; }
    bool CanAdd() const override { return m_list->GetCount() < 8; }
    bool CanRemove() const override { return m_list->GetSelection() != wxNOT_FOUND; }

    void OnAdd() override
    {
        const wxString name = wxGetTextFromUser("Name of the new item:", "wxAddRemoveCtrl",
                                                wxString(), m_list);
        if (!name.empty())
            m_list->SetSelection(m_list->Append(name));
    }

    void OnRemove() override
    {
        const unsigned item = static_cast<unsigned>(m_list->GetSelection());
        m_list->Delete(item);
        if (!m_list->IsEmpty())
            m_list->SetSelection(wxMin(item, m_list->GetCount() - 1));
    }

private:
    wxListBox* m_list;
};

class ChoicesPage : public ui::DemoPage {
public:
    explicit ChoicesPage(wxWindow* parent);
};

ChoicesPage::ChoicesPage(wxWindow* parent) : DemoPage(parent)
{
    const wxArrayString planets = Planets();
    const wxSize listSize = FromDIP(wxSize(150, 130));

    // --- Drop-down controls ------------------------------------------------
    auto* drops = AddSection("Drop-down lists");
    auto* grid = new wxFlexGridSizer(4, FromDIP(wxSize(8, 6)));
    grid->AddGrowableCol(1, 1);
    grid->AddGrowableCol(3, 1);
    drops->Add(grid, ui::Fill());
    const auto addRow = [&](const wxString& label, wxWindow* control) {
        grid->Add(ui::Label(Box(drops), label), wxSizerFlags().CentreVertical());
        grid->Add(control, wxSizerFlags().Expand());
    };

    auto* choice = new wxChoice(Box(drops), wxID_ANY, wxDefaultPosition, wxDefaultSize, planets);
    choice->SetSelection(2);
    addRow("wxChoice:", choice);

    addRow("wxComboBox:", new wxComboBox(Box(drops), wxID_ANY, "Editable", wxDefaultPosition,
                                         wxDefaultSize, planets, wxTE_PROCESS_ENTER));
    addRow("wxCB_READONLY | wxCB_SORT:",
           new wxComboBox(Box(drops), wxID_ANY, "Earth", wxDefaultPosition, wxDefaultSize, planets,
                          wxCB_READONLY | wxCB_SORT));

    auto* bitmaps = new wxBitmapComboBox(Box(drops), wxID_ANY, wxString(), wxDefaultPosition,
                                         wxDefaultSize, 0, nullptr, wxCB_READONLY);
    const std::pair<const char*, wxArtID> entries[] = {{"Information", wxART_INFORMATION},
                                                       {"Question", wxART_QUESTION},
                                                       {"Warning", wxART_WARNING},
                                                       {"Error", wxART_ERROR}};
    for (const auto& [text, art] : entries)
        bitmaps->Append(text, wxArtProvider::GetBitmapBundle(art, wxART_MENU));
    bitmaps->SetSelection(0);
    addRow("wxBitmapComboBox:", bitmaps);

    addRow("wxOwnerDrawnComboBox:", new PenStyleComboBox(Box(drops)));

    auto* combo = new wxComboCtrl(Box(drops), wxID_ANY, wxString(), wxDefaultPosition,
                                  wxDefaultSize, wxCB_READONLY);
    combo->SetPopupControl(new ListViewPopup);  // owned by the combo control
    combo->SetValue("Carbon");
    addRow("wxComboCtrl with a list view:", combo);

    // --- List boxes --------------------------------------------------------
    auto* lists = AddSection("List boxes", wxHORIZONTAL);
    const auto addColumn = [&](const wxString& label, wxWindow* control, int proportion = 0) {
        auto* column = new wxBoxSizer(wxVERTICAL);
        column->Add(ui::Label(Box(lists), label), wxSizerFlags().Border(wxBOTTOM, FromDIP(4)));
        column->Add(control, wxSizerFlags(1).Expand());
        lists->Add(column, ui::Fill(proportion));
    };

    addColumn("wxListBox", new wxListBox(Box(lists), wxID_ANY, wxDefaultPosition, listSize,
                                         planets));
    addColumn("wxLB_EXTENDED | wxLB_SORT",
              new wxListBox(Box(lists), wxID_ANY, wxDefaultPosition, listSize, planets,
                            wxLB_EXTENDED | wxLB_SORT));

    auto* checks = new wxCheckListBox(Box(lists), wxID_ANY, wxDefaultPosition, listSize, planets);
    checks->Check(2);
    checks->Check(3);
    addColumn("wxCheckListBox", checks);

    // Items of wxRearrangeCtrl are both checked/unchecked and reordered.
    // "order" lists item indices; ~n stands for the unchecked item n.
    wxArrayInt order;
    for (int n = 0; n < 5; ++n)
        order.push_back(n < 3 ? n : ~n);
    wxArrayString columns;
    for (const char* name : {"Name", "Size", "Type", "Modified", "Owner"})
        columns.push_back(name);
    addColumn("wxRearrangeCtrl", new wxRearrangeCtrl(Box(lists), wxID_ANY, wxDefaultPosition,
                                                     FromDIP(wxSize(240, 130)), order, columns),
              1);

    // --- Editable lists ----------------------------------------------------
    auto* edits = AddSection("Lists that the user edits", wxHORIZONTAL);
    auto* editable = new wxEditableListBox(Box(edits), wxID_ANY, "wxEditableListBox",
                                           wxDefaultPosition, FromDIP(wxSize(280, 170)));
    wxArrayString paths;
    paths.push_back("/usr/include");
    paths.push_back("/usr/local/include");
    editable->SetStrings(paths);
    edits->Add(editable, ui::Fill(1));

    auto* addRemove = new wxAddRemoveCtrl(Box(edits));
    auto* items = new wxListBox(addRemove, wxID_ANY, wxDefaultPosition, FromDIP(wxSize(200, 130)));
    items->Append("wxAddRemoveCtrl");
    items->Append("adds + and - buttons");
    items->Append("to any control");
    addRemove->SetAdaptor(new ListBoxAdaptor(items));
    addRemove->SetButtonsToolTips("Add an item (8 at most)", "Remove the selected item");
    edits->Add(addRemove, ui::Fill(1));

    Bind(wxEVT_CHOICE, [](wxCommandEvent& event) {
        wxLogMessage("wxEVT_CHOICE: item %d, \"%s\"", event.GetSelection(), event.GetString());
    });
    Bind(wxEVT_COMBOBOX, [](wxCommandEvent& event) {
        wxLogMessage("wxEVT_COMBOBOX: item %d, \"%s\"", event.GetSelection(), event.GetString());
    });
    Bind(wxEVT_LISTBOX, [](wxCommandEvent& event) {
        wxLogMessage("wxEVT_LISTBOX: item %d, \"%s\"", event.GetSelection(), event.GetString());
    });
    Bind(wxEVT_LISTBOX_DCLICK, [](wxCommandEvent& event) {
        wxLogMessage("wxEVT_LISTBOX_DCLICK: \"%s\"", event.GetString());
    });
    Bind(wxEVT_CHECKLISTBOX, [checks](wxCommandEvent& event) {
        wxLogMessage("wxEVT_CHECKLISTBOX: \"%s\" is now %s", event.GetString(),
                     checks->IsChecked(static_cast<unsigned>(event.GetInt())) ? "checked"
                                                                               : "unchecked");
    });
}

WXSHOWCASE_PAGE(ChoicesPage, core::category::kControls, 30, "Choices and lists",
                "Controls for choosing among items: drop-downs including owner-drawn ones and a "
                "combo with a custom popup, list boxes, and lists the user rearranges or edits.",
                "wxChoice", "wxComboBox", "wxBitmapComboBox", "wxOwnerDrawnComboBox",
                "wxComboCtrl", "wxComboPopup", "wxListBox", "wxCheckListBox", "wxRearrangeCtrl",
                "wxEditableListBox", "wxAddRemoveCtrl");

}  // namespace
