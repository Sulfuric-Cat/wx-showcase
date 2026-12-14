#include "wxshowcase/ui/demo_page.hpp"
#include "wxshowcase/ui/register_page.hpp"

#include <wx/ffile.h>
#include <wx/filedlg.h>
#include <wx/filename.h>
#include <wx/log.h>
#include <wx/slider.h>
#include <wx/timer.h>
#include <wx/utils.h>

#if wxUSE_SOUND
#include <wx/sound.h>
#endif

#if wxUSE_MEDIACTRL

#include <wx/mediactrl.h>

#include <cmath>
#include <cstdint>
#include <vector>

namespace {

using namespace wxshowcase;

// Writes a short melody as a 16-bit mono WAV file, so that there is
// something to play without shipping a media file.
wxString WriteMelody()
{
    const wxString path = wxFileName::CreateTempFileName("wxshowcase") + ".wav";
    const int rate = 22050;
    const double notes[] = {261.63, 329.63, 392.00, 523.25, 392.00, 329.63, 261.63};
    const int samplesPerNote = rate * 3 / 10;

    std::vector<std::int16_t> samples;
    for (const double frequency : notes) {
        for (int i = 0; i < samplesPerNote; ++i) {
            // A fade in and out at the ends of each note avoids clicks.
            const double envelope = wxMin(1.0, wxMin(i, samplesPerNote - i) / 400.0);
            const double value = std::sin(2 * 3.14159265358979 * frequency * i / rate);
            samples.push_back(static_cast<std::int16_t>(value * envelope * 12000));
        }
    }

    const auto dataSize = static_cast<std::uint32_t>(samples.size() * sizeof(std::int16_t));
    wxFFile file(path, "wb");
    if (!file.IsOpened())
        return wxString();
    // The numbers are written byte by byte: WAV is little-endian whatever
    // the machine is.
    const auto put = [&file](std::uint32_t value, int bytes) {
        for (int i = 0; i < bytes; ++i) {
            const auto byte = static_cast<unsigned char>(value >> (8 * i));
            file.Write(&byte, 1);
        }
    };
    file.Write("RIFF", 4);
    put(36 + dataSize, 4);
    file.Write("WAVEfmt ", 8);
    put(16, 4);        // size of the format chunk
    put(1, 2);         // PCM
    put(1, 2);         // mono
    put(static_cast<std::uint32_t>(rate), 4);
    put(static_cast<std::uint32_t>(rate) * 2, 4);  // bytes per second
    put(2, 2);         // bytes per sample frame
    put(16, 2);        // bits per sample
    file.Write("data", 4);
    put(dataSize, 4);
    for (const std::int16_t sample : samples)
        put(static_cast<std::uint16_t>(sample), 2);
    return path;
}

wxString FormatTime(wxFileOffset milliseconds)
{
    if (milliseconds < 0)
        milliseconds = 0;
    const auto seconds = static_cast<long long>(milliseconds / 1000);
    return wxString::Format("%lld:%02lld", seconds / 60, seconds % 60);
}

class MediaPage : public wxPanel {
public:
    explicit MediaPage(wxWindow* parent);
    ~MediaPage() override
    {
        if (!m_melody.empty())
            wxRemoveFile(m_melody);
    }

private:
    void Load(const wxString& path);

