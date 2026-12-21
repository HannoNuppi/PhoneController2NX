// Kleiner nicht-blockierender HTTP/WebSocket-Server auf POSIX-Sockets.
// Läuft unverändert auf dem Host (Tests) und auf der Switch (libnx bsd-Sockets).
#pragma once

#include <cstddef>
#include <cstdint>

namespace pnx {

uint64_t nowMs();

class WebServer {
public:
    static constexpr int kMaxClients = 16;

    class Handler {
    public:
        virtual ~Handler() {}
        // Neue WebSocket-Verbindung. Rückgabe false = Handler hat abgelehnt (und selbst closeClient aufgerufen).
        virtual bool onOpen(int client) = 0;
        virtual void onMessage(int client, const uint8_t* data, size_t len) = 0;
        virtual void onClose(int client) = 0;
    };

    WebServer();
    ~WebServer();

    // html muss bis stop() gültig bleiben.
    bool start(uint16_t port, Handler* handler, const char* html, size_t htmlLen);
    void stop();
    bool running() const { return listenFd_ >= 0; }
    // true, wenn accept() dauerhaft fehlschlägt (z. B. nach Standby/Netzwechsel): dann stop()+start().
    bool needsRestart() const { return acceptErrors_ >= 50; }

    // Nicht blockierend; regelmäßig (z. B. alle 2 ms) aufrufen.
    void poll();

    void sendText(int client, const char* text);
    void closeClient(int client);

private:
    enum class State : uint8_t { Http, Ws, Closing };

    struct Client {
        int fd = -1;
        State state = State::Http;
        bool wsOpened = false;
        bool closeAfterFlush = false;
        uint64_t openedMs = 0, lastRx = 0, lastPing = 0, closeMs = 0;

        char req[1536];
        size_t reqLen = 0;

        uint8_t in[256];
        size_t inLen = 0;

        uint8_t out[384];
        size_t outOff = 0, outLen = 0;

        const char* body = nullptr;  // statische Antwort (HTML), nach out gesendet
        size_t bodyOff = 0, bodyLen = 0;
    };

    void acceptClients(uint64_t now);
    void service(int ci, uint64_t now);
    bool readClient(int ci, uint64_t now);
    bool processFrames(int ci);
    void handleRequest(int ci, uint64_t now);
    void respondSimple(int ci, int code, const char* reason);
    bool flush(int ci);
    bool queue(Client& c, const uint8_t* data, size_t n);
    void drop(int ci);
    void resetClient(Client& c);

    Client clients_[kMaxClients];
    int listenFd_ = -1;
    int acceptErrors_ = 0;
    Handler* handler_ = nullptr;
    const char* html_ = nullptr;
    size_t htmlLen_ = 0;
};

}  // namespace pnx
