#pragma once

#include "wxshowcase/core/page_registry.hpp"

#include <wx/aui/framemanager.h>
#include <wx/frame.h>
#include <wx/timer.h>
#include <wx/treebase.h>

#include <map>
#include <vector>

class wxLog;
class wxSearchCtrl;
class wxSimplebook;
class wxStaticText;
class wxTextCtrl;
class wxTreeCtrl;
class wxTreeEvent;

namespace wxshowcase::app {

// The main window: a navigation tree on the left, the selected demo page in
// the middle and the log at the bottom, laid out by wxAuiManager.
class MainFrame : public wxFrame {
public:
    MainFrame();
    ~MainFrame() override;

    // Shows the page with the given title (or unique title prefix).
    bool ShowPage(const wxString& title);
    void ShowFirstPage();

    // Visits all pages, announcing each one on the standard output and, where
    // the platform allows it, saving a screenshot of it, then closes.
    void StartTour(const wxString& directory);

private:
    void CreateMenus();
    void CreateTools();
    void CreatePanes();

    void PopulateTree(const wxString& filter);
    void SelectInTree(const core::PageInfo* info);
    void Display(const core::PageInfo* info);
    void WrapSummary();
    void Step(int delta);
    void SaveScreenshot();
    void ChooseAppearance(const wxString& name);
    void ResetLayout();

    void OnTreeSelection(wxTreeEvent& event);
    void OnTourTimer(wxTimerEvent& event);
    void OnClose(wxCloseEvent& event);
    void OnAbout(wxCommandEvent& event);

    wxAuiManager m_aui;
    wxSearchCtrl* m_search = nullptr;
    wxTreeCtrl* m_tree = nullptr;
    wxSimplebook* m_book = nullptr;
    wxStaticText* m_title = nullptr;
    wxStaticText* m_summary = nullptr;
    wxStaticText* m_classes = nullptr;
    wxTextCtrl* m_log = nullptr;
    wxLog* m_previousLog = nullptr;
    wxString m_defaultLayout;
    int m_summaryWidth = -1;

    const core::PageInfo* m_current = nullptr;
    std::map<const core::PageInfo*, wxTreeItemId> m_treeItems;
    std::map<const core::PageInfo*, size_t> m_bookPages;

    wxTimer m_tourTimer;
    wxString m_tourDir;
    std::vector<const core::PageInfo*> m_tourPages;
    size_t m_tourIndex = 0;
    bool m_tourShown = false;
};

}  // namespace wxshowcase::app
