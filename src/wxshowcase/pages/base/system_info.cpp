#include "wxshowcase/ui/demo_page.hpp"
#include "wxshowcase/ui/register_page.hpp"

#include <wx/apptrait.h>
#include <wx/dynlib.h>
#include <wx/filename.h>
#include <wx/imagjpeg.h>
#include <wx/imagpng.h>
#include <wx/imagtiff.h>
#include <wx/listctrl.h>
#include <wx/platinfo.h>
#include <wx/regex.h>
#include <wx/stackwalk.h>
#include <wx/stc/stc.h>
#include <wx/stdpaths.h>
#include <wx/thread.h>
#include <wx/utils.h>
#include <wx/webrequest.h>
#include <wx/xml/xml.h>
#include <wx/zstream.h>

#if wxUSE_LIBWEBP
#include <wx/imagwebp.h>
#endif

namespace {

using namespace wxshowcase;

#if wxUSE_STACKWALKER
// Collects the frames of the call stack of the current thread.
class StackCollector : public wxStackWalker {
public:
    wxArrayString frames;

protected:
    void OnStackFrame(const wxStackFrame& frame) override
    {
        if (frames.size() < 12) {
            wxString name = frame.GetName();
            if (name.empty())
                name = wxString::Format("%p", frame.GetAddress());
            else if (name.length() > 70)
                name = name.Left(67) + "...";
            frames.push_back(name);
        }
    }
};
#endif

class SystemInfoPage : public wxPanel {
public:
    explicit SystemInfoPage(wxWindow* parent);

private:
    void Fill();
    void Header(const wxString& title);
    void Row(const wxString& name, const wxString& value);

