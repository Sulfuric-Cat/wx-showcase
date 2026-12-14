#include "wxshowcase/ui/demo_page.hpp"
#include "wxshowcase/ui/register_page.hpp"

#include <wx/checkbox.h>
#include <wx/choice.h>
#include <wx/grid.h>
#include <wx/log.h>
#include <wx/settings.h>

namespace {

using namespace wxshowcase;

enum Column { Col_Product, Col_Category, Col_Quantity, Col_Price, Col_InStock, Col_Restock,
              Col_Notes, Col_Count };

class GridPage : public wxPanel {
public:
    explicit GridPage(wxWindow* parent);

private:
    void Fill();
    void SortBy(int column, bool ascending);

    wxGrid* m_grid = nullptr;
};

GridPage::GridPage(wxWindow* parent) : wxPanel(parent)
{
    auto* sizer = new wxBoxSizer(wxVERTICAL);

    auto* options = new wxWrapSizer(wxHORIZONTAL, wxREMOVE_LEADING_SPACES);
    const auto addCheck = [&](const wxString& label, bool checked,
                              std::function<void(bool)> action) {
        auto* box = new wxCheckBox(this, wxID_ANY, label);
        box->SetValue(checked);
        box->Bind(wxEVT_CHECKBOX, [action](wxCommandEvent& event) { action(event.IsChecked()); });
        options->Add(box, ui::Cell());
    };
    addCheck("Editable", true, [this](bool on) { m_grid->EnableEditing(on); });
    addCheck("Grid lines", true, [this](bool on) { m_grid->EnableGridLines(on); });
    addCheck("Freeze first column", true, [this](bool on) { m_grid->FreezeTo(0, on ? 1 : 0); });
    addCheck("Drag columns to reorder", true, [this](bool on) { m_grid->EnableDragColMove(on); });
    addCheck("Native column header", false, [this](bool on) { m_grid->UseNativeColHeader(on); });

    auto* selection = new wxChoice(this, wxID_ANY);
    for (const char* name : {"Select cells", "Select rows", "Select columns"})
        selection->Append(name);
    selection->SetSelection(0);
    selection->Bind(wxEVT_CHOICE, [this](wxCommandEvent& event) {
        static const wxGrid::wxGridSelectionModes modes[] = {
            wxGrid::wxGridSelectCells, wxGrid::wxGridSelectRows, wxGrid::wxGridSelectColumns};
        m_grid->SetSelectionMode(modes[event.GetSelection()]);
    });
    options->Add(selection, ui::Cell());
    sizer->Add(options, wxSizerFlags().Expand());

    m_grid = new wxGrid(this, wxID_ANY);
    Fill();
    sizer->Add(m_grid, ui::Fill(1));
    sizer->Add(ui::Note(this, "Each column has its own renderer and editor; click a column "
                              "label to sort; Tab moves to the next cell and wraps at the end "
                              "of a row."),
               wxSizerFlags().Border(wxLEFT | wxRIGHT | wxBOTTOM));
    SetSizer(sizer);

    m_grid->Bind(wxEVT_GRID_CELL_CHANGED, [this](wxGridEvent& event) {
        wxLogMessage("wxEVT_GRID_CELL_CHANGED: %s%d: \"%s\" -> \"%s\"",
                     m_grid->GetColLabelValue(event.GetCol()), event.GetRow() + 1,
                     event.GetString(), m_grid->GetCellValue(event.GetRow(), event.GetCol()));
    });
    m_grid->Bind(wxEVT_GRID_CELL_CHANGING, [](wxGridEvent& event) {
        // The new value can be checked, and refused, before it is stored.
        if (event.GetCol() == Col_Product && event.GetString().empty()) {
            wxLogMessage("wxEVT_GRID_CELL_CHANGING: a product needs a name, change vetoed");
            event.Veto();
        }
    });
    m_grid->Bind(wxEVT_GRID_SELECT_CELL, [](wxGridEvent& event) {
        wxLogMessage("wxEVT_GRID_SELECT_CELL: row %d, column %d", event.GetRow(), event.GetCol());
        event.Skip();
    });
    m_grid->Bind(wxEVT_GRID_COL_SORT, [this](wxGridEvent& event) {
        const int column = event.GetCol();
        // The grid shows the indicator; sorting the data is up to the program.
        const bool ascending = !(m_grid->IsSortingBy(column) && m_grid->IsSortOrderAscending());
        SortBy(column, ascending);
    });
    m_grid->Bind(wxEVT_GRID_COL_MOVE, [this](wxGridEvent& event) {
        wxLogMessage("wxEVT_GRID_COL_MOVE: column \"%s\"",
                     m_grid->GetColLabelValue(event.GetCol()));
        event.Skip();
    });
}

void GridPage::Fill()
{
    struct Row {
        const char* product;
        const char* category;
        int quantity;
        double price;
        bool inStock;
        int restockInDays;
        const char* notes;
    };
    const Row rows[] = {
        {"Espresso beans 1 kg", "Coffee", 42, 18.9, true, 12, "Best seller"},
        {"Filter papers (100)", "Accessories", 310, 3.5, true, 30, ""},
        {"Milk frother", "Equipment", 0, 24.0, false, 5, "Supplier delayed, a longer note "
                                                         "that wraps onto several lines"},
        {"Green tea 250 g", "Tea", 18, 9.75, true, 9, ""},
        {"French press 1 l", "Equipment", 7, 32.0, true, 21, ""},
        {"Cocoa powder 500 g", "Chocolate", 0, 7.2, false, 2, "Seasonal"},
        {"Earl Grey 100 bags", "Tea", 55, 6.4, true, 40, ""},
        {"Descaler", "Accessories", 23, 8.0, true, 16, ""},
    };
    const int rowCount = static_cast<int>(WXSIZEOF(rows));

    m_grid->CreateGrid(rowCount + 1, Col_Count);
    const char* const labels[] = {"Product", "Category", "Quantity", "Price", "In stock",
                                  "Restock on", "Notes"};
    for (int col = 0; col < Col_Count; ++col)
        m_grid->SetColLabelValue(col, labels[col]);

    // Column formats set the renderer and the editor at once.
    m_grid->SetColFormatNumber(Col_Quantity);         // spin control editor
    m_grid->SetColFormatFloat(Col_Price, -1, 2);      // two decimals
    m_grid->SetColFormatBool(Col_InStock);            // check box
    m_grid->SetColFormatDate(Col_Restock);            // date picker editor

    // For anything else a column attribute does the job.
    wxArrayString categories;
    for (const char* name : {"Coffee", "Tea", "Chocolate", "Equipment", "Accessories"})
        categories.push_back(name);
    auto* categoryAttr = new wxGridCellAttr;
    categoryAttr->SetEditor(new wxGridCellChoiceEditor(categories));
    m_grid->SetColAttr(Col_Category, categoryAttr);

    auto* notesAttr = new wxGridCellAttr;
    notesAttr->SetRenderer(new wxGridCellAutoWrapStringRenderer);
    notesAttr->SetEditor(new wxGridCellAutoWrapStringEditor);
    m_grid->SetColAttr(Col_Notes, notesAttr);

    const wxColour warning = wxSystemSettings::SelectLightDark(wxColour(253, 237, 236),
                                                               wxColour(100, 40, 35));
    for (int row = 0; row < rowCount; ++row) {
        const Row& data = rows[row];
        m_grid->SetCellValue(row, Col_Product, data.product);
        m_grid->SetCellValue(row, Col_Category, data.category);
        m_grid->SetCellValue(row, Col_Quantity, wxString::Format("%d", data.quantity));
        m_grid->SetCellValue(row, Col_Price, wxString::FromCDouble(data.price, 2));
        m_grid->SetCellValue(row, Col_InStock, data.inStock ? "1" : "");
        m_grid->SetCellValue(
            row, Col_Restock,
            (wxDateTime::Today() + wxDateSpan::Days(data.restockInDays)).FormatDate());
        m_grid->SetCellValue(row, Col_Notes, data.notes);
        // Individual cells can have their own colours, fonts and alignment.
        if (!data.inStock) {
            for (int col = 0; col < Col_Count; ++col)
                m_grid->SetCellBackgroundColour(row, col, warning);
        }
    }

    // The last row is a read-only cell spanning all the columns.
    m_grid->SetCellSize(rowCount, 0, 1, Col_Count);
    m_grid->SetCellValue(rowCount, 0, "A cell spanning all the columns, read-only and centred");
    m_grid->SetCellAlignment(rowCount, 0, wxALIGN_CENTRE, wxALIGN_CENTRE);
    m_grid->SetCellFont(rowCount, 0, m_grid->GetDefaultCellFont().Italic());
    m_grid->SetReadOnly(rowCount, 0);
    m_grid->SetRowLabelValue(rowCount, wxString());

    m_grid->SetColSize(Col_Product, FromDIP(170));
    m_grid->SetColSize(Col_Category, FromDIP(110));
    m_grid->SetColSize(Col_Restock, FromDIP(110));
    m_grid->SetColSize(Col_Notes, FromDIP(220));
    m_grid->AutoSizeRows();
    m_grid->SetColMinimalAcceptableWidth(FromDIP(40));
    m_grid->FreezeTo(0, 1);
    m_grid->EnableDragColMove();
    m_grid->SetTabBehaviour(wxGrid::Tab_Wrap);
    m_grid->SetCellHighlightPenWidth(FromDIP(2));
}

void GridPage::SortBy(int column, bool ascending)
{
    // A simple exchange sort of the data rows (the spanning row stays last).
    const int rowCount = m_grid->GetNumberRows() - 1;
    const auto less = [&](int a, int b) {
        const wxString left = m_grid->GetCellValue(a, column);
        const wxString right = m_grid->GetCellValue(b, column);
        double x = 0, y = 0;
        if (left.ToDouble(&x) && right.ToDouble(&y))
            return x < y;
        return left.CmpNoCase(right) < 0;
    };
    const wxGridUpdateLocker noUpdates(m_grid);
    for (int i = 0; i < rowCount; ++i) {
        for (int j = i + 1; j < rowCount; ++j) {
            if (ascending ? less(j, i) : less(i, j)) {
                for (int col = 0; col < Col_Count; ++col) {
                    const wxString value = m_grid->GetCellValue(i, col);
                    const wxColour colour = m_grid->GetCellBackgroundColour(i, col);
                    m_grid->SetCellValue(i, col, m_grid->GetCellValue(j, col));
                    m_grid->SetCellBackgroundColour(i, col,
                                                    m_grid->GetCellBackgroundColour(j, col));
                    m_grid->SetCellValue(j, col, value);
                    m_grid->SetCellBackgroundColour(j, col, colour);
                }
            }
        }
    }
    m_grid->SetSortingColumn(column, ascending);
    m_grid->AutoSizeRows();
    wxLogMessage("Sorted by \"%s\", %s", m_grid->GetColLabelValue(column),
                 ascending ? "ascending" : "descending");
}

WXSHOWCASE_PAGE(GridPage, core::category::kData, 40, "wxGrid",
                "A spreadsheet-like grid with typed columns (numbers, check boxes, dates, "
                "choices, wrapped text), a frozen column, a spanning cell, sorting and column "
                "reordering.",
                "wxGrid", "wxGridEvent", "wxGridCellAttr", "wxGridCellChoiceEditor",
                "wxGridCellAutoWrapStringRenderer", "wxGridUpdateLocker");

}  // namespace
