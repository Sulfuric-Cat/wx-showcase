#include "wxshowcase/core/page_registry.hpp"

#include <catch2/catch_test_macros.hpp>

#include <string>
#include <vector>

using wxshowcase::core::CategoryRank;
using wxshowcase::core::Matches;
using wxshowcase::core::PageInfo;
using wxshowcase::core::PageRegistry;
namespace category = wxshowcase::core::category;

namespace {

PageInfo MakePage(const char* pageCategory, int order, const char* title,
                  const char* summary = "", std::vector<wxString> classes = {})
{
    PageInfo info;
    info.category = pageCategory;
    info.order = order;
    info.title = title;
    info.summary = summary;
    info.classes = std::move(classes);
    return info;
}

std::vector<std::string> Titles(const std::vector<const PageInfo*>& pages)
{
    std::vector<std::string> titles;
    for (const PageInfo* page : pages)
        titles.push_back(page->title.ToStdString());
    return titles;
}

// A registry with a few pages added in an order that differs from the one
// they are expected to come out in.
PageRegistry MakeRegistry()
{
    PageRegistry registry;
    registry.Add(MakePage(category::kGraphics, 20, "Images", "Loading and scaling pictures.",
                          {"wxImage", "wxBitmap"}));
    registry.Add(MakePage(category::kControls, 20, "Text", "Entering text.",
                          {"wxTextCtrl", "wxSearchCtrl"}));
    registry.Add(MakePage(category::kGraphics, 10, "Device contexts", "Classic drawing.",
                          {"wxDC", "wxPen"}));
    registry.Add(MakePage(category::kControls, 10, "Buttons", "Push buttons and check boxes.",
                          {"wxButton", "wxCheckBox", "wxBitmapButton"}));
    return registry;
}

}  // namespace

TEST_CASE("categories are ranked in navigation order", "[registry]")
{
    CHECK(CategoryRank(category::kControls) == 0);
    CHECK(CategoryRank(category::kControls) < CategoryRank(category::kLayout));
    CHECK(CategoryRank(category::kGraphics) < CategoryRank(category::kConcurrency));

    SECTION("unknown categories come after all the known ones")
    {
        CHECK(CategoryRank("No such category") > CategoryRank(category::kConcurrency));
        CHECK(CategoryRank("No such category") == CategoryRank("Another unknown one"));
    }
}

TEST_CASE("pages can be added once", "[registry]")
{
    PageRegistry registry;
    REQUIRE(registry.Count() == 0);

    CHECK(registry.Add(MakePage(category::kControls, 1, "Buttons")));
    CHECK(registry.Count() == 1);

    SECTION("a title that is already taken is refused, whatever its case")
    {
        CHECK_FALSE(registry.Add(MakePage(category::kLayout, 1, "Buttons")));
        CHECK_FALSE(registry.Add(MakePage(category::kLayout, 1, "BUTTONS")));
        CHECK(registry.Count() == 1);
    }

    SECTION("a page needs a title")
    {
        CHECK_FALSE(registry.Add(MakePage(category::kControls, 2, "")));
        CHECK(registry.Count() == 1);
    }
}

TEST_CASE("pages are sorted by category, then order, then title", "[registry]")
{
    PageRegistry registry = MakeRegistry();
    CHECK(Titles(registry.All()) ==
          std::vector<std::string>{"Buttons", "Text", "Device contexts", "Images"});

    SECTION("the title decides between pages with the same order")
    {
        registry.Add(MakePage(category::kControls, 10, "Animations"));
        CHECK(Titles(registry.All()).front() == "Animations");
    }

    SECTION("pages of unknown categories come last, grouped by category name")
    {
        registry.Add(MakePage("Zebra", 1, "Stripes"));
        registry.Add(MakePage("Aardvark", 1, "Ants"));
        const std::vector<std::string> titles = Titles(registry.All());
        REQUIRE(titles.size() == 6);
        CHECK(titles[4] == "Ants");
        CHECK(titles[5] == "Stripes");
    }
}

