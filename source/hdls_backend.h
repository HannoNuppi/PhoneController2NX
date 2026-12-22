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

    // true: "Doppel-Joy-Con" als zwei zusammengeführte Joy-Con (experimentell), false: als Pro-Controller.
    void setDualPair(bool on) { dualPair_ = on; }

    bool attach(int slot, PadType type) override;
    void detach(int slot) override;
    bool setState(int slot, PadType type, const InputState& state) override;
    Presence realPlayer1() override;

private:
    void logAssignment(int slot);  // Diagnose: Npad-Zuordnung (Rohdaten) ins Log schreiben
    bool attachDevice(int slot, HiddbgHdlsHandle* out, uint8_t deviceType, uint8_t interfaceType);
    bool sendState(int slot, HiddbgHdlsHandle handle, PadType type, uint32_t buttons, int16_t lx, int16_t ly,
                   int16_t rx, int16_t ry);

    bool ready_ = false;
    bool hidOk_ = false;
    bool dualPair_ = false;
    bool sawRealP1_ = false;  // einmal gesehen -> Erkennung gilt als verlässlich
    HiddbgHdlsSessionId session_ = {};
    HiddbgHdlsHandle handles_[kMaxPhones] = {};
    HiddbgHdlsHandle handlesRight_[kMaxPhones] = {};  // nur im Doppel-Joy-Con-Modus "pair"
    bool have_[kMaxPhones] = {};
    bool haveRight_[kMaxPhones] = {};
};

}  // namespace pnx
