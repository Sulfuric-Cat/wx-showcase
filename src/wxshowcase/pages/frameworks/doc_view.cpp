#include "wxshowcase/ui/demo_page.hpp"
#include "wxshowcase/ui/register_page.hpp"

#include <wx/cmdproc.h>
#include <wx/config.h>
#include <wx/dcbuffer.h>
#include <wx/dcgraph.h>
#include <wx/docmdi.h>
#include <wx/docview.h>
#include <wx/log.h>
#include <wx/menu.h>
#include <wx/textfile.h>
#include <wx/tokenzr.h>

#include <memory>
#include <vector>

namespace {

using namespace wxshowcase;

enum { ID_NewView = wxID_HIGHEST + 300 };

struct Stroke {
    std::vector<wxPoint> points;
};

// --- The document: the data, how to load and save it ------------------------

class SketchDocument : public wxDocument {
public:
    const std::vector<Stroke>& GetStrokes() const { return m_strokes; }

    void Add(const Stroke& stroke)
    {
        m_strokes.push_back(stroke);
        Changed();
    }

    void RemoveLast()
    {
        m_strokes.pop_back();
        Changed();
    }

protected:
    // One line of text per stroke: "x,y x,y x,y ...".
    bool DoSaveDocument(const wxString& file) override
    {
        wxTextFile text(file);
        if (!(text.Exists() ? text.Open() : text.Create()))
            return false;
        text.Clear();
        for (const Stroke& stroke : m_strokes) {
            wxString line;
            for (const wxPoint& point : stroke.points)
                line += wxString::Format("%d,%d ", point.x, point.y);
            text.AddLine(line);
        }
        return text.Write();
    }

    bool DoOpenDocument(const wxString& file) override
    {
        wxTextFile text(file);
        if (!text.Open())
            return false;
        m_strokes.clear();
        for (wxString line = text.GetFirstLine(); !text.Eof(); line = text.GetNextLine()) {
            Stroke stroke;
            wxStringTokenizer points(line, " ");
            while (points.HasMoreTokens()) {
                long x = 0, y = 0;
                const wxString point = points.GetNextToken();
                if (point.BeforeFirst(',').ToLong(&x) && point.AfterFirst(',').ToLong(&y))
                    stroke.points.emplace_back(static_cast<int>(x), static_cast<int>(y));
            }
            if (!stroke.points.empty())
                m_strokes.push_back(stroke);
        }
        return true;
    }

private:
    void Changed()
    {
        Modify(true);       // the frame title gets its "modified" mark
        UpdateAllViews();   // every view of this document repaints
    }

    std::vector<Stroke> m_strokes;

    wxDECLARE_DYNAMIC_CLASS(SketchDocument);
};

wxIMPLEMENT_DYNAMIC_CLASS(SketchDocument, wxDocument);

// --- Undoable commands: changes go through the command processor -----------

class AddStrokeCommand : public wxCommand {
public:
    AddStrokeCommand(SketchDocument* document, const Stroke& stroke)
        : wxCommand(true, "Stroke"), m_document(document), m_stroke(stroke)
    {
    }

    bool Do() override
    {
        m_document->Add(m_stroke);
        return true;
    }

    bool Undo() override
    {
        m_document->RemoveLast();
        return true;
    }

private:
    SketchDocument* m_document;
    Stroke m_stroke;
};

// --- The view: shows a document in a window and edits it --------------------

class SketchView;

class SketchCanvas : public wxWindow {
public:
    SketchCanvas(SketchView* view, wxWindow* parent);

private:
    void OnPaint(wxPaintEvent& event);
    void Finish(bool keep);

    SketchView* m_view;
    Stroke m_current;
    bool m_drawing = false;
};

class SketchView : public wxView {
public:
    bool OnCreate(wxDocument* document, long flags) override;
    void OnDraw(wxDC* dc) override;
    void OnUpdate(wxView* sender, wxObject* hint) override;
    bool OnClose(bool deleteWindow) override;

    SketchDocument* GetSketch() { return wxStaticCast(GetDocument(), SketchDocument); }

private:
    SketchCanvas* m_canvas = nullptr;

