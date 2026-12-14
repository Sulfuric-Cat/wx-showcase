#include "wxshowcase/ui/demo_page.hpp"
#include "wxshowcase/ui/register_page.hpp"

#include <wx/artprov.h>
#include <wx/choice.h>
#include <wx/listctrl.h>
#include <wx/log.h>
#include <wx/settings.h>

#include <vector>

namespace {

using namespace wxshowcase;

struct City {
    const wchar_t* name;
    const char* country;
    double population;  // millions, metropolitan area
    int founded;        // negative: BC
};

const City kCities[] = {
    {L"Tokyo", "Japan", 37.2, 1457},         {L"Delhi", "India", 33.8, -50},
    {L"Shanghai", "China", 29.9, 751},       {L"S\u00e3o Paulo", "Brazil", 22.8, 1554},
    {L"Mexico City", "Mexico", 22.5, 1325},  {L"Cairo", "Egypt", 22.2, 969},
    {L"Mumbai", "India", 21.7, 1507},        {L"Beijing", "China", 22.2, -1045},
    {L"Dhaka", "Bangladesh", 23.9, 1608},    {L"Osaka", "Japan", 19.0, 645},
    {L"New York", "United States", 18.9, 1624}, {L"Karachi", "Pakistan", 17.6, 1729},
    {L"Buenos Aires", "Argentina", 15.6, 1536}, {L"Istanbul", "T\xc3\xbcrkiye", 16.0, -660},
    {L"Lagos", "Nigeria", 16.5, 1472},       {L"Paris", "France", 11.3, -250},
};

// Comparison callback for wxListCtrl::SortItems(): the item data of each row
// is its index in kCities and "data" encodes the column and the direction.
int wxCALLBACK CompareCities(wxIntPtr item1, wxIntPtr item2, wxIntPtr data)
{
    const City& a = kCities[item1];
    const City& b = kCities[item2];
    const int column = static_cast<int>(data) / 2;
    int result = 0;
    switch (column) {
        case 0: result = wxString(a.name).CmpNoCase(b.name); break;
        case 1: result = wxString::FromUTF8(a.country).CmpNoCase(wxString::FromUTF8(b.country)); break;
        case 2: result = a.population < b.population ? -1 : a.population > b.population; break;
        default: result = a.founded < b.founded ? -1 : a.founded > b.founded; break;
    }
    return data % 2 ? -result : result;
}

// A virtual list control: it only knows how many items there are and asks
// for the text of the few that are visible, so a million rows cost nothing.
class VirtualList : public wxListCtrl {
public:
    explicit VirtualList(wxWindow* parent)
        : wxListCtrl(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize,
                     wxLC_REPORT | wxLC_VIRTUAL | wxLC_HRULES | wxLC_VRULES)
    {
        AppendColumn("n", wxLIST_FORMAT_RIGHT, FromDIP(90));
        AppendColumn("n squared", wxLIST_FORMAT_RIGHT, FromDIP(150));
        AppendColumn("Hexadecimal", wxLIST_FORMAT_RIGHT, FromDIP(110));
        AppendColumn("Divisible by", wxLIST_FORMAT_LEFT, FromDIP(120));
        m_highlight.SetBackgroundColour(wxSystemSettings::SelectLightDark(
            wxColour(255, 243, 205), wxColour(90, 70, 20)));
        SetItemCount(1000000);
        // Striped rows are a feature of virtual list controls.
        EnableAlternateRowColours();
    }

protected:
    wxString OnGetItemText(long item, long column) const override
    {
        const long long n = item + 1;
        switch (column) {
            case 0: return wxString::Format("%lld", n);
            case 1: return wxString::Format("%lld", n * n);
            case 2: return wxString::Format("0x%llX", n);
            default: {
                wxString divisors;
                for (const int d : {2, 3, 5, 7}) {
                    if (n % d == 0)
                        divisors += wxString::Format(divisors.empty() ? "%d" : ", %d", d);
                }
                return divisors;
            }
        }
    }

    wxItemAttr* OnGetItemAttr(long item) const override
    {
        // Every 10th row is highlighted.
        return (item + 1) % 10 == 0 ? &m_highlight : nullptr;
    }

private:
    mutable wxItemAttr m_highlight;
};

class ListCtrlPage : public wxPanel {
public:
    explicit ListCtrlPage(wxWindow* parent);

private:
    void FillCities();

