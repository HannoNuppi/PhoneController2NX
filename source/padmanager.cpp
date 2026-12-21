#include "padmanager.h"

#include <cstdio>
#include <cstring>

#include "log.h"

namespace pnx {

static constexpr uint64_t kGateIntervalMs = 500;
static constexpr uint64_t kAttachRetryMs = 1000;
static constexpr uint64_t kMinSendIntervalMs = 8;
static constexpr uint64_t kKeepAliveMs = 500;

PadManager::PadManager(IPadBackend& backend, WebServer& server, int maxPhones, bool requireRealPlayer1)
    : backend_(backend),
      server_(server),
      maxPhones_(maxPhones < 1 ? 1 : (maxPhones > kMaxPhones ? kMaxPhones : maxPhones)),
      requireRealP1_(requireRealPlayer1) {}

int PadManager::slotOfClient(int client) const {
    for (int i = 0; i < kMaxPhones; i++) {
        if (slots_[i].used && slots_[i].client == client) return i;
    }
    return -1;
}

int PadManager::usedSlots() const {
    int n = 0;
    for (const auto& s : slots_) n += s.used ? 1 : 0;
    return n;
}

void PadManager::sendAssign(int slot) {
    char buf[96];
    // Slot 0 = Spieler 2, da Spieler 1 immer ein echter Controller ist.
    formatAssign(buf, sizeof(buf), slot + 2, slots_[slot].type);
    server_.sendText(slots_[slot].client, buf);
}

void PadManager::setStatus(int slot, bool active, const char* reason) {
    Slot& s = slots_[slot];
    if (s.statusKnown && s.statusActive == active && strcmp(s.statusReason, reason) == 0) return;
    s.statusKnown = true;
    s.statusActive = active;
    snprintf(s.statusReason, sizeof(s.statusReason), "%s", reason);

    char buf[96];
    formatStatus(buf, sizeof(buf), active, reason);
    server_.sendText(s.client, buf);
}

bool PadManager::onOpen(int client) {
    int slot = -1;
    for (int i = 0; i < maxPhones_; i++) {
        if (!slots_[i].used) {
            slot = i;
            break;
        }
    }
    if (slot < 0) {
        server_.sendText(client, kFullMessage);
        server_.closeClient(client);
        return false;
    }

    Slot& s = slots_[slot];
    s = Slot();
    s.used = true;
    s.client = client;
    sendAssign(slot);
    LOG("Handy verbunden: Spieler %d (client %d)", slot + 2, client);
    return true;
}

void PadManager::release(int slot) {
    Slot& s = slots_[slot];
    if (s.attached) backend_.detach(slot);
    s = Slot();
}

void PadManager::onClose(int client) {
    int slot = slotOfClient(client);
    if (slot < 0) return;
    LOG("Handy getrennt: Spieler %d", slot + 2);
    release(slot);
}

void PadManager::onMessage(int client, const uint8_t* data, size_t len) {
    int slot = slotOfClient(client);
    if (slot < 0) return;
    Slot& s = slots_[slot];

    ClientMessage m = parseClientMessage(data, len);
    switch (m.kind) {
        case ParseKind::State:
            s.state = sanitizeForType(m.state, s.type);
            s.dirty = true;
            break;
        case ParseKind::SetType:
            if (m.type != s.type) {
                LOG("Spieler %d wechselt Controller-Typ auf %d", slot + 2, (int)m.type);
                if (s.attached) {
                    backend_.detach(slot);
                    s.attached = false;
                }
                s.type = m.type;
                s.state = InputState();
                s.dirty = true;
                s.lastAttachTryMs = 0;  // sofort neu anlegen
                sendAssign(slot);
            }
            break;
        case ParseKind::Invalid:
            break;  // ignorieren
    }
}

void PadManager::tick(uint64_t now) {
    if (now - lastGateMs_ >= kGateIntervalMs) {
        lastGateMs_ = now;
        presence_ = backend_.realPlayer1();
    }
    // Ohne verlässliche Erkennung (Unknown) wird nicht blockiert.
    bool gateOpen = !requireRealP1_ || presence_ != Presence::No;

    for (int i = 0; i < kMaxPhones; i++) {
        Slot& s = slots_[i];
        if (!s.used) continue;

        if (!s.attached) {
            if (!gateOpen) {
                setStatus(i, false, "p1");
                continue;
            }
            if (now - s.lastAttachTryMs < kAttachRetryMs && s.lastAttachTryMs != 0) continue;
            s.lastAttachTryMs = now ? now : 1;
            if (backend_.attach(i, s.type)) {
                s.attached = true;
                s.dirty = true;
                s.lastSendMs = 0;
                setStatus(i, true, "");
                LOG("Spieler %d aktiv (Typ %d)", i + 2, (int)s.type);
            } else {
                setStatus(i, false, "attach");
            }
            continue;
        }

        if (!gateOpen) {
            LOG("Spieler 1 (echter Controller) fehlt -> Spieler %d wird getrennt", i + 2);
            backend_.detach(i);
            s.attached = false;
            setStatus(i, false, "p1");
            continue;
        }

        bool due = s.dirty ? (now - s.lastSendMs >= kMinSendIntervalMs) : (now - s.lastSendMs >= kKeepAliveMs);
        if (due) {
            s.lastSendMs = now;
            s.dirty = false;
            if (!backend_.setState(i, s.type, s.state)) {
                LOG("setState fehlgeschlagen für Spieler %d -> neu anlegen", i + 2);
                backend_.detach(i);
                s.attached = false;
                s.lastAttachTryMs = 0;
            }
        }
    }
}

}  // namespace pnx
