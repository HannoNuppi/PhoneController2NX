// Minimale WebSocket-Hilfen (RFC 6455): SHA-1, Base64, Handshake-Key, Frames.
// Rein portabel, keine libnx-Abhängigkeit.
#pragma once

#include <cstddef>
#include <cstdint>

namespace pnx {
namespace ws {

constexpr uint8_t kOpContinuation = 0x0;
constexpr uint8_t kOpText = 0x1;
constexpr uint8_t kOpBinary = 0x2;
constexpr uint8_t kOpClose = 0x8;
constexpr uint8_t kOpPing = 0x9;
constexpr uint8_t kOpPong = 0xA;

void sha1(const uint8_t* data, size_t len, uint8_t out[20]);

// Schreibt NUL-terminiert nach out. Gibt die Länge zurück, 0 wenn cap nicht reicht.
size_t base64(const uint8_t* in, size_t len, char* out, size_t cap);

// Berechnet Sec-WebSocket-Accept aus dem Sec-WebSocket-Key des Clients (out: mind. 29 Bytes).
bool acceptKey(const char* clientKey, char* out, size_t cap);

struct Frame {
    uint8_t opcode = 0;
    bool fin = false;
    uint8_t* payload = nullptr;  // zeigt in den Eingabepuffer, bereits entmaskt
    size_t payloadLen = 0;
    size_t consumed = 0;         // Gesamtlänge des Frames im Puffer
};

enum class FrameStatus { Ok, NeedMore, Invalid };

// Parst einen maskierten Client-Frame am Anfang von buf und entmaskt den Payload in place.
// Payloads über 125 Bytes (und 64-Bit-Längen) werden abgelehnt: das Protokoll braucht sie nicht.
FrameStatus parseFrame(uint8_t* buf, size_t len, Frame& out);

// Baut einen unmaskierten Server-Frame (FIN gesetzt). Gibt die Gesamtlänge zurück, 0 wenn cap nicht reicht.
size_t buildFrame(uint8_t opcode, const uint8_t* payload, size_t n, uint8_t* out, size_t cap);

}  // namespace ws
}  // namespace pnx
