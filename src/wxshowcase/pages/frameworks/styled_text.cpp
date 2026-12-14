#include "wxshowcase/ui/demo_page.hpp"
#include "wxshowcase/ui/register_page.hpp"

#include <wx/checkbox.h>
#include <wx/choice.h>
#include <wx/log.h>
#include <wx/settings.h>
#include <wx/stc/stc.h>

namespace {

using namespace wxshowcase;

const char kCppSample[] = R"(// wxStyledTextCtrl wraps the Scintilla editing component.
#include <vector>

#define SQUARE(x) ((x) * (x))

/** A documentation comment. */
class Shape {
public:
    virtual ~Shape() = default;
    virtual double Area() const = 0;   // TODO: add Perimeter()
};

class Circle : public Shape {
public:
    explicit Circle(double radius) : m_radius(radius) {}

    double Area() const override
    {
        return 3.14159 * SQUARE(m_radius);
    }

private:
    double m_radius;
};

int main()
{
    std::vector<Shape*> shapes;
    shapes.push_back(new Circle(1.5));
    const char* text = "a string with an \"escape\"";
    for (Shape* shape : shapes) {
        if (shape->Area() > 2.0) {
            delete shape;   // FIXME: use smart pointers
        }
    }
    return 0;
}
)";

const char kPythonSample[] = R"(# The lexer is chosen by name: SetLexerLanguage("python").
import math


class Circle:
    """A documentation string."""

    def __init__(self, radius):
        self.radius = radius

    @property
    def area(self):
        return math.pi * self.radius ** 2   # TODO: cache


def main():
    shapes = [Circle(r) for r in (0.5, 1.5, 2)]
    for shape in shapes:
        if shape.area > 2.0:
            print(f"area = {shape.area:.2f}")


if __name__ == "__main__":
    main()
)";

const char kXmlSample[] = R"(<?xml version="1.0" encoding="UTF-8"?>
<!-- The "xml" lexer also folds elements. -->
<resource version="2.5.3.0">
    <object class="wxPanel" name="demo_panel">
        <object class="wxBoxSizer">
            <orient>wxVERTICAL</orient>
            <object class="sizeritem">
                <flag>wxALL|wxEXPAND</flag>
                <border>8</border>
                <object class="wxButton" name="demo_button">
                    <label>Press &amp;me</label>   <!-- TODO: translate -->
                </object>
            </object>
        </object>
    </object>
</resource>
)";

enum { Margin_LineNumbers, Margin_Fold };
enum { Indicator_Todo = 8 };

class CodeEditor : public wxStyledTextCtrl {
public:
    explicit CodeEditor(wxWindow* parent) : wxStyledTextCtrl(parent, wxID_ANY)
    {
        SetTabWidth(4);
        SetUseTabs(false);
        SetIndentationGuides(wxSTC_IV_LOOKBOTH);
        SetEdgeMode(wxSTC_EDGE_LINE);
        SetEdgeColumn(100);
        SetCaretLineVisible(true);
        // Ctrl+click adds carets; typing then happens at all of them.
        SetMultipleSelection(true);
        SetAdditionalSelectionTyping(true);
        SetMultiPaste(wxSTC_MULTIPASTE_EACH);

        // Clicking in the fold margin folds without any code of ours.
        SetMarginType(Margin_LineNumbers, wxSTC_MARGIN_NUMBER);
        SetMarginType(Margin_Fold, wxSTC_MARGIN_SYMBOL);
        SetMarginMask(Margin_Fold, static_cast<int>(wxSTC_MASK_FOLDERS));
        SetMarginWidth(Margin_Fold, FromDIP(16));
        SetMarginSensitive(Margin_Fold, true);
        SetAutomaticFold(wxSTC_AUTOMATICFOLD_SHOW | wxSTC_AUTOMATICFOLD_CLICK |
                         wxSTC_AUTOMATICFOLD_CHANGE);
        SetFoldFlags(wxSTC_FOLDFLAG_LINEAFTER_CONTRACTED);
        SetProperty("fold", "1");
        SetProperty("fold.html", "1");
        SetProperty("fold.comment", "1");

        Bind(wxEVT_STC_CHARADDED, &CodeEditor::OnCharAdded, this);
        Bind(wxEVT_STC_UPDATEUI, &CodeEditor::OnUpdateUI, this);
        Bind(wxEVT_STC_MODIFIED, [this](wxStyledTextEvent& event) {
            if (event.GetModificationType() & (wxSTC_MOD_INSERTTEXT | wxSTC_MOD_DELETETEXT))
                CallAfter([this] { MarkTodos(); });
        });
        Bind(wxEVT_SYS_COLOUR_CHANGED, [this](wxSysColourChangedEvent& event) {
            event.Skip();
            ApplyColours();
        });
    }

