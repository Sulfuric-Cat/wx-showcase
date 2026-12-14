#include "wxshowcase/ui/demo_page.hpp"
#include "wxshowcase/ui/register_page.hpp"

#include <wx/datstrm.h>
#include <wx/filename.h>
#include <wx/filesys.h>
#include <wx/mstream.h>
#include <wx/sstream.h>
#include <wx/tarstrm.h>
#include <wx/txtstrm.h>
#include <wx/wfstream.h>
#include <wx/zipstrm.h>
#include <wx/zstream.h>

#if wxUSE_LIBLZMA
#include <wx/lzmastream.h>
#endif

#include <memory>
#include <string>

namespace {

using namespace wxshowcase;

wxString SampleText()
{
    wxString text;
    for (int i = 1; i <= 200; ++i)
        text += wxString::Format("Line %d: the quick brown fox jumps over the lazy dog.\n", i);
    return text;
}

class StreamsPage : public wxPanel {
public:
    explicit StreamsPage(wxWindow* parent);

private:
    void Binary();
    void Compression();
    void Archives();
    void VirtualFiles();

    wxTextCtrl* m_output = nullptr;
};

StreamsPage::StreamsPage(wxWindow* parent) : wxPanel(parent)
{
    m_output = ui::NewOutput(this, 20);
    auto* bar = new wxWrapSizer(wxHORIZONTAL, wxREMOVE_LEADING_SPACES);
    bar->Add(ui::ActionButton(this, "Binary and text data", [this] { Binary(); }), ui::Cell());
    bar->Add(ui::ActionButton(this, "Compression", [this] { Compression(); }), ui::Cell());
    bar->Add(ui::ActionButton(this, "ZIP and TAR archives", [this] { Archives(); }), ui::Cell());
    bar->Add(ui::ActionButton(this, "Virtual file systems", [this] { VirtualFiles(); }),
             ui::Cell());

    auto* sizer = new wxBoxSizer(wxVERTICAL);
    sizer->Add(bar, wxSizerFlags().Expand());
    sizer->Add(m_output, wxSizerFlags(1).Expand().Border(wxLEFT | wxRIGHT | wxBOTTOM));
    SetSizer(sizer);
    Binary();
}

void StreamsPage::Binary()
{
    wxString out = "Streams read and write bytes; filter streams stacked on top of them give "
                   "those bytes a meaning.\n\n";

    // wxDataOutputStream writes numbers and strings in a portable binary
    // format: fixed sizes and a chosen byte order.
    wxMemoryOutputStream memory;
    {
        wxDataOutputStream data(memory);
        data.BigEndianOrdered(true);
        data.Write32(0xCAFEBABE);
        data.Write16(2026);
        data.WriteDouble(3.14159);
        data.WriteString(L"caf\u00e9");
    }
    out += wxString::Format("wxDataOutputStream wrote %zu bytes:\n    ", memory.GetSize());
    const auto* bytes = static_cast<const unsigned char*>(
        memory.GetOutputStreamBuffer()->GetBufferStart());
    for (size_t i = 0; i < memory.GetSize(); ++i)
        out += wxString::Format("%02X ", bytes[i]);

    wxMemoryInputStream input(memory);
    wxDataInputStream reader(input);
    reader.BigEndianOrdered(true);
    const wxUint32 magic = reader.Read32();
    const wxUint16 year = reader.Read16();
    const double pi = reader.ReadDouble();
    const wxString word = reader.ReadString();
    out += wxString::Format("\nwxDataInputStream read back: 0x%X, %d, %g, \"%s\"\n\n",
                            static_cast<unsigned>(magic), static_cast<int>(year), pi, word);

    // wxTextOutputStream takes care of the encoding and the line endings.
    wxMemoryOutputStream textMemory;
    {
        wxTextOutputStream text(textMemory, wxEOL_DOS, wxConvUTF8);
        text << "Total: " << 42 << " items, " << 99.5 << L" \u20ac" << endl;
        text << "Second line" << endl;
    }
    out += wxString::Format("wxTextOutputStream wrote %zu bytes with DOS line endings\n",
                            textMemory.GetSize());
    wxMemoryInputStream textInput(textMemory);
    wxTextInputStream textReader(textInput, " \t", wxConvUTF8);
    out += wxString::Format("wxTextInputStream::ReadLine(): \"%s\"\n", textReader.ReadLine());
    wxString label;
    int count = 0;
    wxMemoryInputStream textInput2(textMemory);
    wxTextInputStream words(textInput2, " \t", wxConvUTF8);
    words >> label >> count;
    out += wxString::Format("operator>>: word \"%s\", then the number %d\n", label, count);

    // wxStringOutputStream collects what is written into a wxString.
    wxString collected;
    wxStringOutputStream stringStream(&collected);
    wxTextOutputStream(stringStream) << "written to a wxString";
    out += wxString::Format("wxStringOutputStream: \"%s\"\n", collected);
    m_output->ChangeValue(out);
}

void StreamsPage::Compression()
{
    const std::string text = SampleText().utf8_string();
    wxString out = wxString::Format("Compressing %zu bytes of repetitive text in memory.\n\n",
                                    text.length());

    const auto report = [&](const char* name, const wxMemoryOutputStream& compressed,
                            wxInputStream& decompressor) {
        // Decompress again to check the round trip.
        wxMemoryOutputStream restored;
        decompressor.Read(restored);
        out += wxString::Format("%-22s %6zu bytes (%4.1f%%), round trip %s\n", name,
                                compressed.GetSize(),
                                100.0 * compressed.GetSize() / text.length(),
                                restored.GetSize() == text.length() ? "OK" : "FAILED");
    };

    {
        wxMemoryOutputStream compressed;
        {
            wxZlibOutputStream zlib(compressed, wxZ_BEST_COMPRESSION, wxZLIB_ZLIB);
            zlib.Write(text.data(), text.length());
        }  // closing the filter flushes the last block
        wxMemoryInputStream input(compressed);
        wxZlibInputStream unzlib(input);
        report("zlib (deflate)", compressed, unzlib);
    }
    {
        // The same algorithm with gzip headers: what "gzip" produces.
        wxMemoryOutputStream compressed;
        {
            wxZlibOutputStream gzip(compressed, wxZ_DEFAULT_COMPRESSION, wxZLIB_GZIP);
            gzip.Write(text.data(), text.length());
        }
        wxMemoryInputStream input(compressed);
        wxZlibInputStream gunzip(input, wxZLIB_AUTO);
        report("gzip", compressed, gunzip);
    }
#if wxUSE_LIBLZMA
    {
        wxMemoryOutputStream compressed;
        {
            wxLZMAOutputStream lzma(compressed);
            lzma.Write(text.data(), text.length());
        }
        wxMemoryInputStream input(compressed);
        wxLZMAInputStream unlzma(input);
        report("LZMA (xz)", compressed, unlzma);
    }
#else
    out += "LZMA (xz)              not in this build (configure with -DwxUSE_LIBLZMA=ON)\n";
#endif
    const wxVersionInfo zlib = wxGetZlibVersionInfo();
    if (zlib.GetMajor())
        out += wxString::Format("\n%s\n", zlib.ToString());
    m_output->ChangeValue(out);
}

void StreamsPage::Archives()
{
    wxString out;
    const wxDateTime stamp = wxDateTime::Now();

    // --- Writing: both archive formats have the same interface --------------
    const auto fill = [&](wxArchiveOutputStream& archive) {
        wxTextOutputStream text(archive, wxEOL_UNIX, wxConvUTF8);
        archive.PutNextEntry("readme.txt", stamp);
        text << "An archive created in memory.\n";
        archive.PutNextEntry("docs/chapter1.txt", stamp);
        text << SampleText();
        archive.PutNextEntry("docs/chapter2.txt", stamp);
        text << "Short.\n";
        archive.Close();
    };
    wxMemoryOutputStream zipMemory, tarMemory;
    {
        wxZipOutputStream zip(zipMemory, 9);
        zip.SetComment("Made by the wxWidgets showcase");
        fill(zip);
    }
    {
        wxTarOutputStream tar(tarMemory);
        fill(tar);
    }
    out += wxString::Format("ZIP archive: %zu bytes, TAR archive: %zu bytes\n\n",
                            zipMemory.GetSize(), tarMemory.GetSize());

    // --- Reading the ZIP back -----------------------------------------------
    wxMemoryInputStream zipInput(zipMemory);
    wxZipInputStream zip(zipInput);
    out += wxString::Format("ZIP comment: \"%s\", %d entries\n", zip.GetComment(),
                            zip.GetTotalEntries());
    out += wxString::Format("    %-22s %9s %11s  %s\n", "name", "size", "compressed", "method");
    // GetNextEntry() returns an object the caller owns.
    for (std::unique_ptr<wxZipEntry> entry(zip.GetNextEntry()); entry;
         entry.reset(zip.GetNextEntry())) {
        // The stream is now positioned at the data of this entry.
        wxMemoryOutputStream contents;
        zip.Read(contents);
        out += wxString::Format("    %-22s %9lld %11lld  %s\n", entry->GetName(),
                                static_cast<long long>(entry->GetSize()),
                                static_cast<long long>(entry->GetCompressedSize()),
                                entry->GetMethod() == wxZIP_METHOD_DEFLATE ? "deflate" : "stored");
    }

    // --- Reading the TAR back, through the format-independent classes -------
    wxMemoryInputStream tarInput(tarMemory);
    const wxArchiveClassFactory* factory = wxArchiveClassFactory::Find(".tar", wxSTREAM_FILEEXT);
    if (factory) {
        const std::unique_ptr<wxArchiveInputStream> tar(factory->NewStream(tarInput));
        out += "\nTAR entries, read with wxArchiveClassFactory (which picks the class from the "
               "extension):\n";
        for (std::unique_ptr<wxArchiveEntry> entry(tar->GetNextEntry()); entry;
             entry.reset(tar->GetNextEntry())) {
            out += wxString::Format("    %-22s %9lld bytes, %s\n", entry->GetName(),
                                    static_cast<long long>(entry->GetSize()),
                                    entry->GetDateTime().FormatISOCombined(' '));
        }
    }
    m_output->ChangeValue(out);
}

void StreamsPage::VirtualFiles()
{
    wxString out = "wxFileSystem opens \"files\" from other places than the disk, using URL-like "
                   "locations.\n\n";

    // A real ZIP file is needed for the archive handler.
    const wxString zipPath = wxFileName::CreateTempFileName("wxshowcase") + ".zip";
    {
        wxFFileOutputStream file(zipPath);
        wxZipOutputStream zip(file);
        wxTextOutputStream text(zip);
        zip.PutNextEntry("readme.txt");
        text << "At the top level of the archive.";
        zip.PutNextEntry("inner/hello.txt");
        text << "Hello from inside a ZIP file!";
    }

    wxFileSystem fileSystem;
    const auto show = [&](const wxString& location) {
        // OpenFile() returns a wxFSFile owned by the caller.
        const std::unique_ptr<wxFSFile> file(fileSystem.OpenFile(location));
        if (!file) {
            out += wxString::Format("%s\n    could not be opened\n", location);
            return;
        }
        wxStringOutputStream contents;
        file->GetStream()->Read(contents);
        wxString text = contents.GetString();
        if (text.length() > 60)
            text = text.Left(57) + "...";
        text.Replace("\n", " ");
        out += wxString::Format("%s\n    MIME type %s, contents: %s\n", location,
                                file->GetMimeType(), text);
    };
    // "left#protocol:right": the file "right" inside the archive "left".
    show(wxFileSystem::FileNameToURL(zipPath) + "#zip:inner/hello.txt");
    // The picture registered by the HTML page, if that page was visited.
    show("memory:showcase-logo.png");
    show(wxFileSystem::FileNameToURL(ui::DataPath("xrc/demo.xrc")));

    // Listing the top level of the archive with a wildcard: files and
    // directories (pass wxFILE or wxDIR for only one of the two).
    out += "\nFindFirst(\"...#zip:*\"):\n";
    for (wxString found = fileSystem.FindFirst(wxFileSystem::FileNameToURL(zipPath) + "#zip:*");
         !found.empty(); found = fileSystem.FindNext())
        out += "    " + found.AfterLast('#') + "\n";

    wxRemoveFile(zipPath);
    wxRemoveFile(zipPath.BeforeLast('.'));  // the placeholder CreateTempFileName() made
    m_output->ChangeValue(out);
}

WXSHOWCASE_PAGE(StreamsPage, core::category::kBase, 40, "Streams and archives",
                "Layered streams: portable binary and text data in memory, zlib, gzip and "
                "LZMA compression, creating and reading ZIP and TAR archives, and virtual "
                "file systems.",
                "wxInputStream", "wxOutputStream", "wxMemoryOutputStream", "wxDataOutputStream",
                "wxTextOutputStream", "wxStringOutputStream", "wxZlibOutputStream",
                "wxZipOutputStream", "wxZipInputStream", "wxTarOutputStream",
                "wxArchiveClassFactory", "wxFileSystem", "wxFSFile");

}  // namespace
