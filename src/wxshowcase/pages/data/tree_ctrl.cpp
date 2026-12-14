#include "wxshowcase/ui/demo_page.hpp"
#include "wxshowcase/ui/register_page.hpp"

#include <wx/artprov.h>
#include <wx/log.h>
#include <wx/menu.h>
#include <wx/treectrl.h>
#include <wx/treelist.h>

namespace {

using namespace wxshowcase;

enum { Image_Folder, Image_FolderOpen, Image_File };

wxVector<wxBitmapBundle> TreeImages()
{
    wxVector<wxBitmapBundle> images;
    for (const char* id : {wxART_FOLDER, wxART_FOLDER_OPEN, wxART_NORMAL_FILE})
        images.push_back(wxArtProvider::GetBitmapBundle(id, wxART_LIST));
    return images;
}

class TreeCtrlPage : public wxPanel {
public:
    explicit TreeCtrlPage(wxWindow* parent);

private:
    wxTreeItemId AddFolder(const wxTreeItemId& parent, const wxString& name);
    wxTreeItemId AddFile(const wxTreeItemId& parent, const wxString& name);
    wxTreeItemId CopySubtree(const wxTreeItemId& source, const wxTreeItemId& newParent);
    void ShowContextMenu(const wxTreeItemId& item);
    void FillTreeList();