    void SetLanguage(int language)
    {
        m_language = language;
        static const char* const lexers[] = {"cpp", "python", "xml"};
        static const char* const samples[] = {kCppSample, kPythonSample, kXmlSample};
        SetLexerLanguage(lexers[language]);
        if (language == 0) {
            SetKeyWords(0, "alignas alignof auto break case catch class const constexpr "
                           "continue default delete do else enum explicit export extern for "
                           "friend goto if inline namespace new noexcept nullptr operator "
                           "override private protected public return sizeof static struct "
                           "switch template this throw try typedef typename union using "
                           "virtual volatile while true false");
            SetKeyWords(1, "bool char double float int long short signed unsigned void "
                           "wchar_t size_t");
        } else if (language == 1) {
            SetKeyWords(0, "and as assert break class continue def del elif else except "
                           "finally for from global if import in is lambda None not or pass "
                           "raise return try while with yield True False");
        }
        SetText(samples[language]);
        EmptyUndoBuffer();
        ApplyColours();
        MarkTodos();
        // An annotation is a note displayed below a line.
        AnnotationSetVisible(wxSTC_ANNOTATION_BOXED);
        AnnotationSetText(0, "An annotation: text attached to a line, e.g. a compiler message.");
        AnnotationSetStyle(0, wxSTC_STYLE_CALLTIP);
    }

private:
    void ApplyColours()
    {
        // The editor has its own colour scheme: pick one that fits the
        // appearance of the application.
        const bool dark = wxSystemSettings::GetAppearance().IsDark();
        const wxColour background = dark ? wxColour(30, 30, 30) : wxColour(255, 255, 255);
        const wxColour foreground = dark ? wxColour(212, 212, 212) : wxColour(30, 30, 30);
        const wxColour comment = dark ? wxColour(106, 153, 85) : wxColour(0, 128, 0);
        const wxColour keyword = dark ? wxColour(86, 156, 214) : wxColour(0, 0, 255);
        const wxColour type = dark ? wxColour(78, 201, 176) : wxColour(38, 127, 153);
        const wxColour string = dark ? wxColour(206, 145, 120) : wxColour(163, 21, 21);
        const wxColour number = dark ? wxColour(181, 206, 168) : wxColour(9, 134, 88);
        const wxColour preprocessor = dark ? wxColour(197, 134, 192) : wxColour(128, 64, 128);
        const wxColour margin = dark ? wxColour(45, 45, 48) : wxColour(240, 240, 240);

        // Everything derives from the default style...
        StyleSetFont(wxSTC_STYLE_DEFAULT, ui::MonospaceFont());
        StyleSetForeground(wxSTC_STYLE_DEFAULT, foreground);
        StyleSetBackground(wxSTC_STYLE_DEFAULT, background);
        StyleClearAll();
        // ... then the lexer's styles are set one by one.
        const auto colour = [this](int style, const wxColour& fg, bool bold = false) {
            StyleSetForeground(style, fg);
            StyleSetBold(style, bold);
        };
        switch (m_language) {
            case 0:
                for (const int style : {wxSTC_C_COMMENT, wxSTC_C_COMMENTLINE, wxSTC_C_COMMENTDOC})
                    colour(style, comment);
                colour(wxSTC_C_WORD, keyword, true);
                colour(wxSTC_C_WORD2, type);
                colour(wxSTC_C_STRING, string);
                colour(wxSTC_C_CHARACTER, string);
                colour(wxSTC_C_NUMBER, number);
                colour(wxSTC_C_PREPROCESSOR, preprocessor);
                break;
            case 1:
                colour(wxSTC_P_COMMENTLINE, comment);
                colour(wxSTC_P_WORD, keyword, true);
                for (const int style : {wxSTC_P_STRING, wxSTC_P_CHARACTER, wxSTC_P_TRIPLE,
                                        wxSTC_P_TRIPLEDOUBLE, wxSTC_P_FSTRING})
                    colour(style, string);
                colour(wxSTC_P_NUMBER, number);
                colour(wxSTC_P_CLASSNAME, type, true);
                colour(wxSTC_P_DEFNAME, type);
                colour(wxSTC_P_DECORATOR, preprocessor);
                break;
            default:
                colour(wxSTC_H_COMMENT, comment);
                colour(wxSTC_H_TAG, keyword, true);
                colour(wxSTC_H_TAGEND, keyword, true);
                colour(wxSTC_H_ATTRIBUTE, type);
                colour(wxSTC_H_DOUBLESTRING, string);
                colour(wxSTC_H_SINGLESTRING, string);
                colour(wxSTC_H_ENTITY, preprocessor);
                colour(wxSTC_H_XMLSTART, preprocessor);
                colour(wxSTC_H_XMLEND, preprocessor);
                break;
        }

        StyleSetBackground(wxSTC_STYLE_LINENUMBER, margin);
        StyleSetForeground(wxSTC_STYLE_LINENUMBER, wxColour(128, 128, 128));
        StyleSetForeground(wxSTC_STYLE_BRACELIGHT, dark ? *wxYELLOW : *wxBLUE);
        StyleSetBold(wxSTC_STYLE_BRACELIGHT, true);
        StyleSetForeground(wxSTC_STYLE_BRACEBAD, *wxRED);
        SetCaretForeground(foreground);
        SetCaretLineBackground(dark ? wxColour(40, 40, 46) : wxColour(244, 248, 255));
        SetSelBackground(true, wxSystemSettings::GetColour(wxSYS_COLOUR_HIGHLIGHT));
        SetSelForeground(true, wxSystemSettings::GetColour(wxSYS_COLOUR_HIGHLIGHTTEXT));
        SetFoldMarginColour(true, margin);
        SetFoldMarginHiColour(true, margin);
        SetEdgeColour(dark ? wxColour(70, 70, 70) : wxColour(220, 220, 220));
        SetMarginWidth(Margin_LineNumbers, TextWidth(wxSTC_STYLE_LINENUMBER, "_999"));

        // The symbols of the fold margin: boxes joined by lines.
        const std::pair<int, int> markers[] = {
            {wxSTC_MARKNUM_FOLDEROPEN, wxSTC_MARK_BOXMINUS},
            {wxSTC_MARKNUM_FOLDER, wxSTC_MARK_BOXPLUS},
            {wxSTC_MARKNUM_FOLDERSUB, wxSTC_MARK_VLINE},
            {wxSTC_MARKNUM_FOLDERTAIL, wxSTC_MARK_LCORNER},
            {wxSTC_MARKNUM_FOLDEREND, wxSTC_MARK_BOXPLUSCONNECTED},
            {wxSTC_MARKNUM_FOLDEROPENMID, wxSTC_MARK_BOXMINUSCONNECTED},
            {wxSTC_MARKNUM_FOLDERMIDTAIL, wxSTC_MARK_TCORNER},
        };
        for (const auto& [number_, symbol] : markers)
            MarkerDefine(number_, symbol, margin, wxColour(128, 128, 128));

        // An indicator decorates ranges of text independently of the styles.
        IndicatorSetStyle(Indicator_Todo, wxSTC_INDIC_ROUNDBOX);
        IndicatorSetForeground(Indicator_Todo, wxColour(243, 156, 18));
        IndicatorSetAlpha(Indicator_Todo, 90);
        Colourise(0, -1);
    }

