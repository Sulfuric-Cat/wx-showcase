// Self-registration of the demo pages.
//
// A page is a wxWindow-derived class with a constructor taking the parent
// window. Putting
//
//     WXSHOWCASE_PAGE(MyPage, core::category::kControls, 10, "My page",
//                     "What it shows.", "wxFoo", "wxBar");
//
// at namespace scope of its source file is all that is needed for it to show
// up in the navigation tree: there is no central list to update.
#pragma once

#include "wxshowcase/core/page_registry.hpp"

#include <initializer_list>

namespace wxshowcase::ui {

template <class Page>
class PageRegistrar {
public:
    // This runs during static initialisation, before wxWidgets is set up,
    // which is why it takes plain ASCII literals and avoids any conversion
    // depending on the locale.
    PageRegistrar(const char* category, int order, const char* title, const char* summary,
                  std::initializer_list<const char*> classes)
    {
        core::PageInfo info;
        info.category = wxString::FromAscii(category);
        info.order = order;
        info.title = wxString::FromAscii(title);
        info.summary = wxString::FromAscii(summary);
        for (const char* name : classes)
            info.classes.push_back(wxString::FromAscii(name));
        info.create = [](wxWindow* parent) -> wxWindow* { return new Page(parent); };
        core::PageRegistry::Global().Add(std::move(info));
    }
};

}  // namespace wxshowcase::ui

#define WXSHOWCASE_PAGE(Class, category, order, title, summary, ...)        \
    const ::wxshowcase::ui::PageRegistrar<Class> s_registrar_##Class        \
    {                                                                       \
        category, order, title, summary, {__VA_ARGS__}                      \
    }
