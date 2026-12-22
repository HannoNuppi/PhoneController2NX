// ACHTUNG: Dieser Teil nutzt libnx-Strukturen (hiddbg), die hier ohne Hardware und ohne
// devkitPro entwickelt wurden. Er ist bewusst klein und von der Logik getrennt, damit
// Anpassungen an die libnx-Version (>= 4.x, wie im devkitpro/devkita64-Image) nur hier nötig sind.
#include "hdls_backend.h"

#include <cstddef>
#include <cstdio>
#include <cstring>

#include "log.h"

namespace pnx {

namespace {

// HDLS-Work-Buffer: seitenausgerichtet, genau eine Seite.
alignas(0x1000) u8 g_hdlsWorkBuffer[0x1000];

// Je Spieler eine Gehäusefarbe (Spieler 2..8), passend zur Web-Oberfläche.
const uint32_t kPlayerColors[kMaxPhones] = {
    0xFF4554, 0x35C8FF, 0xFFD23F, 0x5BE37D, 0xC07BFF, 0xFF9A3D, 0xF06FB7,
};

uint32_t rgba(uint32_t rgb) {
    // libnx erwartet RGBA8 als R | G<<8 | B<<16 | A<<24
    uint32_t r = (rgb >> 16) & 0xFF, g = (rgb >> 8) & 0xFF, b = rgb & 0xFF;
    return r | (g << 8) | (b << 16) | (0xFFu << 24);
}

uint64_t mapButtons(PadType type, uint32_t b) {
    uint64_t out = 0;
    auto add = [&](uint32_t bit, uint64_t hid) {
        if (b & bit) out |= hid;
    };
    add(BTN_A, HidNpadButton_A);
    add(BTN_B, HidNpadButton_B);
    add(BTN_X, HidNpadButton_X);
    add(BTN_Y, HidNpadButton_Y);
    add(BTN_L3, HidNpadButton_StickL);
    add(BTN_R3, HidNpadButton_StickR);
    add(BTN_L, HidNpadButton_L);
    add(BTN_R, HidNpadButton_R);
    add(BTN_ZL, HidNpadButton_ZL);
    add(BTN_ZR, HidNpadButton_ZR);
    add(BTN_PLUS, HidNpadButton_Plus);
    add(BTN_MINUS, HidNpadButton_Minus);
    add(BTN_LEFT, HidNpadButton_Left);
    add(BTN_UP, HidNpadButton_Up);
    add(BTN_RIGHT, HidNpadButton_Right);
    add(BTN_DOWN, HidNpadButton_Down);
    if (type == PadType::JoyLeft) {
        add(BTN_SL, HidNpadButton_LeftSL);
        add(BTN_SR, HidNpadButton_LeftSR);
    } else if (type == PadType::JoyRight) {
        add(BTN_SL, HidNpadButton_RightSL);
        add(BTN_SR, HidNpadButton_RightSR);
    }
    return out;
}

}  // namespace

bool HdlsBackend::init() {
    if (ready_) return true;

    Result rc = hiddbgInitialize();
    if (R_FAILED(rc)) {
        LOG("hiddbgInitialize fehlgeschlagen: 0x%x", rc);
        return false;
    }

    // libnx >= 4.x: Work-Buffer wird vom Aufrufer gestellt und liefert eine Session-ID.
    rc = hiddbgAttachHdlsWorkBuffer(&session_, g_hdlsWorkBuffer, sizeof(g_hdlsWorkBuffer));
    if (R_FAILED(rc)) {
        LOG("hiddbgAttachHdlsWorkBuffer fehlgeschlagen: 0x%x", rc);
        hiddbgExit();
        return false;
    }

    // Nur zur Erkennung "echter Controller als Spieler 1". Ohne diesen Dienst läuft alles weiter,
    // die Prüfung wird dann übersprungen (Presence::Unknown).
    rc = hidInitialize();
    hidOk_ = R_SUCCEEDED(rc);
    if (!hidOk_) LOG("hidInitialize fehlgeschlagen (0x%x): Spieler-1-Prüfung deaktiviert", rc);

    ready_ = true;
    LOG("hiddbg bereit");
    return true;
}

void HdlsBackend::shutdown() {
    if (!ready_) return;
    for (int i = 0; i < kMaxPhones; i++) detach(i);
    hiddbgReleaseHdlsWorkBuffer(session_);
    hiddbgExit();
    if (hidOk_) hidExit();
    hidOk_ = false;
    ready_ = false;
}

bool HdlsBackend::attachDevice(int slot, HiddbgHdlsHandle* out, uint8_t deviceType, uint8_t interfaceType) {
    HiddbgHdlsDeviceInfo info;
    memset(&info, 0, sizeof(info));
    info.deviceType = deviceType;
    info.npadInterfaceType = interfaceType;

    uint32_t body = rgba(kPlayerColors[slot]);
    info.singleColorBody = body;
    info.singleColorButtons = rgba(0x1E1E1E);
    info.colorLeftGrip = body;
    info.colorRightGrip = body;

    Result rc = hiddbgAttachHdlsVirtualDevice(out, &info);
    if (R_FAILED(rc)) {
        LOG("hiddbgAttachHdlsVirtualDevice(slot %d, Typ %u) fehlgeschlagen: 0x%x", slot, (unsigned)deviceType, rc);
        return false;
    }
    return true;
}

void HdlsBackend::logAssignment(int slot) {
    // libnx beschreibt die Felder der Zuordnung nur als "Unknown". Die Rohwerte im Log erlauben es,
    // nach dem ersten Hardware-Test zu klaeren, welchen Spielerplatz die Konsole wirklich vergibt.
    HiddbgHdlsNpadAssignment a;
    memset(&a, 0, sizeof(a));
    Result rc = hiddbgDumpHdlsNpadAssignmentState(session_, &a);
    if (R_FAILED(rc)) {
        LOG("Npad-Zuordnung nicht lesbar: 0x%x", rc);
        return;
    }
    LOG("Npad-Zuordnung nach Attach von Slot %d (Spieler %d): %d Eintraege", slot, slot + 2, (int)a.total_entries);
    for (int i = 0; i < a.total_entries && i < 16; i++) {
        const uint64_t* w = reinterpret_cast<const uint64_t*>(&a.entries[i]);
        const int words = (int)(sizeof(a.entries[i]) / sizeof(uint64_t));
        char line[200];
        int off = snprintf(line, sizeof(line), "  [%d] handle=%llx", i, (unsigned long long)a.entries[i].handle.handle);
        for (int k = 1; k < words && off < (int)sizeof(line) - 24; k++)
            off += snprintf(line + off, sizeof(line) - off, " w%d=%llx", k, (unsigned long long)w[k]);
        LOG("%s", line);
    }
}

bool HdlsBackend::attach(int slot, PadType type) {
    if (!ready_ || slot < 0 || slot >= kMaxPhones) return false;
    if (have_[slot]) detach(slot);

    switch (type) {
        case PadType::Pro:
            if (!attachDevice(slot, &handles_[slot], HidDeviceType_FullKey3, HidNpadInterfaceType_Bluetooth)) return false;
            break;
        case PadType::JoyLeft:
            if (!attachDevice(slot, &handles_[slot], HidDeviceType_JoyLeft2, HidNpadInterfaceType_Bluetooth)) return false;
            break;
        case PadType::JoyRight:
            if (!attachDevice(slot, &handles_[slot], HidDeviceType_JoyRight1, HidNpadInterfaceType_Bluetooth)) return false;
            break;
        case PadType::Dual:
            if (!dualPair_) {
                // Standard: als Pro-Controller (gleicher Funktionsumfang, sicher).
                if (!attachDevice(slot, &handles_[slot], HidDeviceType_FullKey3, HidNpadInterfaceType_Bluetooth)) return false;
            } else {
                // Experimentell: linker Joy-Con als eigenes Gerät, rechter mit Schnittstelle "Rail".
                // Laut libnx-Doku wird dessen Zustand dann mit dem vorhandenen Joy-Con zusammengeführt.
                if (!attachDevice(slot, &handles_[slot], HidDeviceType_JoyLeft2, HidNpadInterfaceType_Bluetooth)) return false;
                if (!attachDevice(slot, &handlesRight_[slot], HidDeviceType_JoyRight1, HidNpadInterfaceType_Rail)) {
                    hiddbgDetachHdlsVirtualDevice(handles_[slot]);
                    return false;
                }
                haveRight_[slot] = true;
            }
            break;
    }
    have_[slot] = true;
    logAssignment(slot);
    return true;
}

void HdlsBackend::detach(int slot) {
    if (slot < 0 || slot >= kMaxPhones) return;
    if (haveRight_[slot]) {
        Result rc = hiddbgDetachHdlsVirtualDevice(handlesRight_[slot]);
        if (R_FAILED(rc)) LOG("hiddbgDetachHdlsVirtualDevice(slot %d, rechts): 0x%x", slot, rc);
        haveRight_[slot] = false;
    }
    if (have_[slot]) {
        Result rc = hiddbgDetachHdlsVirtualDevice(handles_[slot]);
        if (R_FAILED(rc)) LOG("hiddbgDetachHdlsVirtualDevice(slot %d): 0x%x", slot, rc);
        have_[slot] = false;
    }
}

bool HdlsBackend::sendState(int slot, HiddbgHdlsHandle handle, PadType type, uint32_t buttons, int16_t lx, int16_t ly,
                            int16_t rx, int16_t ry) {
    HiddbgHdlsState st;
    memset(&st, 0, sizeof(st));
    st.battery_level = 4;  // Akku voll (0-4)
    st.buttons = mapButtons(type, buttons);
    st.analog_stick_l.x = lx;
    st.analog_stick_l.y = ly;
    st.analog_stick_r.x = rx;
    st.analog_stick_r.y = ry;

    Result rc = hiddbgSetHdlsState(handle, &st);
    if (R_FAILED(rc)) {
        LOG("hiddbgSetHdlsState(slot %d) fehlgeschlagen: 0x%x", slot, rc);
        return false;
    }
    return true;
}

bool HdlsBackend::setState(int slot, PadType type, const InputState& s) {
    if (slot < 0 || slot >= kMaxPhones || !have_[slot]) return false;

    if (haveRight_[slot]) {  // Doppel-Joy-Con aus zwei Geräten: jede Hälfte bekommt nur ihre Tasten
        constexpr uint32_t kLeftHalf = BTN_LEFT | BTN_UP | BTN_RIGHT | BTN_DOWN | BTN_L | BTN_ZL | BTN_MINUS | BTN_L3;
        constexpr uint32_t kRightHalf = BTN_A | BTN_B | BTN_X | BTN_Y | BTN_R | BTN_ZR | BTN_PLUS | BTN_R3;
        return sendState(slot, handles_[slot], PadType::JoyLeft, s.buttons & kLeftHalf, s.lx, s.ly, 0, 0) &&
               sendState(slot, handlesRight_[slot], PadType::JoyRight, s.buttons & kRightHalf, 0, 0, s.rx, s.ry);
    }
    return sendState(slot, handles_[slot], type, s.buttons, s.lx, s.ly, s.rx, s.ry);
}

Presence HdlsBackend::realPlayer1() {
    if (!hidOk_) return Presence::Unknown;

    u32 styles = hidGetNpadStyleSet(HidNpadIdType_No1) | hidGetNpadStyleSet(HidNpadIdType_Handheld);
    if (styles != 0) {
        sawRealP1_ = true;
        return Presence::Yes;
    }
    // Solange nie ein Controller erkannt wurde, ist unklar, ob die Erkennung funktioniert -> nicht blockieren.
    return sawRealP1_ ? Presence::No : Presence::Unknown;
}

}  // namespace pnx
