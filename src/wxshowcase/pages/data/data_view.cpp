#include "wxshowcase/ui/demo_page.hpp"
#include "wxshowcase/ui/register_page.hpp"

#include <wx/artprov.h>
#include <wx/dataview.h>
#include <wx/dc.h>
#include <wx/log.h>

#include <cmath>
#include <memory>
#include <vector>

namespace {

using namespace wxshowcase;

// --- The data: a small music library ---------------------------------------

struct Node {
    Node* parent = nullptr;
    std::vector<std::unique_ptr<Node>> children;
    wxString title;
    long year = 0;
    long rating = 0;    // 0..5
    long played = 0;    // percent
    bool favourite = false;

    Node* Add(const wxString& childTitle, long childYear = 0, long childRating = 0,
              long childPlayed = 0, bool childFavourite = false)
    {
        auto child = std::make_unique<Node>();
        child->parent = this;
        child->title = childTitle;
        child->year = childYear;
        child->rating = childRating;
        child->played = childPlayed;
        child->favourite = childFavourite;
        children.push_back(std::move(child));
        return children.back().get();
    }
};

enum Column { Col_Title, Col_Year, Col_Rating, Col_Played, Col_Favourite };

// --- The model: tells wxDataViewCtrl about the structure and the values ----

class LibraryModel : public wxDataViewModel {
public:
    LibraryModel()
    {
        Node* artist = m_root.Add("Miles Davis");
        Node* album = artist->Add("Kind of Blue", 1959);
        album->Add("So What", 1959, 5, 100, true);
        album->Add("Freddie Freeloader", 1959, 4, 80);
        album->Add("Blue in Green", 1959, 5, 35, true);
        album = artist->Add("Bitches Brew", 1970);
        album->Add("Pharaoh's Dance", 1970, 3, 10);
        album->Add("Spanish Key", 1970, 4, 60);

        artist = m_root.Add("Nina Simone");
        album = artist->Add("I Put a Spell on You", 1965);
        album->Add("Feeling Good", 1965, 5, 100, true);
        album->Add("Ne me quitte pas", 1965, 4, 45);

        artist = m_root.Add("Kraftwerk");
        album = artist->Add("Computer World", 1981);
        album->Add("Numbers", 1981, 4, 70);
        album->Add("Computer Love", 1981, 5, 90, true);
        album->Add("Pocket Calculator", 1981, 3, 0);
    }

    static Node* ToNode(const wxDataViewItem& item) { return static_cast<Node*>(item.GetID()); }

    // The tree structure.
    wxDataViewItem GetParent(const wxDataViewItem& item) const override
    {
        const Node* node = ToNode(item);
        // Children of the invisible root have the invalid item as parent.
        return !node || node->parent == &m_root ? wxDataViewItem() : wxDataViewItem(node->parent);
    }

    bool IsContainer(const wxDataViewItem& item) const override
    {
        const Node* node = ToNode(item);
        return !node || !node->children.empty();
    }

    // Artists and albums show values in the other columns too.
    bool HasContainerColumns(const wxDataViewItem&) const override { return true; }

    unsigned int GetChildren(const wxDataViewItem& item,
                             wxDataViewItemArray& children) const override
    {
        const Node* node = item.IsOk() ? ToNode(item) : &m_root;
        for (const auto& child : node->children)
            children.push_back(wxDataViewItem(child.get()));
        return static_cast<unsigned int>(children.size());
    }

    // The values.
    void GetValue(wxVariant& value, const wxDataViewItem& item, unsigned int column) const override
    {
        const Node* node = ToNode(item);
        const bool isTrack = node->children.empty();
        switch (column) {
            case Col_Title: {
                const char* art = isTrack              ? wxART_NORMAL_FILE
                                  : node->parent == &m_root ? wxART_FOLDER
                                                            : wxART_CDROM;
                value << wxDataViewIconText(node->title,
                                            wxArtProvider::GetBitmapBundle(art, wxART_LIST));
                break;
            }
            case Col_Year:
                value = node->year;
                break;
            case Col_Rating:
                value = isTrack ? node->rating : Average(node, &Node::rating);
                break;
            case Col_Played:
                value = isTrack ? node->played : Average(node, &Node::played);
                break;
            case Col_Favourite:
                value = node->favourite;
                break;
        }
    }

