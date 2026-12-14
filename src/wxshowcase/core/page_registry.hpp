// The catalogue of demo pages.
//
// This part of the program has no GUI dependency (it only needs wxBase), which
// is what allows tests/ to exercise it without a display.
#pragma once

#include <wx/string.h>

#include <functional>
#include <vector>

class wxWindow;

namespace wxshowcase::core {

// Names of the categories, in the order they appear in the navigation tree.
namespace category {
inline constexpr char kControls[] = "Controls";
inline constexpr char kLayout[] = "Containers & Layout";
inline constexpr char kData[] = "Lists, Trees & Grids";
inline constexpr char kDialogs[] = "Dialogs";
inline constexpr char kGraphics[] = "Graphics";
inline constexpr char kFrameworks[] = "Frameworks";
inline constexpr char kEvents[] = "Events & Input";
inline constexpr char kDesktop[] = "Windows & Desktop";
inline constexpr char kBase[] = "Base (non-GUI)";
inline constexpr char kConcurrency[] = "Threads & Network";
}  // namespace category

// Returns the position of a category in the navigation tree; categories that
// are not in the list above sort after all the known ones.
int CategoryRank(const wxString& name);

struct PageInfo {
    wxString category;              // one of category::k...
    int order = 0;                  // position inside the category
    wxString title;                 // unique, shown in the tree
    wxString summary;               // one or two sentences
    std::vector<wxString> classes;  // wx classes shown, used by the search box
    std::function<wxWindow*(wxWindow* parent)> create;
};

class PageRegistry {
public:
    // The registry the pages add themselves to during static initialisation.
    static PageRegistry& Global();

    // Adds a page. Returns false, leaving the registry unchanged, if the
    // title is empty or already taken.
    bool Add(PageInfo info);

    std::size_t Count() const { return m_pages.size(); }

    // All pages sorted by category rank, then order, then title.
    std::vector<const PageInfo*> All() const;

    // The pages matching every whitespace-separated word of the query, in the
    // same order as All(). Matching ignores case and looks at the title,
    // category, summary and class names. An empty query matches everything.
    std::vector<const PageInfo*> Filter(const wxString& query) const;

    // Exact title match first, then case-insensitive, then unique prefix.
    const PageInfo* Find(const wxString& title) const;

    // Categories that have at least one page, in navigation order.
    std::vector<wxString> Categories() const;

    // All distinct class names in alphabetical order.
    std::vector<wxString> Classes() const;

private:
    std::vector<PageInfo> m_pages;
};

// Whether a page matches a query, see PageRegistry::Filter().
bool Matches(const PageInfo& page, const wxString& query);

}  // namespace wxshowcase::core
