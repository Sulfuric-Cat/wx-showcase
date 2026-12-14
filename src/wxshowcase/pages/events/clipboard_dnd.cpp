#include "wxshowcase/ui/demo_page.hpp"
#include "wxshowcase/ui/register_page.hpp"

#include <wx/artprov.h>
#include <wx/clipbrd.h>
#include <wx/dataobj.h>
#include <wx/dcclient.h>
#include <wx/dnd.h>
#include <wx/listbox.h>
#include <wx/log.h>
#include <wx/statbmp.h>

namespace {

using namespace wxshowcase;

// --- A private data format: a colour ----------------------------------------
//
// Data is offered in one or more formats; the receiver takes the best one it
// understands. Besides the standard formats (text, bitmap, files...) programs
// can define their own, identified by a string.
const char kColourFormat[] = "application/x-wxshowcase-colour";

// Offers a colour both in our format and, for everybody else, as text.
class ColourDataObject : public wxDataObjectComposite {
public:
    explicit ColourDataObject(const wxColour& colour = wxNullColour)
    {
        m_custom = new wxCustomDataObject(wxDataFormat(kColourFormat));
        m_text = new wxTextDataObject;
        Add(m_custom, true);  // the preferred format
        Add(m_text);
        if (colour.IsOk()) {
            const unsigned char rgb[3] = {colour.Red(), colour.Green(), colour.Blue()};
            m_custom->SetData(sizeof(rgb), rgb);
            m_text->SetText(colour.GetAsString(wxC2S_HTML_SYNTAX));
        }
    }

    wxColour GetColour() const
    {
        if (m_custom->GetSize() != 3)
            return wxNullColour;
        const auto* rgb = static_cast<const unsigned char*>(m_custom->GetData());
        return wxColour(rgb[0], rgb[1], rgb[2]);
    }

private:
    wxCustomDataObject* m_custom;  // both owned by the composite
    wxTextDataObject* m_text;
};

// A coloured square that can be dragged and onto which colours can be dropped.
class ColourChip : public wxWindow {
public:
    ColourChip(wxWindow* parent, const wxColour& colour)
        : wxWindow(parent, wxID_ANY, wxDefaultPosition, parent->FromDIP(wxSize(56, 56)),
                   wxBORDER_SIMPLE | wxFULL_REPAINT_ON_RESIZE),
          m_colour(colour)
    {
        SetCursor(wxCursor(wxCURSOR_OPEN_HAND));
        Bind(wxEVT_PAINT, [this](wxPaintEvent&) {
            wxPaintDC dc(this);
            dc.SetBackground(wxBrush(m_colour));
            dc.Clear();
        });
        Bind(wxEVT_LEFT_DOWN, [this](wxMouseEvent&) {
            // DoDragDrop() returns when the mouse button is released.
            ColourDataObject data(m_colour);
            wxDropSource source(data, this);
            const wxDragResult result = source.DoDragDrop(wxDrag_CopyOnly);
            wxLogMessage("Drag of %s ended: %s", m_colour.GetAsString(wxC2S_HTML_SYNTAX),
                         result == wxDragCopy     ? "copied"
                         : result == wxDragCancel ? "cancelled"
                                                  : "not accepted");
        });
        SetDropTarget(new Target(this));
    }

    void SetColour(const wxColour& colour)
    {
        m_colour = colour;
        Refresh();
    }

private:
    class Target : public wxDropTarget {
    public:
        explicit Target(ColourChip* chip) : wxDropTarget(new ColourDataObject), m_chip(chip) {}

        // Called repeatedly while the mouse is over the window: the return
        // value chooses the cursor (and whether a drop is possible at all).
        wxDragResult OnDragOver(wxCoord, wxCoord, wxDragResult) override { return wxDragCopy; }

        wxDragResult OnData(wxCoord, wxCoord, wxDragResult result) override
        {
            if (!GetData())  // fills the data object given to the constructor
                return wxDragNone;
            const wxColour colour = static_cast<ColourDataObject*>(GetDataObject())->GetColour();
            if (!colour.IsOk())
                return wxDragNone;
            m_chip->SetColour(colour);
            wxLogMessage("Colour %s dropped on a chip", colour.GetAsString(wxC2S_HTML_SYNTAX));
            return result;
        }

    private:
        ColourChip* m_chip;
    };

    wxColour m_colour;
};

// --- Standard formats: text and files ----------------------------------------

class ListTextTarget : public wxTextDropTarget {
public:
    explicit ListTextTarget(wxListBox* list) : m_list(list) {}

