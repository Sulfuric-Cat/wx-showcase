#include "wxshowcase/ui/demo_page.hpp"
#include "wxshowcase/ui/register_page.hpp"

#include <wx/dir.h>
#include <wx/ffile.h>
#include <wx/file.h>
#include <wx/filefn.h>
#include <wx/filename.h>
#include <wx/fswatcher.h>
#include <wx/log.h>
#include <wx/stdpaths.h>
#include <wx/textfile.h>

#include <memory>

namespace {

using namespace wxshowcase;

class FilesPage : public wxPanel {
public:
    explicit FilesPage(wxWindow* parent);
    ~FilesPage() override;

private:
    void Dissect();
    void RoundTrip();
    void EnsureSandbox();
    wxString InSandbox(const wxString& name) const
    {
        return m_sandbox + wxFILE_SEP_PATH + name;
    }

    wxTextCtrl* m_path = nullptr;
    wxTextCtrl* m_parts = nullptr;
    wxTextCtrl* m_output = nullptr;
    wxString m_sandbox;  // a temporary directory of our own
    std::unique_ptr<wxFileSystemWatcher> m_watcher;
};

FilesPage::FilesPage(wxWindow* parent) : wxPanel(parent)
{
    // --- wxFileName --------------------------------------------------------
    auto* names = new wxStaticBoxSizer(wxVERTICAL, this, "wxFileName: type a path");
    m_path = new wxTextCtrl(names->GetStaticBox(), wxID_ANY,
                            wxStandardPaths::Get().GetExecutablePath());
    m_parts = ui::NewOutput(names->GetStaticBox(), 15);
    names->Add(m_path, ui::Fill());
    names->Add(m_parts, ui::Fill(1));
    m_path->Bind(wxEVT_TEXT, [this](wxCommandEvent&) { Dissect(); });

    // --- File operations ---------------------------------------------------
    auto* files = new wxStaticBoxSizer(wxVERTICAL, this, "Files, directories and watching them");
    wxWindow* box = files->GetStaticBox();
    auto* buttons = new wxWrapSizer(wxHORIZONTAL, wxREMOVE_LEADING_SPACES);
    buttons->Add(ui::ActionButton(box, "Write, read, list, delete", [this] { RoundTrip(); }),
                 wxSizerFlags().Border(wxRIGHT | wxBOTTOM));
    buttons->Add(ui::ActionButton(box, "Watch the directory", [this] {
                     EnsureSandbox();
                     if (m_watcher)
                         return;
                     // The watcher sends an event for every change in the
                     // directories it was given.
                     m_watcher = std::make_unique<wxFileSystemWatcher>();
                     m_watcher->SetOwner(this);
                     if (m_watcher->Add(wxFileName::DirName(m_sandbox), wxFSW_EVENT_ALL))
                         wxLogMessage("Watching %s: now use the buttons on the right, or change "
                                      "the directory with another program",
                                      m_sandbox);
                 }),
                 wxSizerFlags().Border(wxRIGHT | wxBOTTOM));
    buttons->Add(ui::ActionButton(box, "Create", [this] {
                     EnsureSandbox();
                     wxFile file(InSandbox("watched.txt"), wxFile::write);
                     file.Write("created\n");
                 }),
                 wxSizerFlags().Border(wxRIGHT | wxBOTTOM));
    buttons->Add(ui::ActionButton(box, "Modify", [this] {
                     EnsureSandbox();
                     wxFile file(InSandbox("watched.txt"), wxFile::write_append);
                     file.Write("modified\n");
                 }),
                 wxSizerFlags().Border(wxRIGHT | wxBOTTOM));
    buttons->Add(ui::ActionButton(box, "Rename", [this] {
                     EnsureSandbox();
                     const wxLogNull quiet;
                     if (!wxRenameFile(InSandbox("watched.txt"), InSandbox("renamed.txt")))
                         wxRenameFile(InSandbox("renamed.txt"), InSandbox("watched.txt"));
                 }),
                 wxSizerFlags().Border(wxRIGHT | wxBOTTOM));
    buttons->Add(ui::ActionButton(box, "Delete", [this] {
                     EnsureSandbox();
                     const wxLogNull quiet;
                     wxRemoveFile(InSandbox("watched.txt"));
                     wxRemoveFile(InSandbox("renamed.txt"));
                 }),
                 wxSizerFlags().Border(wxBOTTOM));
    m_output = ui::NewOutput(box, 15);
    files->Add(buttons, wxSizerFlags().Expand().Border(wxLEFT | wxRIGHT | wxTOP));
    files->Add(m_output, ui::Fill(1));

    Bind(wxEVT_FSWATCHER, [](wxFileSystemWatcherEvent& event) {
        wxLogMessage("wxEVT_FSWATCHER: %s", event.ToString());
    });

    auto* sizer = new wxBoxSizer(wxHORIZONTAL);
    sizer->Add(names, ui::Fill(1));
    sizer->Add(files, ui::Fill(1));
    SetSizer(sizer);
    Dissect();
}

FilesPage::~FilesPage()
{
    m_watcher.reset();
    if (!m_sandbox.empty())
        wxFileName::Rmdir(m_sandbox, wxPATH_RMDIR_RECURSIVE);
}

void FilesPage::EnsureSandbox()
{
    // New in 3.4: creates a uniquely named directory, safely.
    if (m_sandbox.empty())
        m_sandbox = wxFileName::CreateTempDirName("wxshowcase");
}

void FilesPage::Dissect()
{
    const wxString path = m_path->GetValue();
    wxFileName name(path);
    wxString out;
    const auto line = [&out](const char* label, const wxString& value) {
        out += wxString::Format("%-24s %s\n", label, value);
    };

    line("GetVolume()", name.GetVolume().empty() ? wxString("(none)") : name.GetVolume());
    line("GetPath()", name.GetPath());
    line("GetDirs()", wxString::Format("%zu: %s", name.GetDirCount(), wxJoin(name.GetDirs(), '|')));
    line("GetName()", name.GetName());
    line("GetExt()", name.GetExt().empty() ? wxString("(none)") : name.GetExt());
    line("IsAbsolute()", name.IsAbsolute() ? "yes" : "no");
    line("GetFullPath(wxPATH_UNIX)", name.GetFullPath(wxPATH_UNIX));
    line("GetFullPath(wxPATH_DOS)", name.GetFullPath(wxPATH_DOS));

    wxFileName absolute(name);
    absolute.MakeAbsolute();
    line("MakeAbsolute()", absolute.GetFullPath());
    wxFileName relative(absolute);
    relative.MakeRelativeTo(wxGetHomeDir());
    line("relative to home", relative.GetFullPath());

    if (name.FileExists()) {
        line("Exists", "yes, a file");
        line("GetHumanReadableSize()", name.GetHumanReadableSize());
        wxDateTime modified;
        if (name.GetTimes(nullptr, &modified, nullptr))
            line("Modified", modified.FormatISOCombined(' '));
        line("Readable / writable",
             wxString::Format("%s / %s", name.IsFileReadable() ? "yes" : "no",
                              name.IsFileWritable() ? "yes" : "no"));
        line("Executable", name.IsFileExecutable() ? "yes" : "no");
    } else if (wxFileName::DirExists(path)) {
        line("Exists", "yes, a directory");
    } else {
        line("Exists", "no");
    }

    // New in 3.4: turning arbitrary text into a safe file name.
    const wxString full = name.GetFullName();
    line("Forbidden characters", wxFileName::GetForbiddenChars());
    line("IsReservedName(DOS)", wxFileName::IsReservedName(full, wxPATH_DOS) ? "yes" : "no");
    line("MakeValidName(DOS)", wxFileName::MakeValidName(L"a<b>:c?*.txt", wxPATH_DOS) +
                                   "   (from \"a<b>:c?*.txt\")");
    m_parts->ChangeValue(out);
}

void FilesPage::RoundTrip()
{
    EnsureSandbox();
    wxString out = "Working in " + m_sandbox + "\n\n";

    // wxFile: unbuffered, like the system calls.
    const wxString binary = InSandbox("data.bin");
    {
        wxFile file(binary, wxFile::write);
        const unsigned char bytes[] = {0xDE, 0xAD, 0xBE, 0xEF};
        file.Write(bytes, sizeof(bytes));
    }  // closed by the destructor
    out += wxString::Format("wxFile wrote %s (%s)\n", wxFileName(binary).GetFullName(),
                            wxFileName(binary).GetHumanReadableSize());

    // wxFFile: buffered, like <stdio.h>, handy for whole-file text I/O.
    const wxString text = InSandbox("notes.txt");
    {
        wxFFile file(text, "w");
        file.Write(wxString(L"first line\nsecond line with an accent: \u00e9\n"), wxConvUTF8);
    }
    wxString contents;
    wxFFile(text, "r").ReadAll(&contents, wxConvUTF8);
    out += wxString::Format("wxFFile read back %zu characters\n", contents.length());

    // wxTextFile: a file as a list of lines.
    wxTextFile lines(text);
    if (lines.Open()) {
        lines.AddLine("third line, added with wxTextFile");
        lines.Write();
        out += wxString::Format("wxTextFile sees %zu lines; line 2 is \"%s\"\n",
                                lines.GetLineCount(), lines.GetLine(1));
    }

    // Directories.
    wxFileName::Mkdir(InSandbox("sub/deeper"), wxS_DIR_DEFAULT, wxPATH_MKDIR_FULL);
    wxCopyFile(text, InSandbox("sub/deeper/copy.txt"));
    wxArrayString all;
    wxDir::GetAllFiles(m_sandbox, &all);  // recursive
    out += wxString::Format("\nwxDir::GetAllFiles() found %zu files:\n", all.size());
    for (const wxString& file : all) {
        wxFileName relative(file);
        relative.MakeRelativeTo(m_sandbox);
        out += "    " + relative.GetFullPath(wxPATH_UNIX) + "\n";
    }
    out += wxString::Format("wxDir::GetTotalSize(): %s bytes\n",
                            wxDir::GetTotalSize(m_sandbox).ToString());

    wxLongLong total, free;
    if (wxGetDiskSpace(m_sandbox, &total, &free)) {
        out += wxString::Format("wxGetDiskSpace(): %s free of %s\n",
                                wxFileName::GetHumanReadableSize(wxULongLong(free.GetValue())),
                                wxFileName::GetHumanReadableSize(wxULongLong(total.GetValue())));
    }

    // Clean up, except the directory itself (it may be watched).
    wxRemoveFile(binary);
    wxRemoveFile(text);
    wxFileName::Rmdir(InSandbox("sub"), wxPATH_RMDIR_RECURSIVE);
    out += "\nEverything removed again.\n";
    m_output->ChangeValue(out);
}

WXSHOWCASE_PAGE(FilesPage, core::category::kBase, 30, "Files and paths",
                "Portable handling of file names (including the 3.4 functions for making "
                "names valid), reading and writing files in three styles, directory "
                "traversal, and notifications about changes in a directory.",
                "wxFileName", "wxFile", "wxFFile", "wxTextFile", "wxDir",
                "wxFileSystemWatcher", "wxFileSystemWatcherEvent", "wxStandardPaths");

}  // namespace
