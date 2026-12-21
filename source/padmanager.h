// Verwaltet die Handy-Slots (Spieler 2..8) und gibt Eingaben an ein Backend weiter.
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
    // Legt für den Slot ein virtuelles Gerät an. Rückgabe false bei Fehler.
    virtual bool attach(int slot, PadType type) = 0;
    virtual void detach(int slot) = 0;
    // Rückgabe false, wenn das Gerät nicht mehr gültig ist (dann wird neu angelegt).
    virtual bool setState(int slot, PadType type, const InputState& state) = 0;
    // Ist ein echter Controller als Spieler 1 verbunden?
    virtual Presence realPlayer1() = 0;
};

class PadManager : public WebServer::Handler {
public:
    PadManager(IPadBackend& backend, WebServer& server, int maxPhones, bool requireRealPlayer1);

    bool onOpen(int client) override;
    void onMessage(int client, const uint8_t* data, size_t len) override;
    void onClose(int client) override;

    void tick(uint64_t nowMs);

    int usedSlots() const;

private:
    struct Slot {
        bool used = false;
        int client = -1;
        PadType type = PadType::Pro;
        bool attached = false;
        bool statusKnown = false;
        bool statusActive = false;
        char statusReason[8] = "";
        InputState state;
        bool dirty = false;
        uint64_t lastSendMs = 0;
        uint64_t lastAttachTryMs = 0;
    };

    int slotOfClient(int client) const;
    void sendAssign(int slot);
    void setStatus(int slot, bool active, const char* reason);
    void release(int slot);

    IPadBackend& backend_;
    WebServer& server_;
    int maxPhones_;
    bool requireRealP1_;
    Presence presence_ = Presence::Unknown;
    uint64_t lastGateMs_ = 0;
    Slot slots_[kMaxPhones];
};

}  // namespace pnx