TEST_CASE("categories are listed once each, in navigation order", "[registry]")
{
    const PageRegistry registry = MakeRegistry();
    const std::vector<wxString> categories = registry.Categories();
    REQUIRE(categories.size() == 2);
    CHECK(categories[0] == category::kControls);
    CHECK(categories[1] == category::kGraphics);

    CHECK(PageRegistry().Categories().empty());
}

TEST_CASE("class names are collected without duplicates", "[registry]")
{
    PageRegistry registry = MakeRegistry();
    registry.Add(MakePage(category::kData, 1, "Lists", "", {"wxButton", "wxListCtrl"}));

    const std::vector<wxString> classes = registry.Classes();
    CHECK(classes.size() == 10);  // wxButton is counted once
    CHECK(classes.front() == "wxBitmap");
    CHECK(classes.back() == "wxTextCtrl");
}

TEST_CASE("filtering matches every word of the query", "[registry]")
{
    const PageRegistry registry = MakeRegistry();

    SECTION("an empty or blank query matches everything")
    {
        CHECK(registry.Filter("").size() == 4);
        CHECK(registry.Filter("   \t ").size() == 4);
    }

    SECTION("the title, category, summary and class names are searched")
    {
        CHECK(Titles(registry.Filter("buttons")) == std::vector<std::string>{"Buttons"});
        CHECK(Titles(registry.Filter("graphics")) ==
              std::vector<std::string>{"Device contexts", "Images"});
        CHECK(Titles(registry.Filter("scaling")) == std::vector<std::string>{"Images"});
        CHECK(Titles(registry.Filter("wxSearchCtrl")) == std::vector<std::string>{"Text"});
    }

    SECTION("matching ignores case and accepts parts of words")
    {
        CHECK(Titles(registry.Filter("WXBITMAP")) == std::vector<std::string>{"Buttons", "Images"});
        CHECK(Titles(registry.Filter("butt")) == std::vector<std::string>{"Buttons"});
    }

    SECTION("all the words have to match, in any order")
    {
        CHECK(Titles(registry.Filter("controls text")) == std::vector<std::string>{"Text"});
        CHECK(Titles(registry.Filter("wxpen graphics")) ==
              std::vector<std::string>{"Device contexts"});
        CHECK(registry.Filter("buttons graphics").empty());
    }

    SECTION("the result keeps the navigation order")
    {
        CHECK(Titles(registry.Filter("wx")) ==
              std::vector<std::string>{"Buttons", "Text", "Device contexts", "Images"});
    }
}

TEST_CASE("a single page can be tested against a query", "[registry]")
{
    const PageInfo page = MakePage(category::kControls, 1, "Buttons", "Things to click.",
                                   {"wxButton"});
    CHECK(Matches(page, "click"));
    CHECK(Matches(page, "CONTROLS wxbutton"));
    CHECK_FALSE(Matches(page, "slider"));
}

TEST_CASE("pages are found by title", "[registry]")
{
    const PageRegistry registry = MakeRegistry();

    SECTION("exactly, or ignoring case")
    {
        REQUIRE(registry.Find("Images") != nullptr);
        CHECK(registry.Find("Images")->order == 20);
        REQUIRE(registry.Find("device CONTEXTS") != nullptr);
        CHECK(registry.Find("device CONTEXTS")->title == "Device contexts");
    }

    SECTION("by a prefix, as long as it identifies one page")
    {
        REQUIRE(registry.Find("Dev") != nullptr);
        CHECK(registry.Find("Dev")->title == "Device contexts");
        REQUIRE(registry.Find("t") != nullptr);
        CHECK(registry.Find("t")->title == "Text");
    }

    SECTION("not at all when the title is unknown, ambiguous or empty")
    {
        CHECK(registry.Find("Sliders") == nullptr);
        CHECK(registry.Find("") == nullptr);

        PageRegistry ambiguous = MakeRegistry();
        ambiguous.Add(MakePage(category::kControls, 30, "Text styles"));
        // "Text" is an exact title, "Tex" could be either page.
        CHECK(ambiguous.Find("Text") != nullptr);
        CHECK(ambiguous.Find("Tex") == nullptr);
    }
}

TEST_CASE("the global registry is a single object", "[registry]")
{
    CHECK(&PageRegistry::Global() == &PageRegistry::Global());
}
