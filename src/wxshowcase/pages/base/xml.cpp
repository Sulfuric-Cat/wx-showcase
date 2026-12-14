#include "wxshowcase/ui/demo_page.hpp"
#include "wxshowcase/ui/register_page.hpp"

#include <wx/sstream.h>
#include <wx/treectrl.h>
#include <wx/xml/xml.h>

namespace {

using namespace wxshowcase;

const char kSampleXml[] = R"(<?xml version="1.0" encoding="UTF-8"?>
<!-- Edit this document: it is parsed again after every change. -->
<library name="City library" founded="1898">
    <book id="b1" available="yes">
        <title>The C++ Programming Language</title>
        <author>Bjarne Stroustrup</author>
        <year>2013</year>
    </book>
    <book id="b2" available="no">
        <title>Design Patterns</title>
        <author>Erich Gamma</author>
        <author>Richard Helm</author>
        <year>1994</year>
    </book>
    <note><![CDATA[Characters like < and & need no escaping in a CDATA section.]]></note>
</library>
)";

class XmlPage : public wxPanel {
public:
    explicit XmlPage(wxWindow* parent);

private:
    void Parse();
    void AddNode(const wxXmlNode* node, const wxTreeItemId& parent);
    void Generate();

    wxTextCtrl* m_source = nullptr;
    wxTreeCtrl* m_tree = nullptr;
    wxStaticText* m_status = nullptr;
};

XmlPage::XmlPage(wxWindow* parent) : wxPanel(parent)
{
    auto* left = new wxStaticBoxSizer(wxVERTICAL, this, "XML text");
    m_source = new wxTextCtrl(left->GetStaticBox(), wxID_ANY, kSampleXml, wxDefaultPosition,
                              wxDefaultSize, wxTE_MULTILINE | wxTE_DONTWRAP | wxTE_RICH2);
    m_source->SetFont(ui::MonospaceFont());
    m_status = ui::Label(left->GetStaticBox(), wxString());
    auto* buttons = new wxBoxSizer(wxHORIZONTAL);
    buttons->Add(ui::ActionButton(left->GetStaticBox(), "Generate a document with the API",
                                  [this] { Generate(); }),
                 wxSizerFlags().Border(wxRIGHT));
    buttons->Add(ui::ActionButton(left->GetStaticBox(), "Restore the sample",
                                  [this] { m_source->SetValue(kSampleXml); }));
    left->Add(m_source, ui::Fill(1));
    left->Add(m_status, wxSizerFlags().Expand().Border(wxLEFT | wxRIGHT));
    left->Add(buttons, wxSizerFlags().Border());

    auto* right = new wxStaticBoxSizer(wxVERTICAL, this, "The tree of wxXmlNode objects");
    m_tree = new wxTreeCtrl(right->GetStaticBox(), wxID_ANY);
    right->Add(m_tree, ui::Fill(1));

    auto* sizer = new wxBoxSizer(wxHORIZONTAL);
    sizer->Add(left, ui::Fill(1));
    sizer->Add(right, ui::Fill(1));
    SetSizer(sizer);

    m_source->Bind(wxEVT_TEXT, [this](wxCommandEvent&) { Parse(); });
    Parse();
}

void XmlPage::Parse()
{
    wxStringInputStream stream(m_source->GetValue());
    wxXmlDocument document;
    // New in 3.3: the reason and the place of a failure are returned instead
    // of only being logged.
    wxXmlParseError error;
    if (!document.Load(stream, wxXMLDOC_NONE, &error)) {
        m_status->SetForegroundColour(wxColour(192, 57, 43));
        m_status->SetLabel(wxString::Format("Line %d, column %d: %s", error.line, error.column,
                                            error.message));
        return;
    }
    m_status->SetForegroundColour(wxNullColour);
    m_status->SetLabel(wxString::Format("Well-formed. XML version %s, root element <%s>",
                                        document.GetVersion(), document.GetRoot()->GetName()));

    m_tree->Freeze();
    m_tree->DeleteAllItems();
    const wxTreeItemId root = m_tree->AddRoot("document");
    // The children of the document node include comments before the root.
    for (const wxXmlNode* node = document.GetDocumentNode()->GetChildren(); node;
         node = node->GetNext())
        AddNode(node, root);
    m_tree->ExpandAll();
    m_tree->Thaw();
}

void XmlPage::AddNode(const wxXmlNode* node, const wxTreeItemId& parent)
{
    wxString label;
    switch (node->GetType()) {
        case wxXML_ELEMENT_NODE: {
            label = "<" + node->GetName();
            for (const wxXmlAttribute* attribute = node->GetAttributes(); attribute;
                 attribute = attribute->GetNext())
                label += wxString::Format(" %s=\"%s\"", attribute->GetName(), attribute->GetValue());
            label += ">";
            // An element containing only text is shown on one line.
            const wxXmlNode* child = node->GetChildren();
            if (child && !child->GetNext() && child->GetType() == wxXML_TEXT_NODE) {
                m_tree->AppendItem(parent, label + " " + child->GetContent());
                return;
            }
            break;
        }
        case wxXML_TEXT_NODE:
            label = node->GetContent().Strip(wxString::both);
            if (label.empty())
                return;  // white space between elements
            label = "text: " + label;
            break;
        case wxXML_CDATA_SECTION_NODE:
            label = "CDATA: " + node->GetContent();
            break;
        case wxXML_COMMENT_NODE:
            label = "comment:" + node->GetContent();
            break;
        default:
            label = wxString::Format("node of type %d", static_cast<int>(node->GetType()));
            break;
    }

    const wxTreeItemId item = m_tree->AppendItem(parent, label);
    if (node->GetType() == wxXML_ELEMENT_NODE)
        m_tree->SetItemBold(item);
    for (const wxXmlNode* child = node->GetChildren(); child; child = child->GetNext())
        AddNode(child, item);
}

void XmlPage::Generate()
{
    // Building a document: nodes are created with their parent, which owns
    // them from then on.
    wxXmlDocument document;
    auto* root = new wxXmlNode(nullptr, wxXML_ELEMENT_NODE, "settings");
    document.SetRoot(root);
    root->AddAttribute("generated", wxDateTime::Now().FormatISOCombined());

    auto* window = new wxXmlNode(root, wxXML_ELEMENT_NODE, "window");
    window->AddAttribute("width", "1024");
    window->AddAttribute("height", "768");

    auto* recent = new wxXmlNode(root, wxXML_ELEMENT_NODE, "recent");
    for (const char* file : {"notes.txt", "a < b & c.txt", "todo.txt"}) {
        auto* entry = new wxXmlNode(wxXML_ELEMENT_NODE, "file");
        // Special characters are escaped when the document is saved.
        entry->AddChild(new wxXmlNode(wxXML_TEXT_NODE, wxString(), file));
        recent->AddChild(entry);
    }
    root->AddChild(new wxXmlNode(wxXML_COMMENT_NODE, wxString(), " written by wxXmlDocument "));

    wxString text;
    wxStringOutputStream out(&text);
    document.Save(out, 4);  // indented by 4 spaces
    m_source->SetValue(text);
}

WXSHOWCASE_PAGE(XmlPage, core::category::kBase, 60, "XML",
                "A document parsed as you type, with precise error positions, shown as its "
                "tree of nodes; and a document built and serialised through the API.",
                "wxXmlDocument", "wxXmlNode", "wxXmlAttribute", "wxXmlParseError",
                "wxStringInputStream");

}  // namespace