    wxTreeCtrl* m_tree = nullptr;
    wxTreeListCtrl* m_treeList = nullptr;
    wxTreeItemId m_dragged;
};

TreeCtrlPage::TreeCtrlPage(wxWindow* parent) : wxPanel(parent)
{
    // --- wxTreeCtrl --------------------------------------------------------
    auto* left = new wxStaticBoxSizer(wxVERTICAL, this, "wxTreeCtrl");
    m_tree = new wxTreeCtrl(left->GetStaticBox(), wxID_ANY, wxDefaultPosition, wxDefaultSize,
                            wxTR_DEFAULT_STYLE | wxTR_EDIT_LABELS);
    m_tree->SetImages(TreeImages());

    const wxTreeItemId root = AddFolder(wxTreeItemId(), "project");
    const wxTreeItemId cmake = AddFolder(root, "cmake");
    AddFile(cmake, "WxWidgets.cmake");
    AddFile(cmake, "Glad.cmake");
    AddFile(cmake, "Glfw.cmake");
    const wxTreeItemId src = AddFolder(root, "src");
    const wxTreeItemId app = AddFolder(src, "app");
    AddFile(app, "main.cpp");
    AddFile(app, "main_frame.cpp");
    const wxTreeItemId pages = AddFolder(src, "pages");
    AddFile(pages, "tree_ctrl.cpp");
    AddFolder(root, "tests");
    const wxTreeItemId readme = AddFile(root, "README.md");
    m_tree->SetItemBold(readme);
    m_tree->ExpandAll();

    left->Add(m_tree, ui::Fill(1));
    left->Add(ui::Note(left->GetStaticBox(),
                       "Right-click for a menu, press F2 or click twice to rename,\n"
                       "drag an item onto a folder to move it."),
              wxSizerFlags().Border(wxLEFT | wxRIGHT | wxBOTTOM));

    m_tree->Bind(wxEVT_TREE_SEL_CHANGED, [this](wxTreeEvent& event) {
        if (event.GetItem().IsOk())
            wxLogMessage("wxEVT_TREE_SEL_CHANGED: \"%s\"", m_tree->GetItemText(event.GetItem()));
    });
    m_tree->Bind(wxEVT_TREE_ITEM_ACTIVATED, [this](wxTreeEvent& event) {
        wxLogMessage("wxEVT_TREE_ITEM_ACTIVATED: \"%s\"", m_tree->GetItemText(event.GetItem()));
        event.Skip();
    });
    m_tree->Bind(wxEVT_TREE_END_LABEL_EDIT, [](wxTreeEvent& event) {
        if (event.IsEditCancelled())
            return;
        if (event.GetLabel().empty()) {
            wxLogMessage("An empty name is not accepted: the edit is vetoed.");
            event.Veto();
        } else {
            wxLogMessage("wxEVT_TREE_END_LABEL_EDIT: renamed to \"%s\"", event.GetLabel());
        }
    });
    m_tree->Bind(wxEVT_TREE_ITEM_MENU,
                 [this](wxTreeEvent& event) { ShowContextMenu(event.GetItem()); });

    // Drag and drop inside the tree: the control only reports the start and
    // the end of the drag, moving the items is up to the program.
    m_tree->Bind(wxEVT_TREE_BEGIN_DRAG, [this](wxTreeEvent& event) {
        if (event.GetItem() != m_tree->GetRootItem()) {
            m_dragged = event.GetItem();
            event.Allow();
        }
    });
    m_tree->Bind(wxEVT_TREE_END_DRAG, [this](wxTreeEvent& event) {
        const wxTreeItemId source = m_dragged;
        wxTreeItemId target = event.GetItem();
        m_dragged.Unset();
        if (!source.IsOk() || !target.IsOk())
            return;
        if (m_tree->GetItemImage(target) == Image_File)
            target = m_tree->GetItemParent(target);
        // A folder cannot be moved into itself or one of its descendants.
        for (wxTreeItemId item = target; item.IsOk(); item = m_tree->GetItemParent(item)) {
            if (item == source)
                return;
        }
        wxLogMessage("Moved \"%s\" to \"%s\"", m_tree->GetItemText(source),
                     m_tree->GetItemText(target));
        const wxTreeItemId copy = CopySubtree(source, target);
        m_tree->Delete(source);
        m_tree->Expand(target);
        m_tree->SelectItem(copy);
    });

    // --- wxTreeListCtrl ----------------------------------------------------
    auto* right = new wxStaticBoxSizer(wxVERTICAL, this,
                                       "wxTreeListCtrl: a tree with columns and check boxes");
    m_treeList = new wxTreeListCtrl(right->GetStaticBox(), wxID_ANY, wxDefaultPosition,
                                    wxDefaultSize, wxTL_CHECKBOX | wxTL_3STATE);
    FillTreeList();
    right->Add(m_treeList, ui::Fill(1));
    right->Add(ui::Note(right->GetStaticBox(),
                        "Checking a folder checks its contents; a folder with a\n"
                        "partly checked content shows the third state."),
               wxSizerFlags().Border(wxLEFT | wxRIGHT | wxBOTTOM));

    m_treeList->Bind(wxEVT_TREELIST_ITEM_CHECKED, [this](wxTreeListEvent& event) {
        const wxTreeListItem item = event.GetItem();
        // wxTreeListCtrl has helpers for the usual "check box tree" logic.
        m_treeList->CheckItemRecursively(item, m_treeList->GetCheckedState(item));
        m_treeList->UpdateItemParentStateRecursively(item);
        wxLogMessage("wxEVT_TREELIST_ITEM_CHECKED: \"%s\"", m_treeList->GetItemText(item));
    });

    auto* sizer = new wxBoxSizer(wxHORIZONTAL);
    sizer->Add(left, ui::Fill(2));
    sizer->Add(right, ui::Fill(3));
    SetSizer(sizer);
}

wxTreeItemId TreeCtrlPage::AddFolder(const wxTreeItemId& parent, const wxString& name)
{
    const wxTreeItemId item = parent.IsOk() ? m_tree->AppendItem(parent, name, Image_Folder)
                                            : m_tree->AddRoot(name, Image_Folder);
    // A different image while the folder is expanded.
    m_tree->SetItemImage(item, Image_FolderOpen, wxTreeItemIcon_Expanded);
    return item;
}

wxTreeItemId TreeCtrlPage::AddFile(const wxTreeItemId& parent, const wxString& name)
{
    return m_tree->AppendItem(parent, name, Image_File);
}

wxTreeItemId TreeCtrlPage::CopySubtree(const wxTreeItemId& source, const wxTreeItemId& newParent)
{
    const wxTreeItemId copy = m_tree->GetItemImage(source) == Image_File
                                  ? AddFile(newParent, m_tree->GetItemText(source))
                                  : AddFolder(newParent, m_tree->GetItemText(source));
    m_tree->SetItemBold(copy, m_tree->IsBold(source));

    wxTreeItemIdValue cookie;
    for (wxTreeItemId child = m_tree->GetFirstChild(source, cookie); child.IsOk();
         child = m_tree->GetNextChild(source, cookie))
        CopySubtree(child, copy);
    if (m_tree->IsExpanded(source))
        m_tree->Expand(copy);
    return copy;
}

void TreeCtrlPage::ShowContextMenu(const wxTreeItemId& item)
{
    if (!item.IsOk())
        return;
    enum { ID_NewFile = wxID_HIGHEST + 1, ID_NewFolder, ID_Rename, ID_Sort };
    const bool isFolder = m_tree->GetItemImage(item) != Image_File;

    wxMenu menu;
    menu.Append(ID_NewFile, "New &File")->Enable(isFolder);
    menu.Append(ID_NewFolder, "New F&older")->Enable(isFolder);
    menu.Append(ID_Sort, "&Sort Children")->Enable(isFolder);
    menu.AppendSeparator();
    menu.Append(ID_Rename, "&Rename");
    menu.Append(wxID_DELETE)->Enable(item != m_tree->GetRootItem());

    // GetPopupMenuSelectionFromUser() shows the menu and returns the chosen
    // ID directly, without going through an event handler.
    switch (m_tree->GetPopupMenuSelectionFromUser(menu)) {
        case ID_NewFile:
            m_tree->EditLabel(AddFile(item, "untitled.cpp"));
            m_tree->Expand(item);
            break;
        case ID_NewFolder:
            m_tree->Expand(item);
            m_tree->EditLabel(AddFolder(item, "new folder"));
            break;
        case ID_Sort:
            m_tree->SortChildren(item);
            break;
        case ID_Rename:
            m_tree->EditLabel(item);
            break;
        case wxID_DELETE:
            wxLogMessage("Deleted \"%s\"", m_tree->GetItemText(item));
            m_tree->Delete(item);
            break;
        default:
            break;
    }
}

void TreeCtrlPage::FillTreeList()
{
    m_treeList->SetImages(TreeImages());
    m_treeList->AppendColumn("Component", FromDIP(220), wxALIGN_LEFT,
                             wxCOL_RESIZABLE | wxCOL_SORTABLE);
    m_treeList->AppendColumn("Library", FromDIP(90), wxALIGN_LEFT,
                             wxCOL_RESIZABLE | wxCOL_SORTABLE);
    m_treeList->AppendColumn("Size", FromDIP(80), wxALIGN_RIGHT, wxCOL_RESIZABLE);

    struct Row {
        const char* group;
        const char* name;
        const char* library;
        const char* size;
    };
    const Row rows[] = {
        {"Core", "Windows and controls", "core", "9.4 MB"},
        {"Core", "Strings, files, streams", "base", "3.1 MB"},
        {"Core", "Sockets and web requests", "net", "0.6 MB"},
        {"Advanced UI", "Docking panes", "aui", "1.2 MB"},
        {"Advanced UI", "Ribbon bar", "ribbon", "0.7 MB"},
        {"Advanced UI", "Property grid", "propgrid", "1.4 MB"},
        {"Text", "Rich text editor", "richtext", "2.8 MB"},
        {"Text", "Code editor (Scintilla)", "stc", "4.9 MB"},
        {"Text", "HTML rendering", "html", "1.1 MB"},
        {"Media", "OpenGL canvas", "gl", "0.2 MB"},
        {"Media", "Web view", "webview", "0.5 MB"},
        {"Media", "Audio and video", "media", "0.3 MB"},
    };

    wxTreeListItem group;
    wxString groupName;
    for (const Row& row : rows) {
        if (groupName != row.group) {
            groupName = row.group;
            group = m_treeList->AppendItem(m_treeList->GetRootItem(), groupName, Image_Folder,
                                           Image_FolderOpen);
        }
        const wxTreeListItem item = m_treeList->AppendItem(group, row.name, Image_File);
        m_treeList->SetItemText(item, 1, row.library);
        m_treeList->SetItemText(item, 2, row.size);
        if (groupName == "Core")
            m_treeList->CheckItem(item);
    }
    for (wxTreeListItem item = m_treeList->GetFirstItem(); item.IsOk();
         item = m_treeList->GetNextSibling(item)) {
        m_treeList->Expand(item);
        m_treeList->UpdateItemParentStateRecursively(m_treeList->GetFirstChild(item));
    }
}

WXSHOWCASE_PAGE(TreeCtrlPage, core::category::kData, 20, "wxTreeCtrl and wxTreeListCtrl",
                "A tree with images, in-place renaming, a context menu and drag and drop, next "
                "to the multi-column tree with three-state check boxes.",
                "wxTreeCtrl", "wxTreeEvent", "wxTreeItemId", "wxTreeListCtrl", "wxTreeListEvent");

}  // namespace