    wxListView* m_cities = nullptr;
};

ListCtrlPage::ListCtrlPage(wxWindow* parent) : wxPanel(parent)
{
    auto* sizer = new wxBoxSizer(wxVERTICAL);

    // --- Report view with sorting and check boxes --------------------------
    auto* top = new wxStaticBoxSizer(wxVERTICAL, this, "wxListView: click a column to sort");
    auto* bar = new wxBoxSizer(wxHORIZONTAL);
    auto* mode = new wxChoice(top->GetStaticBox(), wxID_ANY);
    for (const char* name : {"wxLC_REPORT", "wxLC_LIST", "wxLC_ICON", "wxLC_SMALL_ICON"})
        mode->Append(name);
    mode->SetSelection(0);
    bar->Add(ui::Label(top->GetStaticBox(), "View:"), wxSizerFlags().CentreVertical());
    bar->Add(mode, wxSizerFlags().Border(wxLEFT));
    top->Add(bar, wxSizerFlags().Border());

    m_cities = new wxListView(top->GetStaticBox(), wxID_ANY, wxDefaultPosition, wxDefaultSize,
                              wxLC_REPORT | wxLC_EDIT_LABELS);
    // ("small" is a macro in the Windows headers: avoid it as a name.)
    wxVector<wxBitmapBundle> smallImages, normalImages;
    smallImages.push_back(wxArtProvider::GetBitmapBundle(wxART_GO_HOME, wxART_LIST));
    normalImages.push_back(wxArtProvider::GetBitmapBundle(wxART_GO_HOME, wxART_OTHER, wxSize(32, 32)));
    m_cities->SetSmallImages(smallImages);
    m_cities->SetNormalImages(normalImages);
    FillCities();
    top->Add(m_cities, ui::Fill(1));
    sizer->Add(top, ui::Fill(1));

    mode->Bind(wxEVT_CHOICE, [this](wxCommandEvent& event) {
        static const long styles[] = {wxLC_REPORT, wxLC_LIST, wxLC_ICON, wxLC_SMALL_ICON};
        // The view can be changed without recreating the control.
        m_cities->SetSingleStyle(styles[event.GetSelection()]);
        if (event.GetSelection() == 0)
            m_cities->EnableCheckBoxes();
    });
    m_cities->Bind(wxEVT_LIST_COL_CLICK, [this](wxListEvent& event) {
        const int column = event.GetColumn();
        if (column < 0)
            return;
        // Flips the direction if the column is already the sort column.
        const bool ascending = m_cities->GetUpdatedAscendingSortIndicator(column);
        m_cities->SortItems(CompareCities, column * 2 + (ascending ? 0 : 1));
        m_cities->ShowSortIndicator(column, ascending);
    });
    m_cities->Bind(wxEVT_LIST_ITEM_SELECTED, [](wxListEvent& event) {
        wxLogMessage("wxEVT_LIST_ITEM_SELECTED: row %ld, \"%s\"", event.GetIndex(),
                     event.GetText());
    });
    m_cities->Bind(wxEVT_LIST_ITEM_ACTIVATED, [](wxListEvent& event) {
        wxLogMessage("wxEVT_LIST_ITEM_ACTIVATED: \"%s\"", event.GetText());
    });
    m_cities->Bind(wxEVT_LIST_ITEM_CHECKED, [this](wxListEvent& event) {
        wxLogMessage("wxEVT_LIST_ITEM_CHECKED: \"%s\"", m_cities->GetItemText(event.GetIndex()));
    });
    m_cities->Bind(wxEVT_LIST_END_LABEL_EDIT, [](wxListEvent& event) {
        if (!event.IsEditCancelled())
            wxLogMessage("wxEVT_LIST_END_LABEL_EDIT: renamed to \"%s\"", event.GetLabel());
    });

    // --- Virtual list ------------------------------------------------------
    auto* bottom = new wxStaticBoxSizer(wxVERTICAL, this,
                                        "wxLC_VIRTUAL: one million rows computed on demand");
    bottom->Add(new VirtualList(bottom->GetStaticBox()), ui::Fill(1));
    sizer->Add(bottom, ui::Fill(1));

    SetSizer(sizer);
}

void ListCtrlPage::FillCities()
{
    m_cities->AppendColumn("City", wxLIST_FORMAT_LEFT, FromDIP(170));
    m_cities->AppendColumn("Country", wxLIST_FORMAT_LEFT, FromDIP(150));
    m_cities->AppendColumn("Population (millions)", wxLIST_FORMAT_RIGHT, FromDIP(160));
    m_cities->AppendColumn("Founded", wxLIST_FORMAT_RIGHT, FromDIP(100));
    m_cities->EnableCheckBoxes();

    for (long i = 0; i < static_cast<long>(WXSIZEOF(kCities)); ++i) {
        const City& city = kCities[i];
        const long row = m_cities->InsertItem(i, city.name, 0);
        m_cities->SetItem(row, 1, wxString::FromUTF8(city.country));
        m_cities->SetItem(row, 2, wxString::Format("%.1f", city.population));
        m_cities->SetItem(row, 3, city.founded < 0 ? wxString::Format("%d BC", -city.founded)
                                                   : wxString::Format("%d", city.founded));
        m_cities->SetItemData(row, i);
        if (city.population > 25)
            m_cities->SetItemFont(row, m_cities->GetFont().Bold());
    }
    m_cities->CheckItem(0, true);
}

WXSHOWCASE_PAGE(ListCtrlPage, core::category::kData, 10, "wxListCtrl",
                "The list control in its report, list and icon views, with sortable columns, "
                "check boxes and label editing, and a virtual list of a million rows.",
                "wxListCtrl", "wxListView", "wxListEvent", "wxItemAttr");

}  // namespace
