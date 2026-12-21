#include "wsproto.h"

#include <cstring>

namespace pnx {
namespace ws {

static inline uint32_t rol(uint32_t v, int b) { return (v << b) | (v >> (32 - b)); }

void sha1(const uint8_t* data, size_t len, uint8_t out[20]) {
    uint32_t h[5] = {0x67452301u, 0xEFCDAB89u, 0x98BADCFEu, 0x10325476u, 0xC3D2E1F0u};

    auto process = [&h](const uint8_t* p) {
        uint32_t w[80];
        for (int t = 0; t < 16; t++) {
            w[t] = ((uint32_t)p[t * 4] << 24) | ((uint32_t)p[t * 4 + 1] << 16) |
                   ((uint32_t)p[t * 4 + 2] << 8) | (uint32_t)p[t * 4 + 3];
        }
        for (int t = 16; t < 80; t++) w[t] = rol(w[t - 3] ^ w[t - 8] ^ w[t - 14] ^ w[t - 16], 1);

        uint32_t a = h[0], b = h[1], c = h[2], d = h[3], e = h[4];
        for (int t = 0; t < 80; t++) {
            uint32_t f, k;
            if (t < 20) {
                f = (b & c) | (~b & d);
                k = 0x5A827999u;
            } else if (t < 40) {
                f = b ^ c ^ d;
                k = 0x6ED9EBA1u;
            } else if (t < 60) {
                f = (b & c) | (b & d) | (c & d);
                k = 0x8F1BBCDCu;
            } else {
                f = b ^ c ^ d;
                k = 0xCA62C1D6u;
            }
            uint32_t tmp = rol(a, 5) + f + e + k + w[t];
            e = d;
            d = c;
            c = rol(b, 30);
            b = a;
            a = tmp;
        }
        h[0] += a;
        h[1] += b;
        h[2] += c;
        h[3] += d;
        h[4] += e;
    };

    size_t i = 0;
    while (len - i >= 64) {
        process(data + i);
        i += 64;
    }

    uint8_t block[64];
    size_t rem = len - i;
    memset(block, 0, sizeof(block));
    if (rem) memcpy(block, data + i, rem);
    block[rem] = 0x80;
    if (rem >= 56) {  // Längenfeld passt nicht mehr in diesen Block
        process(block);
        memset(block, 0, sizeof(block));
    }
    uint64_t bits = (uint64_t)len * 8;
    for (int j = 0; j < 8; j++) block[56 + j] = (uint8_t)(bits >> (56 - 8 * j));
    process(block);

    for (int j = 0; j < 5; j++) {
        out[j * 4] = (uint8_t)(h[j] >> 24);
        out[j * 4 + 1] = (uint8_t)(h[j] >> 16);
        out[j * 4 + 2] = (uint8_t)(h[j] >> 8);
        out[j * 4 + 3] = (uint8_t)h[j];
    }
}

size_t base64(const uint8_t* in, size_t len, char* out, size_t cap) {
    static const char tbl[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    size_t need = ((len + 2) / 3) * 4 + 1;
    if (cap < need) return 0;

    size_t o = 0;
    for (size_t i = 0; i < len; i += 3) {
        uint32_t v = (uint32_t)in[i] << 16;
        if (i + 1 < len) v |= (uint32_t)in[i + 1] << 8;
        if (i + 2 < len) v |= (uint32_t)in[i + 2];
        out[o++] = tbl[(v >> 18) & 63];
        out[o++] = tbl[(v >> 12) & 63];
        out[o++] = (i + 1 < len) ? tbl[(v >> 6) & 63] : '=';
        out[o++] = (i + 2 < len) ? tbl[v & 63] : '=';
    }
    out[o] = 0;
    return o;
}

bool acceptKey(const char* clientKey, char* out, size_t cap) {
    static const char kGuid[] = "258EAFA5-E914-47DA-95CA-C5AB0DC85B11";
    uint8_t buf[128];
    size_t kl = strlen(clientKey);
    if (kl == 0 || kl + sizeof(kGuid) - 1 > sizeof(buf)) return false;
    memcpy(buf, clientKey, kl);
    memcpy(buf + kl, kGuid, sizeof(kGuid) - 1);

    uint8_t digest[20];
    sha1(buf, kl + sizeof(kGuid) - 1, digest);
    return base64(digest, sizeof(digest), out, cap) != 0;
}

FrameStatus parseFrame(uint8_t* buf, size_t len, Frame& f) {
    if (len < 2) return FrameStatus::NeedMore;

    uint8_t b0 = buf[0], b1 = buf[1];
    if (b0 & 0x70) return FrameStatus::Invalid;  // RSV-Bits ohne Extension
    bool masked = (b1 & 0x80) != 0;
    size_t plen = b1 & 0x7F;
    size_t off = 2;

    if (plen == 127) return FrameStatus::Invalid;
    if (plen == 126) {
        if (len < 4) return FrameStatus::NeedMore;
        plen = ((size_t)buf[2] << 8) | buf[3];
        off = 4;
    }
    if (!masked) return FrameStatus::Invalid;  // Clients müssen maskieren

    uint8_t opcode = b0 & 0x0F;
    bool fin = (b0 & 0x80) != 0;
    if (opcode >= 0x8 && (!fin || plen > 125)) return FrameStatus::Invalid;

    size_t total = off + 4 + plen;
    if (len < total) return FrameStatus::NeedMore;

    const uint8_t* mask = buf + off;
    uint8_t* payload = buf + off + 4;
    for (size_t i = 0; i < plen; i++) payload[i] ^= mask[i & 3];

    f.opcode = opcode;
    f.fin = fin;
    f.payload = payload;
    f.payloadLen = plen;
    f.consumed = total;
    return FrameStatus::Ok;
}

size_t buildFrame(uint8_t opcode, const uint8_t* payload, size_t n, uint8_t* out, size_t cap) {
    size_t hdr = (n < 126) ? 2 : 4;
    if (n > 0xFFFF || cap < hdr + n) return 0;

    out[0] = 0x80 | (opcode & 0x0F);
    if (n < 126) {
        out[1] = (uint8_t)n;
    } else {
        out[1] = 126;
        out[2] = (uint8_t)(n >> 8);
        out[3] = (uint8_t)n;
    }
    if (n) memcpy(out + hdr, payload, n);
    return hdr + n;
}

}  // namespace ws
}  // namespace pnx
