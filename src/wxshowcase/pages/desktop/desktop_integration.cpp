#include "wxshowcase/ui/demo_page.hpp"
#include "wxshowcase/ui/register_page.hpp"

#include <wx/checkbox.h>
#include <wx/log.h>
#include <wx/menu.h>
#include <wx/mimetype.h>
#include <wx/power.h>
#include <wx/snglinst.h>
#include <wx/taskbar.h>
#include <wx/toplevel.h>
#include <wx/utils.h>

#if wxUSE_SECRETSTORE
#include <wx/secretstore.h>
#endif

#include <memory>

namespace {

using namespace wxshowcase;

#if wxUSE_TASKBARICON
// An icon in the notification area (system tray) with a menu.
class TrayIcon : public wxTaskBarIcon {
public:
    explicit TrayIcon(wxWindow* window) : m_window(window)
    {
        Bind(wxEVT_TASKBAR_LEFT_DCLICK, [this](wxTaskBarIconEvent&) { ShowWindow(); });
    }

protected:
    // Called each time the menu is needed; wxWidgets deletes it afterwards.
    wxMenu* CreatePopupMenu() override
    {
        auto* menu = new wxMenu;
        menu->Append(wxID_OPEN, "Show the main window");
        menu->Append(wxID_ABOUT, "Write a line to the log");
        menu->Bind(wxEVT_MENU, [this](wxCommandEvent&) { ShowWindow(); }, wxID_OPEN);
        menu->Bind(wxEVT_MENU, [](wxCommandEvent&) {
            wxLogMessage("Chosen from the menu of the notification area icon");
        }, wxID_ABOUT);
        return menu;
    }

private:
    void ShowWindow()
    {
        if (auto* frame = wxDynamicCast(wxGetTopLevelParent(m_window), wxTopLevelWindow)) {
            frame->Iconize(false);
            frame->Raise();
        }
    }

