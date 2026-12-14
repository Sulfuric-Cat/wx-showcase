#include "wxshowcase/ui/demo_page.hpp"
#include "wxshowcase/ui/register_page.hpp"

#include <wx/log.h>
#include <wx/socket.h>

#include <memory>
#include <string>

namespace {

using namespace wxshowcase;

enum { ID_Server = wxID_HIGHEST + 700, ID_ServerSide, ID_Client, ID_Datagram };

// A TCP echo server and a client talking to it, both in this program and
// both driven by events: nothing here blocks the user interface.
class SocketsPage : public ui::DemoPage {
public:
    explicit SocketsPage(wxWindow* parent);
    ~SocketsPage() override;

private:
    void StartServer();
    void StopServer();
    void OnServerEvent(wxSocketEvent& event);
    void OnServerSideEvent(wxSocketEvent& event);
    void OnClientEvent(wxSocketEvent& event);
    void OnDatagramEvent(wxSocketEvent& event);
    void Connect();
    void Send();
    void SendDatagram();

    wxSocketServer* m_server = nullptr;
    wxSocketClient* m_client = nullptr;
    std::unique_ptr<wxDatagramSocket> m_receiver;
    unsigned short m_port = 0;
    unsigned short m_udpPort = 0;
    int m_connections = 0;

