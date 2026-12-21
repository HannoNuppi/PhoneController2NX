// ACHTUNG: Dieser Teil nutzt libnx-Strukturen (hiddbg), die hier ohne Hardware und ohne
// devkitPro entwickelt wurden. Er ist bewusst klein und von der Logik getrennt, damit
// Anpassungen an die libnx-Version (>= 4.x, wie im devkitpro/devkita64-Image) nur hier nötig sind.
#include "hdls_backend.h"

#include <cstddef>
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

bool HdlsBackend::attach(int slot, PadType type) {
    if (!ready_ || slot < 0 || slot >= kMaxPhones) return false;
    if (have_[slot]) detach(slot);

    HiddbgHdlsDeviceInfo info;
    memset(&info, 0, sizeof(info));
    switch (type) {
        case PadType::Pro:
        case PadType::Dual:  // TODO(Hardware-Test): echter Doppel-Joy-Con, bis dahin als Pro-Controller
            info.deviceType = HidDeviceType_FullKey3;
            break;
        case PadType::JoyLeft:
            info.deviceType = HidDeviceType_JoyLeft2;
            break;
        case PadType::JoyRight:
            info.deviceType = HidDeviceType_JoyRight1;
            break;
    }
    info.npadInterfaceType = HidNpadInterfaceType_Bluetooth;

    uint32_t body = rgba(kPlayerColors[slot]);
    uint32_t buttons = rgba(0x1E1E1E);
    info.singleColorBody = body;
    info.singleColorButtons = buttons;
    info.colorLeftGrip = body;
    info.colorRightGrip = body;

    Result rc = hiddbgAttachHdlsVirtualDevice(&handles_[slot], &info);
    if (R_FAILED(rc)) {
        LOG("hiddbgAttachHdlsVirtualDevice(slot %d) fehlgeschlagen: 0x%x", slot, rc);
        return false;
    }
    have_[slot] = true;
    return true;
}

void HdlsBackend::detach(int slot) {
    if (slot < 0 || slot >= kMaxPhones || !have_[slot]) return;
    Result rc = hiddbgDetachHdlsVirtualDevice(handles_[slot]);
    if (R_FAILED(rc)) LOG("hiddbgDetachHdlsVirtualDevice(slot %d): 0x%x", slot, rc);
    have_[slot] = false;
}

bool HdlsBackend::setState(int slot, PadType type, const InputState& s) {
    if (slot < 0 || slot >= kMaxPhones || !have_[slot]) return false;

    HiddbgHdlsState st;
    memset(&st, 0, sizeof(st));

    // Das erste Feld ist der Akkustand (s32, 0-4). Der Feldname unterscheidet sich je libnx-Version
    // (batteryCharge / battery_level), deshalb wird er über die Position gesetzt und abgesichert.
    static_assert(offsetof(HiddbgHdlsState, buttons) == 8, "HiddbgHdlsState-Layout hat sich geändert");
    const int32_t battery = 4;
    memcpy(&st, &battery, sizeof(battery));

    st.buttons = mapButtons(type, s.buttons);
    st.analog_stick_l.x = s.lx;
    st.analog_stick_l.y = s.ly;
    st.analog_stick_r.x = s.rx;
    st.analog_stick_r.y = s.ry;

    Result rc = hiddbgSetHdlsState(handles_[slot], &st);
    if (R_FAILED(rc)) {
        LOG("hiddbgSetHdlsState(slot %d) fehlgeschlagen: 0x%x", slot, rc);
        return false;
    }
    return true;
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
