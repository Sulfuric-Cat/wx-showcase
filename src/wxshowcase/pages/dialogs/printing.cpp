#include "wxshowcase/ui/demo_page.hpp"
#include "wxshowcase/ui/register_page.hpp"

#include <wx/cmndata.h>
#include <wx/dc.h>
#include <wx/html/htmprint.h>
#include <wx/log.h>
#include <wx/print.h>
#include <wx/printdlg.h>

#include <cmath>
#include <memory>

namespace {

using namespace wxshowcase;

// A two-page document: wxWidgets asks for one page at a time and the same
// code draws on the printer, in the preview and into a PDF.
class ReportPrintout : public wxPrintout {
public:
    explicit ReportPrintout(const wxPageSetupDialogData& setup)
        : wxPrintout("wxWidgets Showcase report"), m_setup(setup)
    {
    }

    bool HasPage(int page) override { return page >= 1 && page <= 2; }

    void GetPageInfo(int* minPage, int* maxPage, int* pageFrom, int* pageTo) override
    {
        *minPage = *pageFrom = 1;
        *maxPage = *pageTo = 2;
    }

    bool OnPrintPage(int page) override
    {
        wxDC* dc = GetDC();
        if (!dc)
            return false;

        // Work in a 1000-unit wide coordinate system fitted inside the
        // margins chosen in the page setup dialog, whatever the resolution
        // of the device is.
        const int width = 1000;
        const int height = 1400;
        FitThisSizeToPageMargins(wxSize(width, height), m_setup);

        dc->SetPen(wxPen(wxColour(120, 120, 120), 2));
        dc->SetBrush(*wxTRANSPARENT_BRUSH);
        dc->DrawRectangle(0, 0, width, height);

        dc->SetFont(wxFontInfo(28).Bold().Family(wxFONTFAMILY_SWISS));
        dc->SetTextForeground(wxColour(44, 62, 80));
        dc->DrawText(page == 1 ? "Quarterly report" : "Trend", 40, 40);
        dc->SetFont(wxFontInfo(11).Family(wxFONTFAMILY_SWISS));
        dc->DrawText(wxString::Format("Page %d of 2", page), width - 160, height - 50);

        if (page == 1)
            DrawBars(*dc, wxRect(80, 200, width - 160, 700));
        else
            DrawCurve(*dc, wxRect(80, 200, width - 160, 700));
        return true;
    }

private:
    static void DrawBars(wxDC& dc, const wxRect& area)
    {
        const int values[] = {35, 60, 48, 82};
        const wxColour colours[] = {wxColour(52, 152, 219), wxColour(46, 204, 113),
                                    wxColour(241, 196, 15), wxColour(231, 76, 60)};
        const int barWidth = area.width / 6;
        dc.SetPen(*wxBLACK_PEN);
        dc.DrawLine(area.GetLeft(), area.GetBottom(), area.GetRight(), area.GetBottom());
        for (int i = 0; i < 4; ++i) {
            const int barHeight = area.height * values[i] / 100;
            const int x = area.x + barWidth / 2 + i * barWidth * 3 / 2;
            dc.SetBrush(wxBrush(colours[i]));
            dc.DrawRectangle(x, area.GetBottom() - barHeight, barWidth, barHeight);
            dc.DrawLabel(wxString::Format("Q%d: %d", i + 1, values[i]),
                         wxRect(x, area.GetBottom() + 10, barWidth, 40), wxALIGN_CENTRE);
        }
    }

    static void DrawCurve(wxDC& dc, const wxRect& area)
    {
        dc.SetPen(wxPen(wxColour(200, 200, 200)));
        for (int i = 0; i <= 10; ++i) {
            const int y = area.y + area.height * i / 10;
            dc.DrawLine(area.GetLeft(), y, area.GetRight(), y);
        }
        wxPoint points[101];
        for (int i = 0; i <= 100; ++i) {
            const double x = i / 100.0;
            const double y = 0.5 + 0.4 * std::sin(x * 9.0) * std::exp(-x * 1.5);
            points[i] = wxPoint(area.x + static_cast<int>(x * area.width),
                                area.GetBottom() - static_cast<int>(y * area.height));
        }
        dc.SetPen(wxPen(wxColour(41, 128, 185), 4));
        dc.DrawLines(101, points);
    }