    wxStaticText* m_serverStatus = nullptr;
    wxStaticText* m_clientStatus = nullptr;
    wxTextCtrl* m_message = nullptr;
};

SocketsPage::SocketsPage(wxWindow* parent) : DemoPage(parent)
{
    // --- Server ------------------------------------------------------------
    auto* server = AddSection("wxSocketServer: a TCP server on this machine", wxHORIZONTAL);
    m_serverStatus = ui::Label(Box(server), "Stopped");
    server->Add(ui::ActionButton(Box(server), "Start", [this] { StartServer(); }), ui::Cell());
    server->Add(ui::ActionButton(Box(server), "Stop", [this] { StopServer(); }), ui::Cell());
    server->Add(m_serverStatus, ui::Cell());

    // --- Client ------------------------------------------------------------
    auto* client = AddSection("wxSocketClient: connecting to it and exchanging messages");
    auto* row = new wxBoxSizer(wxHORIZONTAL);
    m_message = new wxTextCtrl(Box(client), wxID_ANY, "hello, server", wxDefaultPosition,
                               FromDIP(wxSize(240, -1)), wxTE_PROCESS_ENTER);
    m_clientStatus = ui::Label(Box(client), "Not connected");
    row->Add(ui::ActionButton(Box(client), "Connect", [this] { Connect(); }), ui::Cell());
    row->Add(m_message, ui::Cell());
    row->Add(ui::ActionButton(Box(client), "Send", [this] { Send(); }), ui::Cell());
    row->Add(ui::ActionButton(Box(client), "Disconnect", [this] {
                 if (m_client) {
                     m_client->Destroy();
                     m_client = nullptr;
                     m_clientStatus->SetLabel("Not connected");
                 }
             }),
             ui::Cell());
    client->Add(row);
    client->Add(m_clientStatus, wxSizerFlags().Border(wxLEFT | wxRIGHT | wxBOTTOM));
    client->Add(ui::Note(Box(client), "The server answers every message with the same text "
                                      "in upper case. Watch the log."),
                wxSizerFlags().Border(wxLEFT | wxRIGHT | wxBOTTOM));
    m_message->Bind(wxEVT_TEXT_ENTER, [this](wxCommandEvent&) { Send(); });

    // --- UDP and names -----------------------------------------------------
    auto* other = AddSection("wxDatagramSocket (UDP) and host names", wxHORIZONTAL);
    other->Add(ui::ActionButton(Box(other), "Send a datagram to ourselves",
                                [this] { SendDatagram(); }),
               ui::Cell());
    other->Add(ui::ActionButton(Box(other), "Resolve \"localhost\"", [] {
                   wxIPV4address address;
                   if (address.Hostname("localhost")) {
                       wxLogMessage("localhost is %s; this machine is \"%s\"",
                                    address.IPAddress(), wxGetFullHostName());
                   } else {
                       wxLogMessage("\"localhost\" could not be resolved");
                   }
               }),
               ui::Cell());

    // The ID given to SetEventHandler() tells the sockets apart.
    Bind(wxEVT_SOCKET, &SocketsPage::OnServerEvent, this, ID_Server);
    Bind(wxEVT_SOCKET, &SocketsPage::OnServerSideEvent, this, ID_ServerSide);
    Bind(wxEVT_SOCKET, &SocketsPage::OnClientEvent, this, ID_Client);
    Bind(wxEVT_SOCKET, &SocketsPage::OnDatagramEvent, this, ID_Datagram);
}

SocketsPage::~SocketsPage()
{
    // Sockets are destroyed with Destroy(), which also cancels their events.
    if (m_client)
        m_client->Destroy();
    if (m_server)
        m_server->Destroy();
}

void SocketsPage::StartServer()
{
    if (m_server)
        return;
    // Port 0 asks the system for any free port, on the loopback interface
    // only: the server is not reachable from other machines.
    wxIPV4address address;
    address.LocalHost();
    address.Service(0);
    m_server = new wxSocketServer(address, wxSOCKET_REUSEADDR);
    if (!m_server->IsOk()) {
        wxLogError("The server could not listen.");
        m_server->Destroy();
        m_server = nullptr;
        return;
    }
    wxIPV4address local;
    m_server->GetLocal(local);
    m_port = local.Service();

    // Ask for an event whenever a client wants to connect.
    m_server->SetEventHandler(*this, ID_Server);
    m_server->SetNotify(wxSOCKET_CONNECTION_FLAG);
    m_server->Notify(true);
    m_serverStatus->SetLabel(wxString::Format("Listening on 127.0.0.1:%d", m_port));
    wxLogMessage("Server listening on port %d", m_port);
}

void SocketsPage::StopServer()
{
    if (!m_server)
        return;
    m_server->Destroy();
    m_server = nullptr;
    m_serverStatus->SetLabel("Stopped");
    wxLogMessage("Server stopped (established connections stay open)");
}

void SocketsPage::OnServerEvent(wxSocketEvent& event)
{
    if (event.GetSocketEvent() != wxSOCKET_CONNECTION || !m_server)
        return;
    // Accept() returns a new socket for the conversation with this client.
    wxSocketBase* connection = m_server->Accept(false);
    if (!connection)
        return;
    wxIPV4address peer;
    connection->GetPeer(peer);
    wxLogMessage("Server: connection %d accepted from %s:%d", ++m_connections, peer.IPAddress(),
                 peer.Service());
    connection->SetEventHandler(*this, ID_ServerSide);
    connection->SetNotify(wxSOCKET_INPUT_FLAG | wxSOCKET_LOST_FLAG);
    connection->Notify(true);
}

void SocketsPage::OnServerSideEvent(wxSocketEvent& event)
{
    wxSocketBase* connection = event.GetSocket();
    if (event.GetSocketEvent() == wxSOCKET_LOST) {
        wxLogMessage("Server: the client closed the connection");
        connection->Destroy();
        return;
    }
    if (event.GetSocketEvent() != wxSOCKET_INPUT)
        return;

    // Read what has arrived without waiting for more.
    char buffer[512];
    connection->SetFlags(wxSOCKET_NOWAIT);
    connection->Read(buffer, sizeof(buffer));
    const size_t received = connection->LastReadCount();
    if (!received)
        return;
    const wxString text = wxString::FromUTF8(buffer, received);
    wxLogMessage("Server: received \"%s\" (%zu bytes), answering", text, received);
    // utf8_string() returns a std::string owning its data (utf8_str() only
    // gives a view into the wxString, which here would be a temporary).
    const std::string reply = text.Upper().utf8_string();
    connection->Write(reply.data(), static_cast<wxUint32>(reply.size()));
}

void SocketsPage::Connect()
{
    if (!m_server) {
        wxLogMessage("Start the server first.");
        return;
    }
    if (m_client)
        m_client->Destroy();
    m_client = new wxSocketClient;
    m_client->SetEventHandler(*this, ID_Client);
    m_client->SetNotify(wxSOCKET_CONNECTION_FLAG | wxSOCKET_INPUT_FLAG | wxSOCKET_LOST_FLAG);
    m_client->Notify(true);

    wxIPV4address address;
    address.LocalHost();
    address.Service(m_port);
    // false: don't wait, the result comes as a wxSOCKET_CONNECTION event
    // (or wxSOCKET_LOST if the connection is refused).
    m_client->Connect(address, false);
    m_clientStatus->SetLabel("Connecting...");
}

void SocketsPage::OnClientEvent(wxSocketEvent& event)
{
    if (event.GetSocket() != m_client)
        return;  // from a socket we have already given up
    switch (event.GetSocketEvent()) {
        case wxSOCKET_CONNECTION:
            m_clientStatus->SetLabel(wxString::Format("Connected to port %d", m_port));
            wxLogMessage("Client: connected");
            break;
        case wxSOCKET_INPUT: {
            char buffer[512];
            m_client->SetFlags(wxSOCKET_NOWAIT);
            m_client->Read(buffer, sizeof(buffer));
            const wxString reply = wxString::FromUTF8(buffer, m_client->LastReadCount());
            m_clientStatus->SetLabel("The server answered: " + reply);
            wxLogMessage("Client: received \"%s\"", reply);
            break;
        }
        case wxSOCKET_LOST:
            m_clientStatus->SetLabel("Connection lost or refused");
            wxLogMessage("Client: connection lost");
            m_client->Destroy();
            m_client = nullptr;
            break;
        default:
            break;
    }
}

void SocketsPage::Send()
{
    if (!m_client || !m_client->IsConnected()) {
        wxLogMessage("Connect first.");
        return;
    }
    const std::string data = m_message->GetValue().utf8_string();
    m_client->Write(data.data(), static_cast<wxUint32>(data.size()));
    if (m_client->Error())
        wxLogMessage("Client: the message could not be sent");
    else
        wxLogMessage("Client: sent %u bytes", m_client->LastWriteCount());
}

void SocketsPage::SendDatagram()
{
    // UDP has no connections: a socket bound to a port receives whatever is
    // sent to that port.
    if (!m_receiver) {
        wxIPV4address address;
        address.LocalHost();
        address.Service(0);
        m_receiver = std::make_unique<wxDatagramSocket>(address);
        if (!m_receiver->IsOk()) {
            wxLogError("The UDP socket could not be created.");
            m_receiver.reset();
            return;
        }
        wxIPV4address local;
        m_receiver->GetLocal(local);
        m_udpPort = local.Service();
        m_receiver->SetEventHandler(*this, ID_Datagram);
        m_receiver->SetNotify(wxSOCKET_INPUT_FLAG);
        m_receiver->Notify(true);
    }

    wxIPV4address any;
    any.LocalHost();
    any.Service(0);
    wxDatagramSocket sender(any);
    wxIPV4address destination;
    destination.LocalHost();
    destination.Service(m_udpPort);
    const char message[] = "a UDP datagram";
    sender.SendTo(destination, message, sizeof(message) - 1);
    wxLogMessage("UDP: %u bytes sent to port %d", sender.LastWriteCount(), m_udpPort);
}

void SocketsPage::OnDatagramEvent(wxSocketEvent& event)
{
    if (event.GetSocketEvent() != wxSOCKET_INPUT || !m_receiver)
        return;
    char buffer[512];
    wxIPV4address sender;
    m_receiver->RecvFrom(sender, buffer, sizeof(buffer));
    wxLogMessage("UDP: received \"%s\" from %s:%d",
                 wxString::FromUTF8(buffer, m_receiver->LastReadCount()), sender.IPAddress(),
                 sender.Service());
}

WXSHOWCASE_PAGE(SocketsPage, core::category::kConcurrency, 20, "Sockets",
                "An event-driven TCP server and client exchanging messages inside the "
                "program, UDP datagrams and host name resolution.",
                "wxSocketServer", "wxSocketClient", "wxSocketBase", "wxSocketEvent",
                "wxDatagramSocket", "wxIPV4address");

}  // namespace
