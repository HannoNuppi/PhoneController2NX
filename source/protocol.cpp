#include "protocol.h"

#include <cstdio>

namespace pnx {

const char* const kFullMessage = "{\"t\":\"full\"}";

static uint32_t rd32(const uint8_t* p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static int16_t rdStick(const uint8_t* p) {
    int16_t v = (int16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
    if (v < -kStickMax) v = -kStickMax;  // -32768 -> -32767, symmetrischer Bereich
    return v;
}

ClientMessage parseClientMessage(const uint8_t* d, size_t n) {
    ClientMessage m;
    if (n < 1) return m;

    if (d[0] == MSG_STATE && n == kStateMsgSize) {
        m.state.buttons = rd32(d + 1) & kAllButtons;
        m.state.lx = rdStick(d + 5);
        m.state.ly = rdStick(d + 7);
        m.state.rx = rdStick(d + 9);
        m.state.ry = rdStick(d + 11);
        m.kind = ParseKind::State;
    } else if (d[0] == MSG_SET_TYPE && n == 2 && d[1] < kPadTypeCount) {
        m.type = static_cast<PadType>(d[1]);
        m.kind = ParseKind::SetType;
    }
    return m;
}

InputState sanitizeForType(const InputState& in, PadType type) {
    constexpr uint32_t kFullPad = kAllButtons & ~(BTN_SL | BTN_SR);
    constexpr uint32_t kLeftOnly = BTN_LEFT | BTN_UP | BTN_RIGHT | BTN_DOWN | BTN_L | BTN_ZL |
                                   BTN_MINUS | BTN_L3 | BTN_SL | BTN_SR;
    constexpr uint32_t kRightOnly = BTN_A | BTN_B | BTN_X | BTN_Y | BTN_R | BTN_ZR | BTN_PLUS |
                                    BTN_R3 | BTN_SL | BTN_SR;
    InputState out = in;
    switch (type) {
        case PadType::Pro:
        case PadType::Dual:
            out.buttons &= kFullPad;
            break;
        case PadType::JoyLeft:
            out.buttons &= kLeftOnly;
            out.rx = out.ry = 0;
            break;
        case PadType::JoyRight:
            out.buttons &= kRightOnly;
            out.lx = out.ly = 0;
            break;
    }
    return out;
}

int formatAssign(char* buf, size_t cap, int player, PadType type) {
    return snprintf(buf, cap, "{\"t\":\"assign\",\"player\":%d,\"type\":%d}", player, (int)type);
}

int formatStatus(char* buf, size_t cap, bool active, const char* reason) {
    return snprintf(buf, cap, "{\"t\":\"status\",\"active\":%s,\"reason\":\"%s\"}",
                    active ? "true" : "false", reason ? reason : "");
}

int formatQueue(char* buf, size_t cap, int pos, int total) {
    return snprintf(buf, cap, "{\"t\":\"queue\",\"pos\":%d,\"total\":%d}", pos, total);
}

}  // namespace pnx
