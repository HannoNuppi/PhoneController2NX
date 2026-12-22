// Verwaltet verbundene Handys: Spielerplätze (Spieler 2..8), Warteschlange und Rotation.
// Das Backend (libnx hiddbg auf der Switch, Fake auf dem Host) ist austauschbar.
#pragma once

#include <cstdint>

#include "protocol.h"
#include "webserver.h"

namespace pnx {

enum class Presence { Yes, No, Unknown };

class IPadBackend {
public:
    virtual ~IPadBackend() {}
    // Legt für den Platz ein virtuelles Gerät an. Rückgabe false bei Fehler.
    virtual bool attach(int slot, PadType type) = 0;
    virtual void detach(int slot) = 0;
    // Rückgabe false, wenn das Gerät nicht mehr gültig ist (dann wird neu angelegt).
    virtual bool setState(int slot, PadType type, const InputState& state) = 0;
    // Ist ein echter Controller als Spieler 1 verbunden?
    virtual Presence realPlayer1() = 0;
};

// Gleichzeitig verbundene Handys (Spieler plus Warteschlange).
constexpr int kMaxEntries = 24;

class PadManager : public WebServer::Handler {
public:
    // maxPlayers: Spieler insgesamt inklusive Spieler 1 (2..8). Handy-Plätze = maxPlayers - 1.
    PadManager(IPadBackend& backend, WebServer& server, int maxPlayers, bool requireRealPlayer1);

    bool onOpen(int client) override;
    void onMessage(int client, const uint8_t* data, size_t len) override;
    void onClose(int client) override;

    void tick(uint64_t nowMs);

    // ---- Steuerung (Overlay, Konfiguration) ----

    // Setzt die Spielerzahl (inklusive Spieler 1), z. B. 4 oder 8. Wird auf 2..8 begrenzt.
    // Beim Verkleinern gehen die Handys auf den höchsten Plätzen an den Anfang der Warteschlange.
    void setMaxPlayers(int maxPlayers);
    int maxPlayers() const { return limit_ + 1; }

    // Alle aktuellen Spieler wandern ans Ende der Warteschlange, danach werden die Plätze von vorne
    // aus der Warteschlange aufgefüllt. Rückgabe false, wenn niemand wartet (dann ändert sich nichts).
    bool rotate();

    int phoneCount() const;
    int seatedCount() const;
    int queuedCount() const;
    // Zählt bei jeder Änderung an Spielern oder Warteschlange hoch (löst z. B. das Schreiben der Statusdatei aus).
    uint32_t revision() const { return revision_; }

private:
    struct Entry {
        bool used = false;
        int client = -1;
        PadType type = PadType::Pro;
        int slot = -1;       // Platz 0..6 (= Spieler 2..8), -1 = Warteschlange
        int64_t qseq = 0;    // Reihenfolge in der Warteschlange, kleiner = weiter vorne
        bool attached = false;

        // zuletzt an das Handy gemeldet
        int sentPlayer = -1;  // Spielernummer, 0 = Warteschlange
        int sentPos = -1;
        int sentTotal = -1;
        bool statusKnown = false;
        bool statusActive = false;
        char statusReason[8] = "";

        InputState state;
        bool dirty = false;
        uint64_t lastSendMs = 0;
        uint64_t lastAttachTryMs = 0;
    };

    int entryOfClient(int client) const;
    int sortedQueue(int* out) const;
    void seat(int e, int slot);
    void unseat(int e);
    void fillSlots();
    void notifyAll();
    void sendAssign(int e);
    void setStatus(int e, bool active, const char* reason);

    IPadBackend& backend_;
    WebServer& server_;
    int limit_;  // Anzahl Handy-Plätze, 1..7
    bool requireRealP1_;
    Presence presence_ = Presence::Unknown;
    uint64_t lastGateMs_ = 0;
    uint32_t revision_ = 0;
    int64_t nextSeq_ = 1;
    int64_t frontSeq_ = 0;
    int slotOwner_[kMaxPhones];
    Entry entries_[kMaxEntries];
};

}  // namespace pnx
