#include "padmanager.h"

#include <cstdio>
#include <cstring>

#include "log.h"

namespace pnx {

static constexpr uint64_t kGateIntervalMs = 500;
static constexpr uint64_t kAttachRetryMs = 1000;
static constexpr uint64_t kMinSendIntervalMs = 8;
static constexpr uint64_t kKeepAliveMs = 500;

static int clampLimit(int phoneSlots) {
    return phoneSlots < 1 ? 1 : (phoneSlots > kMaxPhones ? kMaxPhones : phoneSlots);
}

PadManager::PadManager(IPadBackend& backend, WebServer& server, int maxPlayers, bool requireRealPlayer1)
    : backend_(backend), server_(server), limit_(clampLimit(maxPlayers - 1)), requireRealP1_(requireRealPlayer1) {
    for (int& o : slotOwner_) o = -1;
}

int PadManager::entryOfClient(int client) const {
    for (int i = 0; i < kMaxEntries; i++) {
        if (entries_[i].used && entries_[i].client == client) return i;
    }
    return -1;
}

int PadManager::phoneCount() const {
    int n = 0;
    for (const auto& e : entries_) n += e.used ? 1 : 0;
    return n;
}

int PadManager::seatedCount() const {
    int n = 0;
    for (const auto& e : entries_) n += (e.used && e.slot >= 0) ? 1 : 0;
    return n;
}

int PadManager::queuedCount() const { return phoneCount() - seatedCount(); }

// Wartende Einträge nach Reihenfolge sortiert (Insertion Sort, höchstens 24 Einträge).
int PadManager::sortedQueue(int* out) const {
    int n = 0;
    for (int i = 0; i < kMaxEntries; i++) {
        if (!entries_[i].used || entries_[i].slot >= 0) continue;
        int j = n++;
        while (j > 0 && entries_[out[j - 1]].qseq > entries_[i].qseq) {
            out[j] = out[j - 1];
            j--;
        }
        out[j] = i;
    }
    return n;
}

void PadManager::seat(int e, int slot) {
    Entry& en = entries_[e];
    en.slot = slot;
    slotOwner_[slot] = e;
    en.attached = false;
    en.statusKnown = false;
    en.lastAttachTryMs = 0;
    en.dirty = true;
    LOG("Handy %d sitzt auf Platz Spieler %d", en.client, slot + 2);
}

void PadManager::unseat(int e) {
    Entry& en = entries_[e];
    if (en.slot < 0) return;
    if (en.attached) backend_.detach(en.slot);
    en.attached = false;
    slotOwner_[en.slot] = -1;
    en.slot = -1;
    en.statusKnown = false;
}

// Freie Plätze (unterhalb des Limits) von vorne aus der Warteschlange füllen.
void PadManager::fillSlots() {
    int q[kMaxEntries];
    int nq = sortedQueue(q);
    int next = 0;
    for (int s = 0; s < limit_ && next < nq; s++) {
        if (slotOwner_[s] < 0) seat(q[next++], s);
    }
}

void PadManager::sendAssign(int e) {
    Entry& en = entries_[e];
    char buf[96];
    formatAssign(buf, sizeof(buf), en.slot + 2, en.type);  // Platz 0 = Spieler 2, Spieler 1 ist echt
    server_.sendText(en.client, buf);
    en.sentPlayer = en.slot + 2;
    en.sentPos = -1;
    en.sentTotal = -1;
}

// Meldet jedem Handy seine aktuelle Lage (Spielernummer oder Warteschlangenplatz), aber nur bei Änderung.
void PadManager::notifyAll() {
    for (int i = 0; i < kMaxEntries; i++) {
        Entry& en = entries_[i];
        if (en.used && en.slot >= 0 && en.sentPlayer != en.slot + 2) sendAssign(i);
    }
    int q[kMaxEntries];
    int nq = sortedQueue(q);
    for (int k = 0; k < nq; k++) {
        Entry& en = entries_[q[k]];
        int pos = k + 1;
        if (en.sentPlayer != 0 || en.sentPos != pos || en.sentTotal != nq) {
            char buf[96];
            formatQueue(buf, sizeof(buf), pos, nq);
            server_.sendText(en.client, buf);
            en.sentPlayer = 0;
            en.sentPos = pos;
            en.sentTotal = nq;
        }
    }
}

void PadManager::setStatus(int e, bool active, const char* reason) {
    Entry& en = entries_[e];
    if (en.statusKnown && en.statusActive == active && strcmp(en.statusReason, reason) == 0) return;
    en.statusKnown = true;
    en.statusActive = active;
    snprintf(en.statusReason, sizeof(en.statusReason), "%s", reason);

    char buf[96];
    formatStatus(buf, sizeof(buf), active, reason);
    server_.sendText(en.client, buf);
}

bool PadManager::onOpen(int client) {
    int e = -1;
    for (int i = 0; i < kMaxEntries; i++) {
        if (!entries_[i].used) {
            e = i;
            break;
        }
    }
    if (e < 0) {
        server_.sendText(client, kFullMessage);
        server_.closeClient(client);
        return false;
    }

    Entry& en = entries_[e];
    en = Entry();
    en.used = true;
    en.client = client;
    en.qseq = nextSeq_++;

    LOG("Handy verbunden (client %d)", client);
    fillSlots();
    notifyAll();
    revision_++;
    return true;
}

void PadManager::onClose(int client) {
    int e = entryOfClient(client);
    if (e < 0) return;
    LOG("Handy getrennt (client %d, Platz %d)", client, entries_[e].slot);
    unseat(e);
    entries_[e] = Entry();
    fillSlots();  // der nächste Wartende rückt auf
    notifyAll();
    revision_++;
}

void PadManager::onMessage(int client, const uint8_t* data, size_t len) {
    int e = entryOfClient(client);
    if (e < 0) return;
    Entry& en = entries_[e];

    ClientMessage m = parseClientMessage(data, len);
    switch (m.kind) {
        case ParseKind::State:
            en.state = sanitizeForType(m.state, en.type);
            en.dirty = true;
            break;
        case ParseKind::SetType:
            if (m.type != en.type) {
                LOG("Handy %d wechselt Controller-Typ auf %d", client, (int)m.type);
                if (en.attached) {
                    backend_.detach(en.slot);
                    en.attached = false;
                }
                en.type = m.type;
                en.state = InputState();
                en.dirty = true;
                en.lastAttachTryMs = 0;  // sofort neu anlegen
                if (en.slot >= 0) sendAssign(e);
            }
            break;
        case ParseKind::Invalid:
            break;
    }
}

void PadManager::setMaxPlayers(int maxPlayers) {
    int newLimit = clampLimit(maxPlayers - 1);
    if (newLimit == limit_) return;
    LOG("Spielerzahl: %d -> %d", limit_ + 1, newLimit + 1);

    // Beim Verkleinern verlieren die höchsten Plätze ihre Spieler; sie rücken an den Anfang der Warteschlange,
    // und zwar in der Reihenfolge ihrer Plätze.
    for (int s = kMaxPhones - 1; s >= newLimit; s--) {
        int e = slotOwner_[s];
        if (e < 0) continue;
        unseat(e);
        entries_[e].qseq = --frontSeq_;
    }
    limit_ = newLimit;
    fillSlots();
    notifyAll();
    revision_++;
}

bool PadManager::rotate() {
    int q[kMaxEntries];
    int nq = sortedQueue(q);
    if (nq == 0) {
        LOG("Rotation: niemand wartet");
        return false;
    }

    // Neue Reihenfolge: erst die Wartenden, dahinter die bisherigen Spieler (nach Platz).
    int order[kMaxEntries];
    int n = 0;
    for (int k = 0; k < nq; k++) order[n++] = q[k];
    int oldPlayers = 0;
    for (int s = 0; s < kMaxPhones; s++) {
        if (slotOwner_[s] >= 0) {
            order[n++] = slotOwner_[s];
            oldPlayers++;
        }
    }
    int seatedNow = n < limit_ ? n : limit_;  // die ersten so vielen spielen ab jetzt

    // 1. Spieler, die nicht in den vorderen Plätzen landen, verlassen ihren Platz.
    for (int i = seatedNow; i < n; i++) {
        if (entries_[order[i]].slot >= 0) unseat(order[i]);
    }
    // 2. Alle, die nicht spielen, bekommen ihre neue Warteschlangen-Reihenfolge.
    for (int i = seatedNow; i < n; i++) entries_[order[i]].qseq = nextSeq_++;
    // 3. Wartende aus den vorderen Plätzen setzen sich auf freie Plätze (niedrigster zuerst);
    //    Spieler, die bleiben, behalten ihren Platz und damit ihr virtuelles Gerät.
    for (int i = 0; i < seatedNow; i++) {
        int e = order[i];
        if (entries_[e].slot >= 0) continue;
        for (int s = 0; s < limit_; s++) {
            if (slotOwner_[s] < 0) {
                seat(e, s);
                break;
            }
        }
    }

    LOG("Rotation: %d Wartende, %d bisherige Spieler", nq, oldPlayers);
    notifyAll();
    revision_++;
    return true;
}

void PadManager::tick(uint64_t now) {
    if (now - lastGateMs_ >= kGateIntervalMs) {
        lastGateMs_ = now;
        presence_ = backend_.realPlayer1();
    }
    // Ohne verlässliche Erkennung (Unknown) wird nicht blockiert.
    bool gateOpen = !requireRealP1_ || presence_ != Presence::No;

    for (int s = 0; s < kMaxPhones; s++) {
        int e = slotOwner_[s];
        if (e < 0) continue;
        Entry& en = entries_[e];

        if (!en.attached) {
            if (!gateOpen) {
                setStatus(e, false, "p1");
                continue;
            }
            if (en.lastAttachTryMs != 0 && now - en.lastAttachTryMs < kAttachRetryMs) continue;
            en.lastAttachTryMs = now ? now : 1;
            if (backend_.attach(s, en.type)) {
                en.attached = true;
                en.dirty = true;
                en.lastSendMs = 0;
                setStatus(e, true, "");
                LOG("Spieler %d aktiv (Typ %d)", s + 2, (int)en.type);
            } else {
                setStatus(e, false, "attach");
            }
            continue;
        }

        if (!gateOpen) {
            LOG("Spieler 1 (echter Controller) fehlt -> Spieler %d wird getrennt", s + 2);
            backend_.detach(s);
            en.attached = false;
            setStatus(e, false, "p1");
            continue;
        }

        bool due = en.dirty ? (now - en.lastSendMs >= kMinSendIntervalMs) : (now - en.lastSendMs >= kKeepAliveMs);
        if (due) {
            en.lastSendMs = now;
            en.dirty = false;
            if (!backend_.setState(s, en.type, en.state)) {
                LOG("setState fehlgeschlagen für Spieler %d -> neu anlegen", s + 2);
                backend_.detach(s);
                en.attached = false;
                en.lastAttachTryMs = 0;
            }
        }
    }
}

}  // namespace pnx
