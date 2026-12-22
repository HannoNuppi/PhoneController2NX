// Protokoll zwischen Web-Oberfläche (Handy) und Sysmodule.
// Rein portabel (keine libnx-Abhängigkeit), damit es auf dem Host getestet werden kann.
#pragma once

#include <cstddef>
#include <cstdint>

namespace pnx {

// Spieler 1 ist immer ein echter Controller, die Handys belegen Spieler 2..8.
constexpr int kMaxPhones = 7;
constexpr uint16_t kDefaultPort = 8080;

enum class PadType : uint8_t {
    Pro = 0,
    Dual = 1,       // Doppel-Joy-Con (siehe README: derzeit als Pro-Controller emuliert)
    JoyLeft = 2,    // einzelner Joy-Con links
    JoyRight = 3,   // einzelner Joy-Con rechts
};
constexpr uint8_t kPadTypeCount = 4;

// Tastenbits, wie sie die Web-Oberfläche sendet (eigene Nummerierung,
// das Backend übersetzt sie in HidNpadButton_*).
enum Btn : uint32_t {
    BTN_A = 1u << 0,
    BTN_B = 1u << 1,
    BTN_X = 1u << 2,
    BTN_Y = 1u << 3,
    BTN_L3 = 1u << 4,
    BTN_R3 = 1u << 5,
    BTN_L = 1u << 6,
    BTN_R = 1u << 7,
    BTN_ZL = 1u << 8,
    BTN_ZR = 1u << 9,
    BTN_PLUS = 1u << 10,
    BTN_MINUS = 1u << 11,
    BTN_LEFT = 1u << 12,
    BTN_UP = 1u << 13,
    BTN_RIGHT = 1u << 14,
    BTN_DOWN = 1u << 15,
    BTN_SL = 1u << 16,
    BTN_SR = 1u << 17,
};
constexpr uint32_t kAllButtons = (1u << 18) - 1;

constexpr int16_t kStickMax = 0x7FFF;

struct InputState {
    uint32_t buttons = 0;
    int16_t lx = 0, ly = 0;  // linker Stick, y positiv = oben
    int16_t rx = 0, ry = 0;  // rechter Stick, y positiv = oben

    bool operator==(const InputState& o) const {
        return buttons == o.buttons && lx == o.lx && ly == o.ly && rx == o.rx && ry == o.ry;
    }
    bool operator!=(const InputState& o) const { return !(*this == o); }
};

// Handy -> Switch (binäre WebSocket-Nachrichten, little endian):
//   0x01 STATE     : u32 buttons, i16 lx, i16 ly, i16 rx, i16 ry   (13 Bytes)
//   0x02 SET_TYPE  : u8 PadType                                    (2 Bytes)
enum MsgType : uint8_t { MSG_STATE = 1, MSG_SET_TYPE = 2 };
constexpr size_t kStateMsgSize = 13;

enum class ParseKind { Invalid, State, SetType };

struct ClientMessage {
    ParseKind kind = ParseKind::Invalid;
    InputState state;
    PadType type = PadType::Pro;
};

ClientMessage parseClientMessage(const uint8_t* data, size_t len);

// Entfernt Tasten/Sticks, die der gewählte Controller-Typ nicht besitzt.
InputState sanitizeForType(const InputState& in, PadType type);

// Switch -> Handy (WebSocket-Textnachrichten, JSON):
//   {"t":"assign","player":2,"type":0}
//   {"t":"status","active":true,"reason":""}   reason: "", "p1" (wartet auf echten Controller), "attach"
//   {"t":"queue","pos":2,"total":5}   Handy wartet (Platz pos von total in der Warteschlange)
//   {"t":"full"}                      zu viele Verbindungen
int formatAssign(char* buf, size_t cap, int player, PadType type);
int formatStatus(char* buf, size_t cap, bool active, const char* reason);
int formatQueue(char* buf, size_t cap, int pos, int total);
extern const char* const kFullMessage;

}  // namespace pnx
