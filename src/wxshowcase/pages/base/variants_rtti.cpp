#include "wxshowcase/ui/demo_page.hpp"
#include "wxshowcase/ui/register_page.hpp"

#include <wx/any.h>
#include <wx/arrstr.h>
#include <wx/hashmap.h>
#include <wx/sharedptr.h>
#include <wx/variant.h>
#include <wx/vector.h>
#include <wx/weakref.h>

#include <algorithm>
#include <memory>

namespace {

using namespace wxshowcase;

class VariantsPage : public wxPanel {
public:
    explicit VariantsPage(wxWindow* parent);

private:
    void ShowValues();
    void ShowClass();

    wxTextCtrl* m_values = nullptr;
    wxTextCtrl* m_className = nullptr;
    wxTextCtrl* m_classInfo = nullptr;
};

VariantsPage::VariantsPage(wxWindow* parent) : wxPanel(parent)
{
    auto* values = new wxStaticBoxSizer(wxVERTICAL, this, "wxVariant, wxAny and the containers");
    m_values = ui::NewOutput(values->GetStaticBox(), 20);
    values->Add(m_values, ui::Fill(1));

    auto* rtti = new wxStaticBoxSizer(wxVERTICAL, this, "wxClassInfo: run-time type information");
    m_className = new wxTextCtrl(rtti->GetStaticBox(), wxID_ANY, "wxBitmapButton");
    m_classInfo = ui::NewOutput(rtti->GetStaticBox(), 18);
    rtti->Add(ui::Label(rtti->GetStaticBox(), "Name of a wxWidgets class:"),
              wxSizerFlags().Border(wxLEFT | wxRIGHT | wxTOP));
    rtti->Add(m_className, ui::Fill());
    rtti->Add(m_classInfo, ui::Fill(1));
    m_className->Bind(wxEVT_TEXT, [this](wxCommandEvent&) { ShowClass(); });

    auto* sizer = new wxBoxSizer(wxHORIZONTAL);
    sizer->Add(values, ui::Fill(3));
    sizer->Add(rtti, ui::Fill(2));
    SetSizer(sizer);

    ShowValues();
    ShowClass();
}

void VariantsPage::ShowValues()
{
    wxString out;

    // --- wxVariant: one of a fixed set of types, convertible ----------------
    out += "wxVariant: a value whose type is decided at run time\n";
    wxVariant list;
    list.NullList();  // makes it an empty list
    list.Append(wxVariant(1L));
    list.Append(wxVariant("two"));
    const wxVariant variants[] = {
        wxVariant(42L, "answer"),
        wxVariant(2.5),
        wxVariant(true),
        wxVariant(wxString("12.75")),
        wxVariant(wxDateTime::Today()),
        list,
    };
    for (const wxVariant& variant : variants) {
        double asDouble = 0;
        const bool convertible = variant.Convert(&asDouble);
        out += wxString::Format("    %-9s %-22s as a number: %s\n", variant.GetType(),
                                variant.MakeString(),
                                convertible ? wxString::Format("%g", asDouble)
                                            : wxString("not convertible"));
    }

    // --- wxAny: any copyable type at all -------------------------------------
    out += "\nwxAny: holds a value of any type and checks the type on the way out\n";
    wxAny any = 3.5;
    out += wxString::Format("    holds a double: %s, value %g\n",
                            any.CheckType<double>() ? "yes" : "no", any.As<double>());
    any = wxPoint(3, 4);
    wxPoint point;
    int number = 0;
    out += wxString::Format("    now a wxPoint: GetAs(&point) %s (%d, %d), GetAs(&int) %s\n",
                            any.GetAs(&point) ? "succeeds" : "fails", point.x, point.y,
                            any.GetAs(&number) ? "succeeds" : "fails");
    any = wxString("text");
    out += wxString::Format("    now a wxString: \"%s\"; HasSameType(wxAny(1)): %s\n",
                            any.As<wxString>(), any.HasSameType(wxAny(1)) ? "yes" : "no");

    // --- Containers -----------------------------------------------------------
    // wxArrayString, wxVector and the hash maps are thin layers over the
    // standard containers, with the convenience functions wxWidgets adds.
    out += "\nContainers\n";
    wxArrayString words = wxSplit("pear,apple,fig,banana", ',');
    words.Sort();
    out += wxString::Format("    wxSplit + Sort + wxJoin: %s (index of \"fig\": %d)\n",
                            wxJoin(words, ' '), words.Index("fig"));

    wxVector<int> squares;
    for (int i = 1; i <= 6; ++i)
        squares.push_back(i * i);
    out += wxString::Format("    wxVector<int>: %zu elements, largest %d\n", squares.size(),
                            *std::max_element(squares.begin(), squares.end()));

    wxStringToStringHashMap capitals;
    capitals["France"] = "Paris";
    capitals["Japan"] = "Tokyo";
    capitals["Kenya"] = "Nairobi";
    out += wxString::Format("    wxStringToStringHashMap: %zu entries, capitals[\"Japan\"] = %s\n",
                            capitals.size(), capitals["Japan"]);

    // --- Smart pointers --------------------------------------------------------
    out += "\nSmart pointers\n";
    wxSharedPtr<wxArrayString> shared(new wxArrayString(words));
    const wxSharedPtr<wxArrayString> other = shared;
    out += wxString::Format("    wxSharedPtr: use count %ld after one copy\n",
                            shared.use_count());

    // wxWeakRef is reset automatically when the window it points to dies.
    auto* window = new wxStaticText(this, wxID_ANY, wxString());
    window->Hide();
    const wxWeakRef<wxWindow> weak = window;
    const bool validBefore = weak.get() != nullptr;
    delete window;
    out += wxString::Format("    wxWeakRef<wxWindow>: valid before the window is destroyed: %s, "
                            "after: %s\n",
                            validBefore ? "yes" : "no", weak.get() ? "yes" : "no");
    m_values->ChangeValue(out);
}

void VariantsPage::ShowClass()
{
    const wxString name = m_className->GetValue().Strip(wxString::both);
    wxString out;

    // Classes using the wxDECLARE_..._CLASS macros can be looked up by name.
    const wxClassInfo* info = wxClassInfo::FindClass(name);
    if (!info) {
        out = wxString::Format("\"%s\" is not a registered class.\n\nTry wxFrame, wxTextCtrl, "
                               "wxCommandEvent, wxBitmap or wxString (which has no RTTI).\n",
                               name);
    } else {
        out += wxString::Format("Class:        %s\nObject size:  %d bytes\n", info->GetClassName(),
                                info->GetSize());
        out += wxString::Format("Created by name: %s\n",
                                info->IsDynamic() ? "possible (wxCreateDynamicObject)"
                                                  : "not possible (abstract or not dynamic)");
        out += wxString::Format("Is a wxWindow:       %s\nIs a wxEvtHandler:   %s\n"
                                "Is a wxEvent:        %s\n",
                                info->IsKindOf(wxCLASSINFO(wxWindow)) ? "yes" : "no",
                                info->IsKindOf(wxCLASSINFO(wxEvtHandler)) ? "yes" : "no",
                                info->IsKindOf(wxCLASSINFO(wxEvent)) ? "yes" : "no");

        out += "\nInheritance:\n";
        int depth = 0;
        for (const wxClassInfo* base = info; base; base = base->GetBaseClass1(), ++depth)
            out += wxString(' ', static_cast<size_t>(depth) * 2 + 2) + base->GetClassName() + "\n";

        // Dynamic creation, for classes that support it and are harmless to
        // create without a parent.
        if (info->IsDynamic() && !info->IsKindOf(wxCLASSINFO(wxWindow))) {
            const std::unique_ptr<wxObject> object(info->CreateObject());
            if (object) {
                out += wxString::Format("\nCreateObject() made a %s; wxDynamicCast to wxEvent: "
                                        "%s\n",
                                        object->GetClassInfo()->GetClassName(),
                                        wxDynamicCast(object.get(), wxEvent) ? "works" : "null");
            }
        }
    }

    size_t total = 0;
    for (wxClassInfo::const_iterator it = wxClassInfo::begin_classinfo();
         it != wxClassInfo::end_classinfo(); ++it)
        ++total;
    out += wxString::Format("\n%zu classes are registered in this program.\n", total);
    m_classInfo->ChangeValue(out);
}

WXSHOWCASE_PAGE(VariantsPage, core::category::kBase, 50, "Variants, containers and RTTI",
                "Values of varying type (wxVariant and wxAny), the container and smart "
                "pointer classes, and looking classes up by name with their inheritance.",
                "wxVariant", "wxAny", "wxArrayString", "wxVector", "wxHashMap", "wxSharedPtr",
                "wxWeakRef", "wxClassInfo", "wxObject");

}  // namespace