    wxWindow* m_window;
};
#endif  // wxUSE_TASKBARICON

class DesktopPage : public ui::DemoPage {
public:
    explicit DesktopPage(wxWindow* parent);

private:
#if wxUSE_TASKBARICON
    std::unique_ptr<TrayIcon> m_tray;
#endif
    std::unique_ptr<wxPowerResourceBlocker> m_keepAwake;
    std::unique_ptr<wxSingleInstanceChecker> m_instance;
};

DesktopPage::DesktopPage(wxWindow* parent) : DemoPage(parent)
{
    // --- Notification area -------------------------------------------------
    auto* tray = AddSection("wxTaskBarIcon", wxHORIZONTAL);
#if wxUSE_TASKBARICON
    auto* show = new wxCheckBox(Box(tray), wxID_ANY, "Show an icon in the notification area");
    show->Bind(wxEVT_CHECKBOX, [this, show](wxCommandEvent& event) {
        if (!event.IsChecked()) {
            m_tray.reset();
            return;
        }
        if (!wxTaskBarIcon::IsAvailable()) {
            wxLogMessage("This desktop has no notification area.");
            show->SetValue(false);
            return;
        }
        m_tray = std::make_unique<TrayIcon>(this);
        const wxBitmapBundle icon =
            wxBitmapBundle::FromSVGFile(ui::DataPath("images/logo.svg"), wxSize(32, 32));
        if (!m_tray->SetIcon(icon, "wxWidgets Showcase")) {
            wxLogMessage("The icon could not be shown.");
            m_tray.reset();
            show->SetValue(false);
        }
    });
    tray->Add(show, ui::Cell());
    tray->Add(ui::Note(Box(tray), "Right-click the icon for its menu, double-click to raise "
                                  "the window."),
              ui::Cell());
#else
    tray->Add(ui::Note(Box(tray), "Not available in this build (wxUSE_TASKBARICON)."), ui::Cell());
#endif

    // --- Other applications ------------------------------------------------
    auto* launch = AddSection("Starting the user's applications", wxHORIZONTAL);
    launch->Add(ui::ActionButton(Box(launch), "Open wxwidgets.org in the browser", [] {
                    if (!wxLaunchDefaultBrowser("https://www.wxwidgets.org"))
                        wxLogMessage("No web browser could be started.");
                }),
                ui::Cell());
    launch->Add(ui::ActionButton(Box(launch), "Open the logo in its default application", [] {
                    if (!wxLaunchDefaultApplication(ui::DataPath("images/logo.svg")))
                        wxLogMessage("No application is associated with SVG files.");
                }),
                ui::Cell());
    launch->Add(ui::ActionButton(Box(launch), "Open the data folder", [] {
                    wxLaunchDefaultApplication(ui::DataDir());
                }),
                ui::Cell());

    // --- File types --------------------------------------------------------
    auto* mime = AddSection("wxMimeTypesManager: what the system knows about a file type");
    auto* mimeRow = new wxBoxSizer(wxHORIZONTAL);
    auto* extension = new wxTextCtrl(Box(mime), wxID_ANY, "html", wxDefaultPosition,
                                     FromDIP(wxSize(90, -1)), wxTE_PROCESS_ENTER);
    auto* result = ui::Label(Box(mime), wxString());
    const auto lookUp = [this, extension, result] {
        const wxString ext = extension->GetValue();
        // The caller owns the returned object.
        const std::unique_ptr<wxFileType> type(
            wxTheMimeTypesManager->GetFileTypeFromExtension(ext));
        if (!type) {
            result->SetLabel(wxString::Format("The extension \"%s\" is not known.", ext));
        } else {
            wxString mimeType, description;
            type->GetMimeType(&mimeType);
            type->GetDescription(&description);
            const wxString command = type->GetOpenCommand("file." + ext);
            result->SetLabel(wxString::Format(
                "MIME type: %s\nDescription: %s\nCommand to open \"file.%s\": %s", mimeType,
                description.empty() ? wxString("(none)") : description, ext,
                command.empty() ? wxString("(none)") : command));
        }
        FitInside();
    };
    extension->Bind(wxEVT_TEXT_ENTER, [lookUp](wxCommandEvent&) { lookUp(); });
    mimeRow->Add(ui::Label(Box(mime), "Extension:"), ui::Cell());
    mimeRow->Add(extension, ui::Cell());
    mimeRow->Add(ui::ActionButton(Box(mime), "Look up", lookUp), ui::Cell());
    mime->Add(mimeRow);
    mime->Add(result, ui::Fill());
    lookUp();

    // --- Power -------------------------------------------------------------
    auto* power = AddSection("Power", wxHORIZONTAL);
    static const char* const batteryNames[] = {"normal", "low", "critical", "shutting down",
                                               "unknown"};
    static const char* const powerNames[] = {"mains", "battery", "unknown"};
    const wxBatteryState battery = wxGetBatteryState();
    const wxPowerType source = wxGetPowerType();
    power->Add(ui::Label(Box(power), wxString::Format(
                                         "Running on: %s. Battery: %s.",
                                         powerNames[source <= wxPOWER_UNKNOWN ? source : 2],
                                         batteryNames[battery <= wxBATTERY_UNKNOWN_STATE ? battery
                                                                                         : 4])),
               ui::Cell());
    auto* awake = new wxCheckBox(Box(power), wxID_ANY, "Keep the screen on");
    awake->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent& event) {
        if (event.IsChecked()) {
            // The screen saver and sleep are held back while this object
            // exists (e.g. during a presentation or a long computation).
            m_keepAwake = std::make_unique<wxPowerResourceBlocker>(
                wxPOWER_RESOURCE_SCREEN, "wxWidgets Showcase demonstration");
            wxLogMessage(m_keepAwake->IsInEffect() ? "The screen will stay on"
                                                   : "The system refused the request");
        } else {
            m_keepAwake.reset();
            wxLogMessage("The screen may turn off again");
        }
    });
    power->Add(awake, ui::Cell());
