#include "wxshowcase/ui/demo_page.hpp"
#include "wxshowcase/ui/register_page.hpp"

#include <wx/aboutdlg.h>
#include <wx/artprov.h>
#include <wx/busyinfo.h>
#include <wx/log.h>
#include <wx/msgdlg.h>
#include <wx/notifmsg.h>
#include <wx/progdlg.h>
#include <wx/richmsgdlg.h>
#include <wx/tipdlg.h>
#include <wx/utils.h>

// The generic implementations; these headers rely on the ones above.
#include <wx/generic/aboutdlgg.h>
#include <wx/generic/msgdlgg.h>

#include <memory>

namespace {

using namespace wxshowcase;

const char* ButtonName(int id)
{
    switch (id) {
        case wxID_OK: return "OK";
        case wxID_CANCEL: return "Cancel";
        case wxID_YES: return "Yes";
        case wxID_NO: return "No";
        case wxID_HELP: return "Help";
        default: return "another button";
    }
}

// Tips for wxShowTip() usually come from a file (wxCreateFileTipProvider());
// deriving from wxTipProvider allows any other source.
class ShowcaseTips : public wxTipProvider {
public:
    ShowcaseTips() : wxTipProvider(0) {}

    wxString GetTip() override
    {
        static const char* const tips[] = {
            "Ctrl+K puts the focus in the search box above the list of pages.",
            "Every wxLogMessage() call of this program ends up in the Log pane.",
            "The panes of the main window can be dragged, floated and closed.",
        };
        return tips[m_currentTip++ % WXSIZEOF(tips)];
    }
};

class MessageDialogsPage : public ui::DemoPage {
public:
    explicit MessageDialogsPage(wxWindow* parent);

private:
    void RunProgress(bool generic);

