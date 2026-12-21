// Switch-Backend: virtuelle Controller über libnx hiddbg (HDLS).
// Nur für den Switch-Build; der Host-Build nutzt ein Fake-Backend.
#pragma once

#include <switch.h>

#include "padmanager.h"

namespace pnx {

class HdlsBackend : public IPadBackend {
public:
    // Initialisiert hiddbg und den HDLS-Work-Buffer. Gibt false zurück, wenn der Dienst noch nicht bereit ist
    // (der Aufrufer versucht es dann erneut).
    bool init();
    void shutdown();

    bool attach(int slot, PadType type) override;
    void detach(int slot) override;
    bool setState(int slot, PadType type, const InputState& state) override;
    Presence realPlayer1() override;

private:
    bool ready_ = false;
    bool hidOk_ = false;
    bool sawRealP1_ = false;  // einmal gesehen -> Erkennung gilt als verlässlich
    HiddbgHdlsSessionId session_ = {};
    HiddbgHdlsHandle handles_[kMaxPhones] = {};
    bool have_[kMaxPhones] = {};
};

}  // namespace pnx
