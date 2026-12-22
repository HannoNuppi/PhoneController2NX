// Host-Testserver: derselbe Webserver und PadManager wie auf der Switch,
// aber mit einem Fake-Backend, das Eingaben auf stdout ausgibt.
//
//   ./host_server [web/index.html] [port]
//   kill -USR1 <pid>   schaltet "echter Controller als Spieler 1" um (Standard: vorhanden)
//   Steuerdateien (wie auf der Switch): $PNX_DIR/cmd.txt (Befehle), $PNX_DIR/status.txt (Status), Standard /tmp/pnx
#include <signal.h>
#include <sys/stat.h>
#include <unistd.h>

#include <cstdio>
#include <cstdlib>
#include <string>

#include "../source/config.h"
#include "../source/control.h"
#include "../source/padmanager.h"
#include "../source/webserver.h"

using namespace pnx;

static volatile sig_atomic_t g_p1 = 1;
static volatile sig_atomic_t g_stop = 0;

static void onUsr1(int) { g_p1 = !g_p1; }
static void onTerm(int) { g_stop = 1; }

class FakeBackend : public IPadBackend {
public:
    bool attach(int slot, PadType type) override {
        printf("ATTACH slot=%d type=%d\n", slot, (int)type);
        fflush(stdout);
        return true;
    }
    void detach(int slot) override {
        printf("DETACH slot=%d\n", slot);
        fflush(stdout);
    }
    bool setState(int slot, PadType, const InputState& s) override {
        if (s != last_[slot]) {
            printf("STATE slot=%d buttons=0x%05x L=(%d,%d) R=(%d,%d)\n", slot, s.buttons, s.lx, s.ly, s.rx, s.ry);
            fflush(stdout);
            last_[slot] = s;
        }
        return true;
    }
    Presence realPlayer1() override { return g_p1 ? Presence::Yes : Presence::No; }

private:
    InputState last_[kMaxPhones];
};

static std::string readFile(const char* path) {
    std::string out;
    FILE* f = fopen(path, "rb");
    if (!f) return out;
    char buf[4096];
    size_t n;
    while ((n = fread(buf, 1, sizeof(buf), f)) > 0) out.append(buf, n);
    fclose(f);
    return out;
}

int main(int argc, char** argv) {
    const char* htmlPath = argc > 1 ? argv[1] : "web/index.html";
    uint16_t port = argc > 2 ? (uint16_t)atoi(argv[2]) : 8080;

    signal(SIGUSR1, onUsr1);
    signal(SIGTERM, onTerm);
    signal(SIGINT, onTerm);
    signal(SIGPIPE, SIG_IGN);

    std::string html = readFile(htmlPath);
    if (html.empty()) {
        fprintf(stderr, "Konnte %s nicht lesen\n", htmlPath);
        return 1;
    }

    FakeBackend backend;
    WebServer server;
    Config cfg;
    const char* dir = getenv("PNX_DIR") ? getenv("PNX_DIR") : "/tmp/pnx";
    std::string cmdPath = std::string(dir) + "/cmd.txt";
    std::string statusPath = std::string(dir) + "/status.txt";
    std::string cfgPath = std::string(dir) + "/config.ini";
    mkdir(dir, 0777);
    cfg = loadConfig(cfgPath.c_str());
    PadManager pads(backend, server, cfg.maxPlayers, true);

    if (!server.start(port, &pads, html.c_str(), html.size())) {
        fprintf(stderr, "Server konnte nicht auf Port %u starten\n", port);
        return 1;
    }
    printf("host server läuft auf http://127.0.0.1:%u\n", port);
    fflush(stdout);

    uint32_t lastRev = ~0u;
    uint64_t lastCmd = 0;
    while (!g_stop) {
        server.poll();
        uint64_t now = nowMs();
        pads.tick(now);
        if (now - lastCmd >= 100) {
            lastCmd = now;
            pollCommands(cmdPath.c_str(), pads, cfg, cfgPath.c_str());
        }
        if (pads.revision() != lastRev) {
            lastRev = pads.revision();
            writeStatusFile(statusPath.c_str(), 0x0100007f, port, pads);
        }
        usleep(2000);
    }
    server.stop();
    return 0;
}