    // A notification must outlive the function showing it to deliver events.
    std::unique_ptr<wxNotificationMessage> m_notification;
};

MessageDialogsPage::MessageDialogsPage(wxWindow* parent) : DemoPage(parent)
{
    const auto add = [](wxStaticBoxSizer* section, const wxString& label,
                            std::function<void()> action) {
        section->Add(ui::ActionButton(Box(section), label, std::move(action)), ui::Cell());
    };

    // --- Message boxes -----------------------------------------------------
    auto* boxes = AddSection("wxMessageBox() and wxMessageDialog", wxHORIZONTAL);
    add(boxes, "Information", [this] {
        wxMessageBox("The operation completed.", "wxMessageBox", wxOK | wxICON_INFORMATION, this);
    });
    add(boxes, "Question", [this] {
        const int answer = wxMessageBox("Do you want to save the changes?", "wxMessageBox",
                                        wxYES_NO | wxCANCEL | wxICON_QUESTION, this);
        wxLogMessage("wxMessageBox returned %s",
                     answer == wxYES ? "wxYES" : answer == wxNO ? "wxNO" : "wxCANCEL");
    });
    add(boxes, "Custom labels", [this] {
        wxMessageDialog dialog(this, "The document \"Report\" has unsaved changes.",
                               "wxMessageDialog",
                               wxYES_NO | wxCANCEL | wxHELP | wxICON_WARNING | wxNO_DEFAULT);
        // Verbs are clearer than Yes/No, and a second, smaller line of text
        // can give the details.
        dialog.SetYesNoCancelLabels("&Save", "&Discard", "&Keep Editing");
        dialog.SetExtendedMessage("If you discard them, they are lost for good.");
        wxLogMessage("The dialog was closed with %s", ButtonName(dialog.ShowModal()));
    });
    add(boxes, "Error", [this] {
        wxMessageBox("The file could not be opened.", "wxMessageBox", wxOK | wxICON_ERROR, this);
    });
    add(boxes, "Generic implementation", [this] {
        wxGenericMessageDialog dialog(this, "This one is implemented by wxWidgets itself and "
                                            "looks the same everywhere.",
                                      "wxGenericMessageDialog", wxOK | wxCANCEL | wxICON_EXCLAMATION);
        dialog.ShowModal();
    });

    // --- Rich message dialog ----------------------------------------------
    auto* rich = AddSection("wxRichMessageDialog", wxHORIZONTAL);
    add(rich, "Check box, details and footer", [this] {
        wxRichMessageDialog dialog(this, "An update is available. Install it now?",
                                   "wxRichMessageDialog", wxYES_NO | wxICON_QUESTION);
        dialog.ShowCheckBox("Don't ask me again");
        dialog.ShowDetailedText("Version 3.4.0 replaces 3.3.4.\n\nThe details are hidden until "
                                "the user asks for them.");
        dialog.SetFooterText("Updates are downloaded from the official server.");
        dialog.SetFooterIcon(wxICON_INFORMATION);
        const int answer = dialog.ShowModal();
        wxLogMessage("Answer: %s, check box %s", ButtonName(answer),
                     dialog.IsCheckBoxChecked() ? "checked" : "not checked");
    });

    // --- Progress and waiting ---------------------------------------------
    auto* waiting = AddSection("wxProgressDialog, wxBusyInfo and wxBusyCursor", wxHORIZONTAL);
    add(waiting, "Progress dialog", [this] { RunProgress(false); });
    add(waiting, "Generic progress dialog", [this] { RunProgress(true); });
    add(waiting, "Busy info", [this] {
        const wxWindowDisabler disableAll;
        const wxBusyInfo busy(wxBusyInfoFlags()
                                  .Parent(this)
                                  .Icon(wxArtProvider::GetIcon(wxART_FIND, wxART_OTHER,
                                                               FromDIP(wxSize(48, 48))))
                                  .Title("<b>Searching</b>")
                                  .Text("This window closes by itself in two seconds.")
                                  .Foreground(*wxWHITE)
                                  .Background(wxColour(44, 62, 80))
                                  .Transparency(4 * wxALPHA_OPAQUE / 5));
        for (int i = 0; i < 20; ++i) {
            wxMilliSleep(100);
            wxTheApp->Yield();
        }
    });
    add(waiting, "Busy cursor", [] {
        const wxBusyCursor busy;  // restored by the destructor
        wxMilliSleep(1500);
    });

    // --- Notifications -----------------------------------------------------
    auto* notes = AddSection("wxNotificationMessage: desktop notifications", wxHORIZONTAL);
    add(notes, "Simple", [this] {
        m_notification = std::make_unique<wxNotificationMessage>(
            "wxWidgets Showcase", "A notification shown by the desktop.", this,
            wxICON_INFORMATION);
        if (!m_notification->Show())
            wxLogMessage("Notifications are not available here.");
    });
    add(notes, "With actions", [this] {
        m_notification = std::make_unique<wxNotificationMessage>(
            "Download finished", "report.pdf was saved to your downloads.", this);
        m_notification->AddAction(wxID_OPEN, "Open");
        m_notification->AddAction(wxID_CLOSE, "Dismiss");
        m_notification->Bind(wxEVT_NOTIFICATION_MESSAGE_ACTION, [](wxCommandEvent& event) {
            wxLogMessage("Notification action: %s",
                         event.GetId() == wxID_OPEN ? "Open" : "Dismiss");
        });
        m_notification->Bind(wxEVT_NOTIFICATION_MESSAGE_CLICK,
                             [](wxCommandEvent&) { wxLogMessage("Notification clicked"); });
        m_notification->Bind(wxEVT_NOTIFICATION_MESSAGE_DISMISSED,
                             [](wxCommandEvent&) { wxLogMessage("Notification dismissed"); });
        if (!m_notification->Show(wxNotificationMessage::Timeout_Never))
            wxLogMessage("Notifications are not available here.");
    });

    // --- About and tips ----------------------------------------------------
    auto* about = AddSection("wxAboutBox() and wxShowTip()", wxHORIZONTAL);
    const auto describe = [] {
        wxAboutDialogInfo info;
        info.SetName("Example Program");
        info.SetVersion("2.1", "Version 2.1 (build 1234)");
        info.SetDescription("wxAboutDialogInfo collects what the about box shows.");
        info.SetCopyright("(C) 2026 The Example Authors");
        info.SetWebSite("https://www.wxwidgets.org");
        info.AddDeveloper("First Developer");
        info.AddDeveloper("Second Developer");
        info.AddDocWriter("A Technical Writer");
        info.AddArtist("An Icon Designer");
        info.AddTranslator("A Translator");
        info.SetLicence("Permission is granted to use this example for any purpose.");
        return info;
    };
    add(about, "Native about box", [this, describe] { wxAboutBox(describe(), this); });
    add(about, "Generic about box", [this, describe] { wxGenericAboutBox(describe(), this); });
    add(about, "Tip of the day", [this] {
        ShowcaseTips tips;
        const bool showAgain = wxShowTip(this, &tips, true);
        wxLogMessage("\"Show tips at startup\" is %s", showAgain ? "checked" : "not checked");
    });
    add(about, "wxWidgets build information", [this] { wxInfoMessageBox(this); });
}

void MessageDialogsPage::RunProgress(bool generic)
{
    const int count = 60;
    const int style = wxPD_APP_MODAL | wxPD_AUTO_HIDE | wxPD_CAN_ABORT | wxPD_CAN_SKIP |
                      wxPD_ELAPSED_TIME | wxPD_ESTIMATED_TIME | wxPD_REMAINING_TIME | wxPD_SMOOTH;
    std::unique_ptr<wxGenericProgressDialog> dialog;
    if (generic)
        dialog = std::make_unique<wxGenericProgressDialog>("wxGenericProgressDialog",
                                                           "Preparing...", count, this, style);
    else
        dialog = std::make_unique<wxProgressDialog>("wxProgressDialog", "Preparing...", count,
                                                    this, style);

    for (int i = 1; i <= count; ++i) {
        wxMilliSleep(50);
        bool skip = false;
        // Update() returns false when the user pressed Cancel.
        if (!dialog->Update(i, wxString::Format("Processing item %d of %d", i, count), &skip)) {
            wxLogMessage("Cancelled at item %d", i);
            return;
        }
        if (skip) {
            wxLogMessage("Skip pressed at item %d: jumping ahead by 10", i);
            i = wxMin(i + 10, count - 1);
        }
    }
    wxLogMessage("The progress dialog ran to completion.");
}

WXSHOWCASE_PAGE(MessageDialogsPage, core::category::kDialogs, 10,
                "Messages, progress and notifications",
                "Ways of telling the user something: message boxes with custom button labels, "
                "the rich message dialog, progress dialogs, busy indicators, desktop "
                "notifications, the about box and tips.",
                "wxMessageDialog", "wxGenericMessageDialog", "wxRichMessageDialog",
                "wxProgressDialog", "wxGenericProgressDialog", "wxBusyInfo", "wxBusyInfoFlags",
                "wxBusyCursor", "wxWindowDisabler", "wxNotificationMessage",
                "wxAboutDialogInfo", "wxTipProvider");

}  // namespace