    // Highlights every TODO and FIXME with the indicator.
    void MarkTodos()
    {
        SetIndicatorCurrent(Indicator_Todo);
        IndicatorClearRange(0, GetLength());
        for (const char* word : {"TODO", "FIXME"}) {
            int position = 0;
            const int length = static_cast<int>(strlen(word));
            while ((position = FindText(position, GetLength(), word, wxSTC_FIND_MATCHCASE)) !=
                   wxSTC_INVALID_POSITION) {
                IndicatorFillRange(position, length);
                position += length;
            }
        }
    }

    void OnCharAdded(wxStyledTextEvent& event)
    {
        const int key = event.GetKey();
        const int position = GetCurrentPos();
        if (key == '\n') {
            // Auto-indent: start the new line like the previous one.
            const int line = GetCurrentLine();
            if (line > 0) {
                SetLineIndentation(line, GetLineIndentation(line - 1));
                GotoPos(GetLineIndentPosition(line));
            }
        } else if (key == '(') {
            CallTipShow(position, "A call tip: shows, for example, the\n"
                                  "signature of the function being called.");
        } else if (key == ')') {
            CallTipCancel();
        } else if (wxIsalpha(key)) {
            // Offer completions once two letters of a word are typed.
            const int start = WordStartPosition(position, true);
            if (position - start == 2 && !AutoCompActive()) {
                AutoCompSetIgnoreCase(true);
                AutoCompShow(position - start,
                             "class const continue default delete double explicit float for "
                             "namespace new override private protected public return static "
                             "struct switch template virtual void while");
            }
        }
    }