    wxDECLARE_DYNAMIC_CLASS(SketchView);
};

wxIMPLEMENT_DYNAMIC_CLASS(SketchView, wxView);

SketchCanvas::SketchCanvas(SketchView* view, wxWindow* parent)
    : wxWindow(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxFULL_REPAINT_ON_RESIZE),
      m_view(view)
{
    SetBackgroundStyle(wxBG_STYLE_PAINT);
    SetCursor(wxCursor(wxCURSOR_PENCIL));
    Bind(wxEVT_PAINT, &SketchCanvas::OnPaint, this);
    Bind(wxEVT_LEFT_DOWN, [this](wxMouseEvent& event) {
        m_current.points.assign(1, event.GetPosition());
        m_drawing = true;
        CaptureMouse();
    });
    Bind(wxEVT_MOTION, [this](wxMouseEvent& event) {
        if (m_drawing) {
            m_current.points.push_back(event.GetPosition());
            Refresh();
        }
    });
    Bind(wxEVT_LEFT_UP, [this](wxMouseEvent&) { Finish(true); });
    Bind(wxEVT_MOUSE_CAPTURE_LOST, [this](wxMouseCaptureLostEvent&) { Finish(false); });
}

void SketchCanvas::OnPaint(wxPaintEvent&)
{
    wxAutoBufferedPaintDC paint(this);
    wxGCDC dc(paint);
    dc.SetBackground(*wxWHITE_BRUSH);
    dc.Clear();
    m_view->OnDraw(&dc);
    if (m_drawing && m_current.points.size() > 1) {
        dc.SetPen(wxPen(wxColour(192, 57, 43), FromDIP(2)));
        dc.DrawLines(static_cast<int>(m_current.points.size()), m_current.points.data());
    }
}

void SketchCanvas::Finish(bool keep)
{
    if (!m_drawing)
        return;
    m_drawing = false;
    if (HasCapture())
        ReleaseMouse();
    if (keep && m_current.points.size() > 1) {
        // Submit() executes the command and puts it on the undo stack.
        SketchDocument* document = m_view->GetSketch();
        document->GetCommandProcessor()->Submit(new AddStrokeCommand(document, m_current));
    }
    m_current.points.clear();
    Refresh();
}

// The MDI parent frame all the views create their child frames in.
wxDocMDIParentFrame* g_sketchFrame = nullptr;

bool SketchView::OnCreate(wxDocument* document, long flags)
{
    if (!wxView::OnCreate(document, flags) || !g_sketchFrame)
        return false;
    auto* frame = new wxDocMDIChildFrame(document, this, g_sketchFrame, wxID_ANY, "Sketch");
    m_canvas = new SketchCanvas(this, frame);
    frame->Show();
    return true;
}

void SketchView::OnDraw(wxDC* dc)
{
    dc->SetPen(wxPen(wxColour(44, 62, 80), dc->FromDIP(2)));
    for (const Stroke& stroke : GetSketch()->GetStrokes())
        dc->DrawLines(static_cast<int>(stroke.points.size()), stroke.points.data());
}

void SketchView::OnUpdate(wxView* sender, wxObject* hint)
{
    wxView::OnUpdate(sender, hint);
    if (m_canvas)
        m_canvas->Refresh();
}

bool SketchView::OnClose(bool deleteWindow)
{
    // The base class asks about unsaved changes when the last view closes.
    if (!wxView::OnClose(deleteWindow))
        return false;
    Activate(false);
    if (deleteWindow && GetFrame()) {
        GetFrame()->Destroy();
        SetFrame(nullptr);
    }
    return true;
}

// --- The frame owning the document manager ---------------------------------

class SketchFrame : public wxDocMDIParentFrame {
public:
    SketchFrame(wxDocManager* manager, wxFrame* parent)
        : wxDocMDIParentFrame(manager, parent, wxID_ANY, "Doc/view sketches"),
          m_manager(manager)
    {
        g_sketchFrame = this;
        SetSize(FromDIP(wxSize(760, 560)));

        // The standard IDs are all it takes: the document manager handles
        // New, Open, Close, Save, Save As, Undo and Redo itself.
        auto* file = new wxMenu;
        file->Append(wxID_NEW);
        file->Append(wxID_OPEN);
        file->Append(wxID_CLOSE);
        file->AppendSeparator();
        file->Append(wxID_SAVE);
        file->Append(wxID_SAVEAS);
        file->Append(wxID_REVERT, "&Revert");
        file->AppendSeparator();
        file->Append(wxID_EXIT, "Close &Window");
        // The most recently used files are appended to this menu.
        manager->FileHistoryUseMenu(file);
        manager->FileHistoryLoad(*wxConfigBase::Get());

        auto* edit = new wxMenu;
        edit->Append(wxID_UNDO);
        edit->Append(wxID_REDO);

        auto* view = new wxMenu;
        view->Append(ID_NewView, "&New View of This Document",
                     "Open a second window on the same document");

        auto* bar = new wxMenuBar;
        bar->Append(file, "&File");
        bar->Append(edit, "&Edit");
        bar->Append(view, "&View");
        SetMenuBar(bar);
        CreateStatusBar();
        SetStatusText("Draw with the mouse. Ctrl+Z undoes, Ctrl+N opens another document.");

        Bind(wxEVT_MENU, [this](wxCommandEvent&) { Close(); }, wxID_EXIT);
        Bind(wxEVT_MENU, [this](wxCommandEvent&) {
            if (wxDocument* document = m_manager->GetCurrentDocument())
                document->GetDocumentTemplate()->CreateView(document);
        }, ID_NewView);
        Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent& event) {
            event.Enable(m_manager->GetCurrentDocument() != nullptr);
        }, ID_NewView);
    }

    ~SketchFrame() override
    {
        m_manager->FileHistorySave(*wxConfigBase::Get());
        g_sketchFrame = nullptr;
        delete m_manager;
    }