    bool OnDropText(wxCoord, wxCoord, const wxString& text) override
    {
        m_list->Append(text);
        wxLogMessage("Text dropped: \"%s\"", text);
        return true;
    }

private:
    wxListBox* m_list;
};

class ListFileTarget : public wxFileDropTarget {
public:
    explicit ListFileTarget(wxListBox* list) : m_list(list) {}

    bool OnDropFiles(wxCoord, wxCoord, const wxArrayString& files) override
    {
        m_list->Clear();
        m_list->Append(files);
        wxLogMessage("%zu file(s) dropped", files.size());
        return true;
    }

private:
    wxListBox* m_list;
};

class ClipboardDndPage : public ui::DemoPage {
public:
    explicit ClipboardDndPage(wxWindow* parent);

private:
    void Paste();

    wxTextCtrl* m_text = nullptr;
    wxStaticBitmap* m_bitmap = nullptr;
};

ClipboardDndPage::ClipboardDndPage(wxWindow* parent) : DemoPage(parent)
{
    // --- Clipboard ---------------------------------------------------------
    auto* clipboard = AddSection("wxClipboard");
    m_text = new wxTextCtrl(Box(clipboard), wxID_ANY, "Text to copy, or where text is pasted");
    auto* buttons = new wxWrapSizer(wxHORIZONTAL, wxREMOVE_LEADING_SPACES);
    buttons->Add(ui::ActionButton(Box(clipboard), "Copy the text", [this] {
                     // The clipboard takes ownership of the data object.
                     if (wxTheClipboard->Open()) {
                         wxTheClipboard->SetData(new wxTextDataObject(m_text->GetValue()));
                         wxTheClipboard->Close();
                         wxLogMessage("Text copied");
                     }
                 }),
                 ui::Cell());
    buttons->Add(ui::ActionButton(Box(clipboard), "Copy as HTML and text", [this] {
                     // Several formats at once: a word processor pastes the
                     // formatted version, a plain editor the text.
                     auto* data = new wxDataObjectComposite;
                     data->Add(new wxHTMLDataObject("<b>" + m_text->GetValue() + "</b>"), true);
                     data->Add(new wxTextDataObject(m_text->GetValue()));
                     const wxClipboardLocker lock;
                     if (!!lock && wxTheClipboard->SetData(data))
                         wxLogMessage("Copied as bold HTML with a plain text fallback");
                 }),
                 ui::Cell());
    buttons->Add(ui::ActionButton(Box(clipboard), "Copy a bitmap", [this] {
                     const wxBitmap bitmap = wxArtProvider::GetBitmap(
                         wxART_INFORMATION, wxART_MESSAGE_BOX, FromDIP(wxSize(48, 48)));
                     const wxClipboardLocker lock;
                     if (!!lock && wxTheClipboard->SetData(new wxBitmapDataObject(bitmap)))
                         wxLogMessage("Bitmap copied");
                 }),
                 ui::Cell());
    buttons->Add(ui::ActionButton(Box(clipboard), "Paste", [this] { Paste(); }), ui::Cell());
    buttons->Add(ui::ActionButton(Box(clipboard), "What is on the clipboard?", [] {
                     const wxClipboardLocker lock;
                     if (!lock)
                         return;
                     const std::pair<const char*, wxDataFormat> formats[] = {
                         {"text", wxDF_UNICODETEXT}, {"bitmap", wxDF_BITMAP},
                         {"files", wxDF_FILENAME},   {"HTML", wxDF_HTML},
                         {"a colour of this page", wxDataFormat(kColourFormat)},
                     };
                     wxString available;
                     for (const auto& [name, format] : formats) {
                         if (wxTheClipboard->IsSupported(format))
                             available += (available.empty() ? "" : ", ") + wxString(name);
                     }
                     wxLogMessage("Clipboard formats: %s",
                                  available.empty() ? wxString("none that this page knows")
                                                    : available);
                 }),
                 ui::Cell());
    m_bitmap = new wxStaticBitmap(Box(clipboard), wxID_ANY, wxBitmapBundle());
    clipboard->Add(m_text, ui::Fill());
    clipboard->Add(buttons, wxSizerFlags().Expand());
    clipboard->Add(m_bitmap, wxSizerFlags().Border(wxLEFT | wxRIGHT | wxBOTTOM));

    // --- Drag and drop of standard formats ----------------------------------
    auto* dnd = AddSection("Drag and drop: text and files", wxHORIZONTAL);
    const auto addColumn = [&](const wxString& label, wxWindow* window) {
        auto* column = new wxBoxSizer(wxVERTICAL);
        column->Add(ui::Label(Box(dnd), label), wxSizerFlags().Border(wxBOTTOM, FromDIP(4)));
        column->Add(window, wxSizerFlags(1).Expand());
        dnd->Add(column, ui::Fill(1));
    };
    const wxSize listSize = FromDIP(wxSize(180, 110));

    auto* source = new wxListBox(Box(dnd), wxID_ANY, wxDefaultPosition, listSize);
    for (const char* item : {"Drag me", "or me", "into the next list", "or another program"})
        source->Append(item);
    source->Bind(wxEVT_LEFT_DOWN, [source](wxMouseEvent& event) {
        event.Skip();
        const int item = source->HitTest(event.GetPosition());
        if (item == wxNOT_FOUND)
            return;
        source->SetSelection(item);
        // Start the drag once the click has been processed.
        source->CallAfter([source, item] {
            wxTextDataObject data(source->GetString(static_cast<unsigned>(item)));
            wxDropSource dropSource(data, source);
            if (dropSource.DoDragDrop(wxDrag_AllowMove) == wxDragMove) {
                source->Delete(static_cast<unsigned>(item));
                wxLogMessage("The target asked for a move: item removed from the source");
            }
        });
    });
    addColumn("Source of text (Shift moves):", source);

    auto* textTarget = new wxListBox(Box(dnd), wxID_ANY, wxDefaultPosition, listSize);
    textTarget->SetDropTarget(new ListTextTarget(textTarget));  // owned by the window
    addColumn("wxTextDropTarget:", textTarget);

    auto* fileTarget = new wxListBox(Box(dnd), wxID_ANY, wxDefaultPosition, listSize);
    fileTarget->Append("Drop files from the file manager here");
    fileTarget->SetDropTarget(new ListFileTarget(fileTarget));
    addColumn("wxFileDropTarget:", fileTarget);

    // --- Custom format -----------------------------------------------------
    auto* chips = AddSection("Drag and drop of a custom format: drag a colour onto another",
                             wxHORIZONTAL);
    for (const wxColour& colour : {wxColour(231, 76, 60), wxColour(241, 196, 15),
                                   wxColour(46, 204, 113), wxColour(52, 152, 219),
                                   wxColour(155, 89, 182), wxColour(236, 240, 241)})
        chips->Add(new ColourChip(Box(chips), colour), ui::Cell());
    chips->Add(ui::Note(Box(chips), "Dropped on a text editor, a chip gives\nits colour as "
                                    "text: \"#E74C3C\"."),
               ui::Cell());
}

void ClipboardDndPage::Paste()
{
    const wxClipboardLocker lock;
    if (!lock) {
        wxLogMessage("The clipboard could not be opened.");
        return;
    }
    // Ask for the formats we can use, best first.
    if (wxTheClipboard->IsSupported(wxDF_BITMAP)) {
        wxBitmapDataObject data;
        if (wxTheClipboard->GetData(data)) {
            m_bitmap->SetBitmap(data.GetBitmap());
            FitInside();
            wxLogMessage("Pasted a %d x %d bitmap", data.GetBitmap().GetWidth(),
                         data.GetBitmap().GetHeight());
        }
    } else if (wxTheClipboard->IsSupported(wxDF_UNICODETEXT)) {
        wxTextDataObject data;
        if (wxTheClipboard->GetData(data)) {
            m_text->SetValue(data.GetText());
            wxLogMessage("Pasted %zu characters of text", data.GetText().length());
        }
    } else if (wxTheClipboard->IsSupported(wxDF_FILENAME)) {
        wxFileDataObject data;
        if (wxTheClipboard->GetData(data))
            wxLogMessage("Pasted %zu file name(s)", data.GetFilenames().size());
    } else {
        wxLogMessage("Nothing on the clipboard that this page can paste.");
    }
}

WXSHOWCASE_PAGE(ClipboardDndPage, core::category::kEvents, 40, "Clipboard and drag and drop",
                "Data transfer: copying and pasting text, HTML and bitmaps, dragging text "
                "between controls and programs, accepting dropped files, and a custom data "
                "format with a text fallback.",
                "wxClipboard", "wxClipboardLocker", "wxDataObject", "wxTextDataObject",
                "wxBitmapDataObject", "wxFileDataObject", "wxHTMLDataObject",
                "wxCustomDataObject", "wxDataObjectComposite", "wxDataFormat", "wxDropSource",
                "wxDropTarget", "wxTextDropTarget", "wxFileDropTarget");

}  // namespace