    wxPageSetupDialogData m_setup;
};

const char kHtmlDocument[] =
    "<html><body>"
    "<h1>Printing HTML</h1>"
    "<p>wxHtmlEasyPrinting paginates and prints a HTML document, with headers and footers, "
    "in a couple of lines of code.</p>"
    "<table border=1 cellpadding=4 width='100%'>"
    "<tr><th>Class</th><th>Purpose</th></tr>"
    "<tr><td><tt>wxPrintout</tt></td><td>draws the pages</td></tr>"
    "<tr><td><tt>wxPrinter</tt></td><td>runs a print job</td></tr>"
    "<tr><td><tt>wxPrintPreview</tt></td><td>shows the pages on screen</td></tr>"
    "</table>"
    "<p>Paragraphs, <b>bold</b>, <i>italic</i> and <font color='#2980b9'>coloured</font> text, "
    "lists and tables are supported.</p>"
    "<ul><li>First item</li><li>Second item</li></ul>"
    "</body></html>";

class PrintingPage : public ui::DemoPage {
public:
    explicit PrintingPage(wxWindow* parent);

private:
    // The printer and paper settings, kept between print jobs.
    wxPrintData m_printData;
    wxPageSetupDialogData m_pageSetup;
    std::unique_ptr<wxHtmlEasyPrinting> m_htmlPrinting;
};

PrintingPage::PrintingPage(wxWindow* parent) : DemoPage(parent)
{
    m_printData.SetPaperId(wxPAPER_A4);
    m_pageSetup.SetMarginTopLeft(wxPoint(20, 20));
    m_pageSetup.SetMarginBottomRight(wxPoint(20, 20));

    const auto add = [](wxStaticBoxSizer* section, const wxString& label,
                            std::function<void()> action) {
        section->Add(ui::ActionButton(Box(section), label, std::move(action)), ui::Cell());
    };

    auto* printout = AddSection("wxPrintout: a two-page document drawn with wxDC", wxHORIZONTAL);
    add(printout, "Page setup...", [this] {
        m_pageSetup.SetPrintData(m_printData);
        wxPageSetupDialog dialog(this, &m_pageSetup);
        if (dialog.ShowModal() == wxID_OK) {
            m_pageSetup = dialog.GetPageSetupDialogData();
            m_printData = m_pageSetup.GetPrintData();
            const wxSize paper = m_pageSetup.GetPaperSize();
            wxLogMessage("Paper %d x %d mm, margins %d/%d/%d/%d mm", paper.x, paper.y,
                         m_pageSetup.GetMarginTopLeft().x, m_pageSetup.GetMarginTopLeft().y,
                         m_pageSetup.GetMarginBottomRight().x,
                         m_pageSetup.GetMarginBottomRight().y);
        }
    });
    add(printout, "Preview...", [this] {
        wxPrintDialogData dialogData(m_printData);
        // The second printout is used when Print is pressed in the preview.
        auto* preview = new wxPrintPreview(new ReportPrintout(m_pageSetup),
                                           new ReportPrintout(m_pageSetup), &dialogData);
        if (!preview->IsOk()) {
            delete preview;
            wxLogError("The preview could not be created; is a printer installed?");
            return;
        }
        auto* frame = new wxPreviewFrame(preview, wxGetTopLevelParent(this), "Print preview",
                                         wxDefaultPosition, FromDIP(wxSize(700, 800)));
        frame->Centre();
        frame->InitializeWithModality(wxPreviewFrame_WindowModal);
        frame->Show();
    });
    add(printout, "Print...", [this] {
        wxPrintDialogData dialogData(m_printData);
        wxPrinter printer(&dialogData);
        ReportPrintout report(m_pageSetup);
        // true: show the print dialog first.
        if (printer.Print(this, &report, true)) {
            m_printData = printer.GetPrintDialogData().GetPrintData();
            wxLogMessage("The document was sent to the printer.");
        } else if (wxPrinter::GetLastError() == wxPRINTER_ERROR) {
            wxLogError("Printing failed.");
        } else {
            wxLogMessage("Printing was cancelled.");
        }
    });

    auto* html = AddSection("wxHtmlEasyPrinting: printing HTML", wxHORIZONTAL);
    m_htmlPrinting = std::make_unique<wxHtmlEasyPrinting>("wxWidgets Showcase",
                                                          wxGetTopLevelParent(this));
    // @TITLE@, @PAGENUM@, @PAGESCNT@, @DATE@ and @TIME@ are replaced.
    m_htmlPrinting->SetHeader("<font size=-1>@TITLE@<hr></font>", wxPAGE_ALL);
    m_htmlPrinting->SetFooter("<hr><center><font size=-1>Page @PAGENUM@ of @PAGESCNT@, "
                              "printed on @DATE@</font></center>",
                              wxPAGE_ALL);
    add(html, "Page setup...", [this] { m_htmlPrinting->PageSetup(); });
    add(html, "Preview...", [this] { m_htmlPrinting->PreviewText(kHtmlDocument); });
    add(html, "Print...", [this] { m_htmlPrinting->PrintText(kHtmlDocument); });

    AddNote("The preview works without any printer; with \"Print to file\" the same code "
            "produces a PDF or PostScript file.");
}

WXSHOWCASE_PAGE(PrintingPage, core::category::kDialogs, 50, "Printing",
                "The printing framework: a printout drawing its pages, the page setup and "
                "print dialogs, the print preview and printing of HTML documents.",
                "wxPrintout", "wxPrinter", "wxPrintPreview", "wxPreviewFrame", "wxPrintData",
                "wxPrintDialogData", "wxPageSetupDialog", "wxPageSetupDialogData",
                "wxHtmlEasyPrinting");

}  // namespace