private:
    wxDocManager* m_manager;
};

class DocViewPage : public ui::DemoPage {
public:
    explicit DocViewPage(wxWindow* parent) : DemoPage(parent)
    {
        AddNote("The document/view framework separates the data (wxDocument) from the windows "
                "showing it (wxView). In exchange for a few virtual functions it provides the "
                "File menu logic, \"Save changes?\" prompts, the list of recent files, undo "
                "and redo, and any number of views per document.");

        auto* section = AddSection("A sketching program in an MDI frame");
        section->Add(ui::ActionButton(Box(section), "Open the doc/view window...",
                                      [this] { OpenFrame(); }),
                     wxSizerFlags().Border());
        section->Add(ui::Note(Box(section),
                              "In that window: draw with the mouse, undo and redo from the Edit "
                              "menu, save to a .sketch file and open it again,\n"
                              "create several documents (each one a child frame of the MDI "
                              "parent), and open a second view of a document to see\n"
                              "both views follow each other. Closing a modified document asks "
                              "whether to save it."),
                     wxSizerFlags().Border(wxLEFT | wxRIGHT | wxBOTTOM));
    }

private:
    void OpenFrame()
    {
        if (g_sketchFrame) {
            g_sketchFrame->Raise();
            return;
        }
        // The manager is given to the frame, which deletes it.
        auto* manager = new wxDocManager;
        // The template ties a kind of document to its view and file type.
        new wxDocTemplate(manager, "Sketch", "*.sketch", wxString(), "sketch", "Sketch document",
                          "Sketch view", wxCLASSINFO(SketchDocument), wxCLASSINFO(SketchView));
        auto* frame =
            new SketchFrame(manager, wxDynamicCast(wxGetTopLevelParent(this), wxFrame));
        frame->Centre();
        frame->Show();
        manager->CreateNewDocument();
        wxLogMessage("Doc/view frame opened with a new, empty document");
    }
};

WXSHOWCASE_PAGE(DocViewPage, core::category::kFrameworks, 90, "Document/view and MDI",
                "A small sketching program built on the document/view framework in an MDI "
                "frame: file handling, recent files, undo/redo through commands and several "
                "views of one document.",
                "wxDocManager", "wxDocTemplate", "wxDocument", "wxView", "wxDocMDIParentFrame",
                "wxDocMDIChildFrame", "wxCommandProcessor", "wxCommand", "wxFileHistory",
                "wxTextFile");

}  // namespace
