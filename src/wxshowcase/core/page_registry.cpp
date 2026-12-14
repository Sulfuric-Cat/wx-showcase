#include "wxshowcase/core/page_registry.hpp"

#include <wx/tokenzr.h>

#include <algorithm>
#include <iterator>
#include <set>

namespace wxshowcase::core {

namespace {

const char* const kCategoryOrder[] = {
    category::kControls, category::kLayout,     category::kData,   category::kDialogs,
    category::kGraphics, category::kFrameworks, category::kEvents, category::kDesktop,
    category::kBase,     category::kConcurrency,
};

bool Less(const PageInfo* a, const PageInfo* b)
{
    const int rankA = CategoryRank(a->category);
    const int rankB = CategoryRank(b->category);
    if (rankA != rankB)
        return rankA < rankB;
    if (a->category != b->category)  // two unknown categories
        return a->category < b->category;
    if (a->order != b->order)
        return a->order < b->order;
    return a->title.CmpNoCase(b->title) < 0;
}

}  // namespace

int CategoryRank(const wxString& name)
{
    const auto it = std::find_if(std::begin(kCategoryOrder), std::end(kCategoryOrder),
                                 [&name](const char* known) { return name == known; });
    return static_cast<int>(std::distance(std::begin(kCategoryOrder), it));
}

PageRegistry& PageRegistry::Global()
{
    // A function-local static is initialised on first use, so pages can
    // register from their own static initialisers in any order.
    static PageRegistry registry;
    return registry;
}

bool PageRegistry::Add(PageInfo info)
{
    if (info.title.empty())
        return false;
    for (const PageInfo& page : m_pages) {
        if (page.title.IsSameAs(info.title, false))
            return false;
    }
    m_pages.push_back(std::move(info));
    return true;
}

std::vector<const PageInfo*> PageRegistry::All() const
{
    std::vector<const PageInfo*> pages;
    pages.reserve(m_pages.size());
    for (const PageInfo& page : m_pages)
        pages.push_back(&page);
    std::sort(pages.begin(), pages.end(), Less);
    return pages;
}

std::vector<const PageInfo*> PageRegistry::Filter(const wxString& query) const
{
    std::vector<const PageInfo*> pages = All();
    pages.erase(std::remove_if(pages.begin(), pages.end(),
                               [&query](const PageInfo* page) { return !Matches(*page, query); }),
                pages.end());
    return pages;
}

const PageInfo* PageRegistry::Find(const wxString& title) const
{
    for (const PageInfo& page : m_pages) {
        if (page.title == title)
            return &page;
    }
    for (const PageInfo& page : m_pages) {
        if (page.title.IsSameAs(title, false))
            return &page;
    }
    if (title.empty())
        return nullptr;

    const PageInfo* found = nullptr;
    const wxString prefix = title.Lower();
    for (const PageInfo& page : m_pages) {
        if (page.title.Lower().StartsWith(prefix)) {
            if (found)
                return nullptr;  // ambiguous
            found = &page;
        }
    }
    return found;
}

std::vector<wxString> PageRegistry::Categories() const
{
    std::vector<wxString> categories;
    for (const PageInfo* page : All()) {
        if (categories.empty() || categories.back() != page->category)
            categories.push_back(page->category);
    }
    return categories;
}

std::vector<wxString> PageRegistry::Classes() const
{
    std::set<wxString> classes;
    for (const PageInfo& page : m_pages)
        classes.insert(page.classes.begin(), page.classes.end());
    return {classes.begin(), classes.end()};
}

bool Matches(const PageInfo& page, const wxString& query)
{
    wxString haystack = page.title + '\n' + page.category + '\n' + page.summary;
    for (const wxString& name : page.classes)
        haystack += '\n' + name;
    haystack.MakeLower();

    wxStringTokenizer words(query.Lower(), " \t\r\n", wxTOKEN_STRTOK);
    while (words.HasMoreTokens()) {
        if (haystack.find(words.GetNextToken()) == wxString::npos)
            return false;
    }
    return true;
}

}  // namespace wxshowcase::core