    bool HasValue(const wxDataViewItem& item, unsigned int column) const override
    {
        const Node* node = ToNode(item);
        if (column == Col_Year)
            return node->year != 0;
        if (column == Col_Favourite)
            return node->children.empty();
        return true;
    }

    bool SetValue(const wxVariant& value, const wxDataViewItem& item, unsigned int column) override
    {
        Node* node = ToNode(item);
        switch (column) {
            case Col_Title: {
                wxDataViewIconText iconText;
                iconText << value;
                node->title = iconText.GetText();
                return true;
            }
            case Col_Year:
                node->year = value.GetLong();
                return true;
            case Col_Rating:
                node->rating = value.GetLong();
                NotifyParents(node);
                return true;
            case Col_Favourite:
                node->favourite = value.GetBool();
                return true;
            default:
                return false;
        }
    }

    // Only tracks can be rated.
    bool IsEnabled(const wxDataViewItem& item, unsigned int column) const override
    {
        return column != Col_Rating || ToNode(item)->children.empty();
    }

    // Presentation that depends on the item rather than on the column.
    bool GetAttr(const wxDataViewItem& item, unsigned int column,
                 wxDataViewItemAttr& attr) const override
    {
        const Node* node = ToNode(item);
        if (column == Col_Title && node->parent == &m_root) {
            attr.SetBold(true);
            return true;
        }
        if (column == Col_Title && node->favourite) {
            attr.SetItalic(true);
            return true;
        }
        return false;
    }

private:
    static long Average(const Node* node, long Node::*field)
    {
        long sum = 0, count = 0;
        Sum(node, field, sum, count);
        return count ? static_cast<long>(std::lround(static_cast<double>(sum) / count)) : 0;
    }

    static void Sum(const Node* node, long Node::*field, long& sum, long& count)
    {
        if (node->children.empty()) {
            sum += node->*field;
            ++count;
        }
        for (const auto& child : node->children)
            Sum(child.get(), field, sum, count);
    }

    // The averages shown for the album and the artist depend on the tracks.
    void NotifyParents(Node* node)
    {
        for (Node* parent = node->parent; parent && parent != &m_root; parent = parent->parent)
            ValueChanged(wxDataViewItem(parent), Col_Rating);
    }

    Node m_root;
};

// --- A custom renderer: the rating as five stars, changed by clicking ------

class StarRenderer : public wxDataViewCustomRenderer {
public:
    StarRenderer() : wxDataViewCustomRenderer("long", wxDATAVIEW_CELL_ACTIVATABLE) {}

    bool SetValue(const wxVariant& value) override
    {
        m_rating = value.GetLong();
        return true;
    }
    bool GetValue(wxVariant&) const override { return false; }

    wxSize GetSize() const override { return GetView()->FromDIP(wxSize(5 * kStar + 4, kStar)); }

    bool Render(wxRect cell, wxDC* dc, int state) override
    {
        const int star = GetView()->FromDIP(kStar);
        const wxColour on = state & wxDATAVIEW_CELL_INSENSITIVE ? wxColour(160, 160, 160)
                                                                : wxColour(243, 156, 18);
        dc->SetPen(wxPen(on));
        for (int i = 0; i < 5; ++i) {
            dc->SetBrush(i < m_rating ? wxBrush(on) : *wxTRANSPARENT_BRUSH);
            wxPoint points[10];
            const double cx = cell.x + star * (i + 0.5);
            const double cy = cell.y + cell.height / 2.0;
            for (int p = 0; p < 10; ++p) {
                const double radius = (p % 2 ? 0.2 : 0.45) * star;
                const double angle = -3.14159265358979 / 2 + p * 3.14159265358979 / 5;
                points[p] = wxPoint(static_cast<int>(cx + radius * std::cos(angle)),
                                    static_cast<int>(cy + radius * std::sin(angle)));
            }
            dc->DrawPolygon(10, points);
        }
        return true;
    }