#ifdef wxHAS_POWER_EVENTS
    // Sent to the top-level windows when the computer goes to sleep.
    wxWindow* top = wxGetTopLevelParent(this);
    top->Bind(wxEVT_POWER_SUSPENDED, [](wxPowerEvent& event) {
        wxLogMessage("wxEVT_POWER_SUSPENDED: the system is going to sleep");
        event.Skip();
    });
    top->Bind(wxEVT_POWER_RESUME, [](wxPowerEvent& event) {
        wxLogMessage("wxEVT_POWER_RESUME: the system woke up");
        event.Skip();
    });
#endif

    // --- Secrets -----------------------------------------------------------
    auto* secrets = AddSection("wxSecretStore: passwords kept by the system", wxHORIZONTAL);
#if wxUSE_SECRETSTORE
    const wxString service = "wxshowcase/demonstration";
    auto* password = new wxTextCtrl(Box(secrets), wxID_ANY, "correct horse", wxDefaultPosition,
                                    FromDIP(wxSize(160, -1)), wxTE_PASSWORD);
    secrets->Add(password, ui::Cell());
    secrets->Add(ui::ActionButton(Box(secrets), "Save", [service, password] {
                     wxSecretStore store = wxSecretStore::GetDefault();
                     wxString error;
                     if (!store.IsOk(&error)) {
                         wxLogMessage("No secret store: %s", error);
                         return;
                     }
                     // Stored in the Windows credential manager, the macOS
                     // keychain or the Secret Service (GNOME keyring, KWallet).
                     if (store.Save(service, wxGetUserId(), wxSecretValue(password->GetValue())))
                         wxLogMessage("Password saved for service \"%s\"", service);
                     else
                         wxLogMessage("Saving the password failed.");
                 }),
                 ui::Cell());
    secrets->Add(ui::ActionButton(Box(secrets), "Load", [service] {
                     wxSecretStore store = wxSecretStore::GetDefault();
                     wxString user;
                     wxSecretValue secret;
                     if (store.IsOk() && store.Load(service, user, secret)) {
                         wxLogMessage("Found a password of %zu bytes for user \"%s\"",
                                      secret.GetSize(), user);
                     } else {
                         wxLogMessage("Nothing is stored for service \"%s\"", service);
                     }
                 }),
                 ui::Cell());
    secrets->Add(ui::ActionButton(Box(secrets), "Delete", [service] {
                     wxSecretStore store = wxSecretStore::GetDefault();
                     wxLogMessage(store.IsOk() && store.Delete(service)
                                      ? "Password deleted"
                                      : "There was nothing to delete");
                 }),
                 ui::Cell());
#else
    secrets->Add(ui::Note(Box(secrets), "Not available in this build (wxUSE_SECRETSTORE)."),
                 ui::Cell());
#endif

    // --- Single instance ---------------------------------------------------
    auto* single = AddSection("wxSingleInstanceChecker", wxHORIZONTAL);
    single->Add(ui::ActionButton(Box(single), "Is another copy of this program running?", [this] {
                    // The first checker with a given name "wins"; this page
                    // keeps one for as long as it exists.
                    if (!m_instance) {
                        m_instance = std::make_unique<wxSingleInstanceChecker>(
                            "wxshowcase-" + wxGetUserId());
                    }
                    wxLogMessage(m_instance->IsAnotherRunning()
                                     ? "Yes: another instance created its checker first"
                                     : "No: this is the first instance to ask");
                }),
                ui::Cell());
    single->Add(ui::Note(Box(single), "Start the program twice and press the button in both."),
                ui::Cell());
}

WXSHOWCASE_PAGE(DesktopPage, core::category::kDesktop, 50, "Desktop integration",
                "Working with the rest of the desktop: a notification area icon, launching the "
                "browser and default applications, file type associations, power state and "
                "sleep prevention, the password store and single-instance detection.",
                "wxTaskBarIcon", "wxMimeTypesManager", "wxFileType", "wxPowerResourceBlocker",
                "wxPowerEvent", "wxSecretStore", "wxSecretValue", "wxSingleInstanceChecker");

}  // namespace