    wxMediaCtrl* m_media = nullptr;
    wxSlider* m_position = nullptr;
    wxStaticText* m_time = nullptr;
    wxTimer m_timer;
    wxString m_melody;
    bool m_playWhenLoaded = false;
};

MediaPage::MediaPage(wxWindow* parent) : wxPanel(parent), m_timer(this)
{
    auto* sizer = new wxBoxSizer(wxVERTICAL);

    m_media = new wxMediaCtrl;
    // Create() can fail when no multimedia back-end is usable.
    if (!m_media->Create(this, wxID_ANY, wxString(), wxDefaultPosition, wxDefaultSize)) {
        delete m_media;
        m_media = nullptr;
        sizer->Add(ui::Note(this, "wxMediaCtrl could not initialise a multimedia back-end "
                                  "on this system."),
                   wxSizerFlags().Border());
        SetSizer(sizer);
        return;
    }
    m_media->SetBackgroundColour(*wxBLACK);

    m_position = new wxSlider(this, wxID_ANY, 0, 0, 1000);
    m_time = ui::Label(this, "0:00 / 0:00");
    auto* volume = new wxSlider(this, wxID_ANY, 80, 0, 100, wxDefaultPosition,
                                FromDIP(wxSize(110, -1)));
    m_media->SetVolume(0.8);

    auto* bar = new wxBoxSizer(wxHORIZONTAL);
    bar->Add(ui::ActionButton(this, "Open a file...", [this] {
                 wxFileDialog dialog(this, "Choose an audio or video file", wxString(), wxString(),
                                     "Media files|*.mp4;*.mkv;*.webm;*.avi;*.mov;*.mp3;*.ogg;"
                                     "*.wav;*.flac|All files (*.*)|*.*",
                                     wxFD_OPEN | wxFD_FILE_MUST_EXIST);
                 if (dialog.ShowModal() == wxID_OK)
                     Load(dialog.GetPath());
             }),
             ui::Cell());
    bar->Add(ui::ActionButton(this, "Play a generated melody", [this] {
                 if (m_melody.empty())
                     m_melody = WriteMelody();
                 if (m_melody.empty())
                     wxLogError("The temporary WAV file could not be written.");
                 else
                     Load(m_melody);
             }),
             ui::Cell());
    bar->Add(ui::ActionButton(this, "Play", [this] { m_media->Play(); }), ui::Cell());
    bar->Add(ui::ActionButton(this, "Pause", [this] { m_media->Pause(); }), ui::Cell());
    bar->Add(ui::ActionButton(this, "Stop", [this] { m_media->Stop(); }), ui::Cell());
    bar->AddStretchSpacer();
    bar->Add(ui::Label(this, "Volume:"), ui::Cell());
    bar->Add(volume, ui::Cell());

    auto* seek = new wxBoxSizer(wxHORIZONTAL);
    seek->Add(m_position, wxSizerFlags(1).CentreVertical());
    seek->Add(m_time, wxSizerFlags().CentreVertical().Border(wxLEFT));

    auto* extras = new wxBoxSizer(wxHORIZONTAL);
    extras->Add(ui::ActionButton(this, "wxBell()", [] { wxBell(); }), ui::Cell());
#if wxUSE_SOUND
    extras->Add(ui::ActionButton(this, "wxSound: play the melody", [this] {
                    if (m_melody.empty())
                        m_melody = WriteMelody();
                    // wxSound plays short WAV files without any control.
                    if (!wxSound::Play(m_melody, wxSOUND_ASYNC))
                        wxLogMessage("wxSound could not play the file (no audio device?)");
                }),
                ui::Cell());
#endif
    extras->Add(ui::Note(this, "wxMediaCtrl uses DirectShow or Media Foundation, AVFoundation "
                               "or GStreamer."),
                ui::Cell());

    sizer->Add(bar, wxSizerFlags().Expand());
    sizer->Add(m_media, wxSizerFlags(1).Expand().Border(wxLEFT | wxRIGHT));
    sizer->Add(seek, wxSizerFlags().Expand().Border());
    sizer->Add(extras, wxSizerFlags().Expand());
    SetSizer(sizer);

    volume->Bind(wxEVT_SLIDER,
                 [this](wxCommandEvent& event) { m_media->SetVolume(event.GetInt() / 100.0); });
    m_position->Bind(wxEVT_SLIDER, [this](wxCommandEvent& event) {
        const wxFileOffset length = m_media->Length();
        if (length > 0)
            m_media->Seek(length * event.GetInt() / 1000);
    });

    // Loading is asynchronous: the file can only be played once this event
    // has arrived.
    m_media->Bind(wxEVT_MEDIA_LOADED, [this](wxMediaEvent&) {
        const wxSize video = m_media->GetBestSize();
        wxLogMessage("wxEVT_MEDIA_LOADED: %s long, video size %d x %d",
                     FormatTime(m_media->Length()), video.x, video.y);
        if (m_playWhenLoaded)
            m_media->Play();
    });
    m_media->Bind(wxEVT_MEDIA_PLAY, [](wxMediaEvent&) { wxLogMessage("wxEVT_MEDIA_PLAY"); });
    m_media->Bind(wxEVT_MEDIA_PAUSE, [](wxMediaEvent&) { wxLogMessage("wxEVT_MEDIA_PAUSE"); });
    m_media->Bind(wxEVT_MEDIA_FINISHED,
                  [](wxMediaEvent&) { wxLogMessage("wxEVT_MEDIA_FINISHED"); });

    Bind(wxEVT_TIMER, [this](wxTimerEvent&) {
        const wxFileOffset length = m_media->Length();
        const wxFileOffset position = m_media->Tell();
        if (length > 0 && m_media->GetState() == wxMEDIASTATE_PLAYING)
            m_position->SetValue(static_cast<int>(position * 1000 / length));
        m_time->SetLabel(FormatTime(position) + " / " + FormatTime(length));
    });
    m_timer.Start(250);
}

void MediaPage::Load(const wxString& path)
{
    m_playWhenLoaded = true;
    if (!m_media->Load(path))
        wxLogError("\"%s\" could not be loaded.", path);
    else
        wxLogMessage("Loading %s", path);
}

}  // namespace

#else  // !wxUSE_MEDIACTRL

namespace {

using namespace wxshowcase;

class MediaPage : public ui::UnavailablePage {
public:
    explicit MediaPage(wxWindow* parent)
        : UnavailablePage(parent, "wxMediaCtrl",
                          "wxWidgets was built without wxUSE_MEDIACTRL; on Linux this needs "
                          "the GStreamer development files.")
    {
    }
};

}  // namespace

#endif  // wxUSE_MEDIACTRL

namespace {

WXSHOWCASE_PAGE(MediaPage, wxshowcase::core::category::kFrameworks, 70, "Audio and video",
                "Playing media files with seeking and volume control, a WAV file generated "
                "on the fly, and simple sounds.",
                "wxMediaCtrl", "wxMediaEvent", "wxSound", "wxFFile");

}  // namespace