    // Called for a click (mouseEvent is set) or when the cell is activated
    // from the keyboard (it is null).
    bool ActivateCell(const wxRect&, wxDataViewModel* model, const wxDataViewItem& item,
                      unsigned int column, const wxMouseEvent* mouseEvent) override
    {
        long rating = m_rating % 5 + 1;
        if (mouseEvent)
            rating = wxMin(5, mouseEvent->GetX() / GetView()->FromDIP(kStar) + 1);
        return model->ChangeValue(wxVariant(rating), item, column);
    }

private:
    static constexpr int kStar = 16;
    long m_rating = 0;
};

class DataViewPage : public wxPanel {
public:
    explicit DataViewPage(wxWindow* parent);
};

DataViewPage::DataViewPage(wxWindow* parent) : wxPanel(parent)
{
    // --- wxDataViewCtrl with a custom model --------------------------------
    auto* top = new wxStaticBoxSizer(wxVERTICAL, this,
                                     "wxDataViewCtrl showing a custom wxDataViewModel");
    auto* view = new wxDataViewCtrl(top->GetStaticBox(), wxID_ANY, wxDefaultPosition,
                                    wxDefaultSize, wxDV_ROW_LINES | wxDV_VERT_RULES | wxDV_MULTIPLE);
    // The control and the program share ownership of the model.
    const wxObjectDataPtr<LibraryModel> model(new LibraryModel);
    view->AssociateModel(model.get());

    const int flags = wxDATAVIEW_COL_RESIZABLE | wxDATAVIEW_COL_SORTABLE |
                      wxDATAVIEW_COL_REORDERABLE;
    view->AppendIconTextColumn("Title", Col_Title, wxDATAVIEW_CELL_EDITABLE, FromDIP(250),
                               wxALIGN_LEFT, flags);
    view->AppendColumn(new wxDataViewColumn(
        "Year", new wxDataViewSpinRenderer(1900, 2100, wxDATAVIEW_CELL_EDITABLE), Col_Year,
        FromDIP(80), wxALIGN_RIGHT, flags));
    view->AppendColumn(new wxDataViewColumn("Rating", new StarRenderer, Col_Rating, FromDIP(110),
                                            wxALIGN_LEFT, flags));
    view->AppendProgressColumn("Played", Col_Played, wxDATAVIEW_CELL_INERT, FromDIP(120),
                               wxALIGN_LEFT, flags);
    view->AppendToggleColumn("Favourite", Col_Favourite, wxDATAVIEW_CELL_ACTIVATABLE, FromDIP(90),
                             wxALIGN_CENTRE, flags);
    // Show the albums of every artist.
    wxDataViewItemArray artists;
    model->GetChildren(wxDataViewItem(), artists);
    for (const wxDataViewItem& artist : artists)
        view->Expand(artist);
    top->Add(view, ui::Fill(1));
    top->Add(ui::Note(top->GetStaticBox(),
                      "Edit titles and years in place, click the stars to rate a track "
                      "(album and artist show the average), click the headers to sort."),
             wxSizerFlags().Border(wxLEFT | wxRIGHT | wxBOTTOM));

    view->Bind(wxEVT_DATAVIEW_ITEM_VALUE_CHANGED, [view](wxDataViewEvent& event) {
        const Node* node = LibraryModel::ToNode(event.GetItem());
        wxLogMessage("wxEVT_DATAVIEW_ITEM_VALUE_CHANGED: \"%s\", column \"%s\"",
                     node ? node->title : wxString(),
                     view->GetColumn(event.GetColumn())->GetTitle());
    });
    view->Bind(wxEVT_DATAVIEW_SELECTION_CHANGED, [view](wxDataViewEvent&) {
        wxLogMessage("wxEVT_DATAVIEW_SELECTION_CHANGED: %d item(s) selected",
                     view->GetSelectedItemsCount());
    });
    view->Bind(wxEVT_DATAVIEW_ITEM_ACTIVATED, [](wxDataViewEvent& event) {
        const Node* node = LibraryModel::ToNode(event.GetItem());
        wxLogMessage("wxEVT_DATAVIEW_ITEM_ACTIVATED: \"%s\"", node ? node->title : wxString());
    });

    // --- wxDataViewListCtrl: no model to write -----------------------------
    auto* bottom = new wxStaticBoxSizer(
        wxVERTICAL, this, "wxDataViewListCtrl: the same control with a ready-made list model");
    auto* list = new wxDataViewListCtrl(bottom->GetStaticBox(), wxID_ANY, wxDefaultPosition,
                                        wxDefaultSize, wxDV_ROW_LINES | wxDV_HORIZ_RULES);
    list->AppendToggleColumn("Done", wxDATAVIEW_CELL_ACTIVATABLE, FromDIP(60));
    list->AppendTextColumn("Task", wxDATAVIEW_CELL_EDITABLE, FromDIP(260));
    wxArrayString priorities;
    for (const char* name : {"Low", "Normal", "High"})
        priorities.push_back(name);
    list->AppendColumn(new wxDataViewColumn(
        "Priority", new wxDataViewChoiceRenderer(priorities, wxDATAVIEW_CELL_EDITABLE), 2,
        FromDIP(100)));
    list->AppendColumn(new wxDataViewColumn(
        "Due", new wxDataViewDateRenderer("datetime", wxDATAVIEW_CELL_ACTIVATABLE), 3,
        FromDIP(120)));
    list->AppendProgressColumn("Progress", wxDATAVIEW_CELL_INERT, FromDIP(120));

    const struct {
        bool done;
        const char* task;
        const char* priority;
        int dueInDays;
        long progress;
    } tasks[] = {{true, "Write the model", "High", -2, 100},
                 {true, "Add the renderers", "Normal", 0, 100},
                 {false, "Handle the events", "Normal", 3, 60},
                 {false, "Write the documentation", "Low", 14, 10}};
    for (const auto& task : tasks) {
        wxVector<wxVariant> row;
        row.push_back(task.done);
        row.push_back(wxString(task.task));
        row.push_back(wxString(task.priority));
        row.push_back(wxDateTime::Today() + wxDateSpan::Days(task.dueInDays));
        row.push_back(task.progress);
        list->AppendItem(row);
    }
    bottom->Add(list, ui::Fill(1));

    list->Bind(wxEVT_DATAVIEW_ITEM_VALUE_CHANGED, [list](wxDataViewEvent& event) {
        const int row = list->ItemToRow(event.GetItem());
        wxLogMessage("Task \"%s\" changed in column %u", list->GetTextValue(row, 1),
                     event.GetColumn());
    });

    auto* sizer = new wxBoxSizer(wxVERTICAL);
    sizer->Add(top, ui::Fill(3));
    sizer->Add(bottom, ui::Fill(2));
    SetSizer(sizer);
}

WXSHOWCASE_PAGE(DataViewPage, core::category::kData, 30, "wxDataViewCtrl",
                "The model-view control: a hierarchical custom model, built-in renderers for "
                "icons, spin values, progress and toggles, a custom star-rating renderer, and "
                "the simpler list variant.",
                "wxDataViewCtrl", "wxDataViewModel", "wxDataViewCustomRenderer",
                "wxDataViewColumn", "wxDataViewItemAttr", "wxDataViewListCtrl",
                "wxDataViewSpinRenderer", "wxDataViewChoiceRenderer", "wxDataViewDateRenderer",
                "wxDataViewEvent", "wxVariant");

}  // namespace