    void OnUpdateUI(wxStyledTextEvent&)
    {
        // Highlight the brace at the caret and its partner.
        const auto isBrace = [this](int position) {
            const int ch = GetCharAt(position);
            return ch && strchr("()[]{}<>", ch) != nullptr;
        };
        int position = GetCurrentPos();
        if (!isBrace(position) && position > 0 && isBrace(position - 1))
            --position;
        if (isBrace(position)) {
            const int match = BraceMatch(position);
            if (match == wxSTC_INVALID_POSITION)
                BraceBadLight(position);
            else
                BraceHighlight(position, match);
        } else {
            BraceHighlight(wxSTC_INVALID_POSITION, wxSTC_INVALID_POSITION);
        }
    }

    int m_language = 0;
};

class StyledTextPage : public wxPanel {
public:
    explicit StyledTextPage(wxWindow* parent);
};

StyledTextPage::StyledTextPage(wxWindow* parent) : wxPanel(parent)
{
    auto* editor = new CodeEditor(this);
    editor->SetLanguage(0);

    auto* language = new wxChoice(this, wxID_ANY);
    for (const char* name : {"C++", "Python", "XML"})
        language->Append(name);
    language->SetSelection(0);
    language->Bind(wxEVT_CHOICE, [editor](wxCommandEvent& event) {
        editor->SetLanguage(event.GetSelection());
    });

    auto* bar = new wxWrapSizer(wxHORIZONTAL, wxREMOVE_LEADING_SPACES);
    bar->Add(ui::Label(this, "Language:"), ui::Cell());
    bar->Add(language, ui::Cell());
    const auto addCheck = [&](const wxString& label, std::function<void(bool)> action) {
        auto* box = new wxCheckBox(this, wxID_ANY, label);
        box->Bind(wxEVT_CHECKBOX, [action](wxCommandEvent& event) { action(event.IsChecked()); });
        bar->Add(box, ui::Cell());
    };
    addCheck("Wrap lines", [editor](bool on) {
        editor->SetWrapMode(on ? wxSTC_WRAP_WORD : wxSTC_WRAP_NONE);
    });
    addCheck("Show white space", [editor](bool on) {
        editor->SetViewWhiteSpace(on ? wxSTC_WS_VISIBLEALWAYS : wxSTC_WS_INVISIBLE);
        editor->SetViewEOL(on);
    });
    addCheck("Read-only", [editor](bool on) { editor->SetReadOnly(on); });
    bar->Add(ui::ActionButton(this, "Fold all", [editor] { editor->FoldAll(wxSTC_FOLDACTION_CONTRACT); }),
             ui::Cell());
    bar->Add(ui::ActionButton(this, "Unfold all", [editor] { editor->FoldAll(wxSTC_FOLDACTION_EXPAND); }),
             ui::Cell());
    bar->Add(ui::ActionButton(this, "Zoom in", [editor] { editor->ZoomIn(); }), ui::Cell());
    bar->Add(ui::ActionButton(this, "Zoom out", [editor] { editor->ZoomOut(); }), ui::Cell());

    auto* sizer = new wxBoxSizer(wxVERTICAL);
    sizer->Add(bar, wxSizerFlags().Expand());
    sizer->Add(editor, wxSizerFlags(1).Expand().Border(wxLEFT | wxRIGHT));
    sizer->Add(ui::Note(this, "Type two letters for auto-completion, \"(\" for a call tip; "
                              "Ctrl+click adds carets; put the caret next to a brace; Ctrl+wheel "
                              "zooms; TODO and FIXME are marked with an indicator."),
               wxSizerFlags().Border());
    SetSizer(sizer);
}

WXSHOWCASE_PAGE(StyledTextPage, core::category::kFrameworks, 30, "Code editor (wxStyledTextCtrl)",
                "The Scintilla-based editor: syntax highlighting for several languages, "
                "folding, line numbers, brace matching, auto-completion, call tips, "
                "indicators, annotations and multiple carets.",
                "wxStyledTextCtrl", "wxStyledTextEvent");

}  // namespace
