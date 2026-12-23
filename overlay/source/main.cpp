// PhoneController2NX Overlay (Tesla/Ultrahand): QR-Code, Spieleranzahl (4/8) und Spielerrotation.
// Spricht ueber Dateien mit dem Sysmodule (siehe source/control.h):
//   liest  sdmc:/config/phonecontroller2nx/status.txt
//   schreibt Befehle nach sdmc:/config/phonecontroller2nx/cmd.txt
#define TESLA_INIT_IMPL
#include <tesla.hpp>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#include "qr.h"

namespace {

constexpr const char* kStatusPath = "sdmc:/config/phonecontroller2nx/status.txt";
constexpr const char* kCmdPath = "sdmc:/config/phonecontroller2nx/cmd.txt";

struct Status {
    bool fileOk = false;
    char url[96] = "";  // leer = kein Netzwerk
    int maxPlayers = 0;
    int seated = 0;
    int queued = 0;
    int phones = 0;
};

Status readStatus() {
    Status st;
    FILE* f = fopen(kStatusPath, "r");
    if (!f) return st;
    char line[128];
    bool first = true;
    while (fgets(line, sizeof(line), f)) {
        line[strcspn(line, "\r\n")] = 0;
        if (first) {
            first = false;
            st.fileOk = true;
            if (!strncmp(line, "http://", 7)) snprintf(st.url, sizeof(st.url), "%s", line);
            continue;
        }
        const char* eq = strchr(line, '=');
        if (!eq) continue;
        int v = atoi(eq + 1);
        if (!strncmp(line, "max_players=", 12)) st.maxPlayers = v;
        else if (!strncmp(line, "seated=", 7)) st.seated = v;
        else if (!strncmp(line, "queued=", 7)) st.queued = v;
        else if (!strncmp(line, "phones=", 7)) st.phones = v;
    }
    fclose(f);
    return st;
}

bool sendCommand(const char* cmd) {
    FILE* f = fopen(kCmdPath, "a");
    if (!f) return false;
    fprintf(f, "%s\n", cmd);
    fclose(f);
    return true;
}

const tsl::Color kWhite = tsl::Color(0xF, 0xF, 0xF, 0xF);
const tsl::Color kBlack = tsl::Color(0x0, 0x0, 0x0, 0xF);

class MainGui : public tsl::Gui {
public:
    MainGui() {}

    tsl::elm::Element* createUI() override {
        auto* frame = new tsl::elm::OverlayFrame("PhoneController2NX", "Handys als Controller");
        auto* list = new tsl::elm::List();

        // QR-Code und Adresse
        list->addItem(new tsl::elm::CustomDrawer([this](tsl::gfx::Renderer* r, s32 x, s32 y, s32 w, s32 h) {
            drawQr(r, x, y, w, h);
        }), 320);

        list->addItem(new tsl::elm::CategoryHeader("Spiel"));

        playersItem_ = new tsl::elm::ListItem("Spieleranzahl");
        playersItem_->setClickListener([this](u64 keys) {
            if (keys & HidNpadButton_A) {
                // Zwischen 4 und 8 Spielern umschalten (Spieler 1 = echter Controller)
                sendCommand(status_.maxPlayers > 4 ? "players 4" : "players 8");
                nextRead_ = 20;  // Sysmodule braucht etwa 250 ms, bald neu lesen
                return true;
            }
            return false;
        });
        list->addItem(playersItem_);

        auto* rotate = new tsl::elm::ListItem("Spieler rotieren");
        rotate->setClickListener([this](u64 keys) {
            if (keys & HidNpadButton_A) {
                sendCommand("rotate");
                nextRead_ = 20;
                return true;
            }
            return false;
        });
        list->addItem(rotate);

        list->addItem(new tsl::elm::CategoryHeader("Status"));
        seatedItem_ = new tsl::elm::ListItem("Handys am Spielen");
        queueItem_ = new tsl::elm::ListItem("Warteschlange");
        list->addItem(seatedItem_);
        list->addItem(queueItem_);

        frame->setContent(list);
        refresh();
        return frame;
    }

    void update() override {
        if (--nextRead_ <= 0) {
            nextRead_ = 60;  // etwa einmal pro Sekunde
            refresh();
        }
    }

private:
    void refresh() {
        status_ = readStatus();
        char buf[48];
        snprintf(buf, sizeof(buf), "%d", status_.maxPlayers);
        playersItem_->setValue(status_.maxPlayers ? buf : "?");
        snprintf(buf, sizeof(buf), "%d von %d", status_.seated, status_.maxPlayers > 0 ? status_.maxPlayers - 1 : 0);
        seatedItem_->setValue(status_.fileOk ? buf : "?");
        snprintf(buf, sizeof(buf), "%d", status_.queued);
        queueItem_->setValue(status_.fileOk ? buf : "?");

        if (strcmp(status_.url, qrUrl_) != 0) {  // QR nur bei geaenderter Adresse neu berechnen
            snprintf(qrUrl_, sizeof(qrUrl_), "%s", status_.url);
            qrSize_ = status_.url[0] ? pnx::qrEncode(status_.url, modules_) : 0;
        }
    }

    void drawQr(tsl::gfx::Renderer* r, s32 x, s32 y, s32 w, s32 h) {
        if (!qrSize_) {
            const char* msg = status_.fileOk ? (status_.url[0] ? "Adresse zu lang" : "Kein Netzwerk")
                                             : "Sysmodule nicht gestartet?";
            r->drawString(msg, false, x + 20, y + 60, 20, r->a(tsl::Color(0xF, 0x8, 0x8, 0xF)));
            return;
        }
        constexpr int kQuiet = 4;
        const int dim = qrSize_ + 2 * kQuiet;
        int ms = (h - 40) / dim;  // Modulgroesse in Pixeln
        if (ms * dim > w - 20) ms = (w - 20) / dim;
        if (ms < 2) ms = 2;
        const int side = ms * dim;
        const int ox = x + (w - side) / 2;
        const int oy = y + 4;

        r->drawRect(ox, oy, side, side, r->a(kWhite));  // helle Flaeche inkl. Ruhezone
        for (int my = 0; my < qrSize_; my++) {
            int mx = 0;
            while (mx < qrSize_) {  // zusammenhaengende dunkle Module einer Zeile als ein Rechteck
                if (!modules_[my * qrSize_ + mx]) {
                    mx++;
                    continue;
                }
                int run = 1;
                while (mx + run < qrSize_ && modules_[my * qrSize_ + mx + run]) run++;
                r->drawRect(ox + (kQuiet + mx) * ms, oy + (kQuiet + my) * ms, run * ms, ms, r->a(kBlack));
                mx += run;
            }
        }
        r->drawString(status_.url, false, x + 10, oy + side + 24, 18, r->a(kWhite));
    }

    Status status_;
    char qrUrl_[96] = {1};
    int qrSize_ = 0;
    uint8_t modules_[pnx::kQrMaxSize * pnx::kQrMaxSize] = {};
    int nextRead_ = 0;
    tsl::elm::ListItem* playersItem_ = nullptr;
    tsl::elm::ListItem* seatedItem_ = nullptr;
    tsl::elm::ListItem* queueItem_ = nullptr;
};

class PnxOverlay : public tsl::Overlay {
public:
    void initServices() override { fsdevMountSdmc(); }
    void exitServices() override { fsdevUnmountDevice("sdmc"); }
    std::unique_ptr<tsl::Gui> loadInitialGui() override { return initially<MainGui>(); }
};

}  // namespace

int main(int argc, char** argv) { return tsl::loop<PnxOverlay>(argc, argv); }