    wxListView* m_list = nullptr;
};

SystemInfoPage::SystemInfoPage(wxWindow* parent) : wxPanel(parent)
{
    m_list = new wxListView(this, wxID_ANY, wxDefaultPosition, wxDefaultSize,
                            wxLC_REPORT | wxLC_NO_HEADER);
    m_list->AppendColumn("Item", wxLIST_FORMAT_LEFT, FromDIP(250));
    m_list->AppendColumn("Value", wxLIST_FORMAT_LEFT, FromDIP(650));

    auto* sizer = new wxBoxSizer(wxVERTICAL);
    sizer->Add(ui::ActionButton(this, "Refresh", [this] { Fill(); }), wxSizerFlags().Border());
    sizer->Add(m_list, wxSizerFlags(1).Expand().Border(wxLEFT | wxRIGHT | wxBOTTOM));
    SetSizer(sizer);
    Fill();
}

void SystemInfoPage::Header(const wxString& title)
{
    const long row = m_list->InsertItem(m_list->GetItemCount(), title);
    m_list->SetItemFont(row, m_list->GetFont().Bold());
}

void SystemInfoPage::Row(const wxString& name, const wxString& value)
{
    const long row = m_list->InsertItem(m_list->GetItemCount(), "    " + name);
    m_list->SetItem(row, 1, value);
}

void SystemInfoPage::Fill()
{
    m_list->Freeze();
    m_list->DeleteAllItems();

    // --- Operating system ---------------------------------------------------
    const wxPlatformInfo& platform = wxPlatformInfo::Get();
    Header("Operating system");
    Row("wxGetOsDescription()", wxGetOsDescription());
    Row("Family and ID", platform.GetOperatingSystemFamilyName() + ", " +
                             platform.GetOperatingSystemIdName());
    Row("Version", wxString::Format("%d.%d.%d", platform.GetOSMajorVersion(),
                                    platform.GetOSMinorVersion(), platform.GetOSMicroVersion()));
#ifdef __LINUX__
    const wxLinuxDistributionInfo distribution = platform.GetLinuxDistributionInfo();
    if (!distribution.Description.empty())
        Row("Linux distribution", distribution.Description);
    if (!platform.GetDesktopEnvironment().empty())
        Row("Desktop environment", platform.GetDesktopEnvironment());
#endif

    // --- Hardware -----------------------------------------------------------
    Header("Machine");
    Row("CPU architecture", wxString::Format("%s (native: %s), %s, %s", wxGetCpuArchitectureName(),
                                             wxGetNativeCpuArchitectureName(),
                                             platform.GetBitnessName(),
                                             platform.GetEndiannessName()));
    Row("Logical processors", wxString::Format("%d", wxThread::GetCPUCount()));
    const wxMemorySize freeMemory = wxGetFreeMemory();
    if (freeMemory >= 0)
        Row("Free memory", wxFileName::GetHumanReadableSize(wxULongLong(freeMemory.GetValue())));
    Row("Host name", wxGetFullHostName());

    // --- User and process ---------------------------------------------------
    Header("User and process");
    Row("User", wxString::Format("%s (%s)", wxGetUserId(), wxGetUserName()));
    Row("Home directory", wxGetHomeDir());
    Row("Process ID", wxString::Format("%lu", wxGetProcessId()));
    Row("Working directory", wxGetCwd());
    wxEnvVariableHashMap environment;
    if (wxGetEnvMap(&environment)) {
        Row("Environment", wxString::Format("%zu variables", environment.size()));
        for (const char* name : {"PATH", "LANG", "XDG_SESSION_TYPE", "TEMP"}) {
            const auto found = environment.find(name);
            if (found != environment.end()) {
                wxString value = found->second;
                if (value.length() > 110)
                    value = value.Left(107) + "...";
                Row(wxString("    ") + name, value);
            }
        }
    }

    // --- wxWidgets ------------------------------------------------------------
    Header("wxWidgets");
    Row("Version", wxGetLibraryVersionInfo().GetVersionString());
    Row("Port", wxString::Format("%s, toolkit version %d.%d.%d", platform.GetPortIdName(),
                                 platform.GetToolkitMajorVersion(),
                                 platform.GetToolkitMinorVersion(),
                                 platform.GetToolkitMicroVersion()));
#ifdef WXUSINGDLL
    const char* const linkage = "shared libraries";
#else
    const char* const linkage = "static libraries";
#endif
#ifdef NDEBUG
    const char* const configuration = "release";
#else
    const char* const configuration = "debug";
#endif
    Row("Build", wxString::Format("%s, %s, compiled with C++%ld", linkage, configuration,
                                  static_cast<long>(__cplusplus / 100 % 100)));

    // The libraries wxWidgets was built with report their own versions.
    Header("Third-party libraries");
    // wxWidgets reports 0.0 when it cannot parse the version of the library.
    const wxVersionInfo zlib = wxGetZlibVersionInfo();
    Row("zlib", zlib.GetMajor() ? zlib.ToString() : wxString("version not reported"));
    Row("PNG", wxPNGHandler::GetLibraryVersionInfo().ToString());
    Row("JPEG", wxJPEGHandler::GetLibraryVersionInfo().ToString());
    Row("TIFF", wxTIFFHandler::GetLibraryVersionInfo().ToString());
#if wxUSE_LIBWEBP
    Row("WebP", wxWEBPHandler::GetLibraryVersionInfo().ToString());
#endif
    Row("XML parser", wxXmlDocument::GetLibraryVersionInfo().ToString());
    Row("Regular expressions", wxRegEx::GetLibraryVersionInfo().ToString());
    Row("Scintilla", wxStyledTextCtrl::GetLibraryVersionInfo().ToString());
#if wxUSE_WEBREQUEST
    Row("Web requests", wxWebSession::GetDefault().GetLibraryVersionInfo().ToString());
#endif

    // --- Standard locations ---------------------------------------------------
    const wxStandardPaths& paths = wxStandardPaths::Get();
    Header("wxStandardPaths");
    Row("GetExecutablePath()", paths.GetExecutablePath());
    Row("GetConfigDir()", paths.GetConfigDir());
    Row("GetUserConfigDir()", paths.GetUserConfigDir());
    Row("GetDataDir()", paths.GetDataDir());
    Row("GetUserDataDir()", paths.GetUserDataDir());
    Row("GetUserLocalDataDir()", paths.GetUserLocalDataDir());
    Row("GetResourcesDir()", paths.GetResourcesDir());
    Row("GetPluginsDir()", paths.GetPluginsDir());
    Row("GetTempDir()", paths.GetTempDir());
    Row("GetDocumentsDir()", paths.GetDocumentsDir());
    Row("GetUserDir(Dir_Downloads)", paths.GetUserDir(wxStandardPaths::Dir_Downloads));
    Row("GetUserDir(Dir_Desktop)", paths.GetUserDir(wxStandardPaths::Dir_Desktop));
    Row("GetUserDir(Dir_Cache)", paths.GetUserDir(wxStandardPaths::Dir_Cache));

    // --- Loaded modules and the call stack ------------------------------------
#if wxUSE_DYNLIB_CLASS
    const wxDynamicLibraryDetailsArray modules = wxDynamicLibrary::ListLoaded();
    Header(wxString::Format("wxDynamicLibrary::ListLoaded(): %zu modules, the first ones:",
                            modules.size()));
    for (size_t i = 0; i < modules.size() && i < 8; ++i) {
        const wxString version = modules[i].GetVersion();
        Row(modules[i].GetName(),
            modules[i].GetPath() + (version.empty() ? wxString() : " (" + version + ")"));
    }
#endif
#if wxUSE_STACKWALKER
    StackCollector stack;
    stack.Walk();
    Header("wxStackWalker: how the program got here");
    for (size_t i = 0; i < stack.frames.size(); ++i)
        Row(wxString::Format("frame %zu", i), stack.frames[i]);
#endif

    m_list->Thaw();
}

WXSHOWCASE_PAGE(SystemInfoPage, core::category::kBase, 70, "System information",
                "What wxWidgets can tell about the operating system, the machine, the user, "
                "itself and the libraries it uses, the standard directories, the loaded "
                "modules and the call stack.",
                "wxPlatformInfo", "wxStandardPaths", "wxVersionInfo", "wxDynamicLibrary",
                "wxStackWalker", "wxLinuxDistributionInfo");

}  // namespace
