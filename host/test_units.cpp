// Einheitentests für die portablen Teile (Protokoll, WebSocket-Helfer, Config).
#include <cassert>
#include <cstdio>
#include <cstring>

#include "../source/config.h"
#include "../source/protocol.h"
#include "../source/wsproto.h"

using namespace pnx;

static int g_fail = 0;
#define CHECK(cond)                                                      \
    do {                                                                 \
        if (!(cond)) {                                                   \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            g_fail++;                                                    \
        }                                                                \
    } while (0)

static void hex(const uint8_t* d, size_t n, char* out) {
    for (size_t i = 0; i < n; i++) sprintf(out + i * 2, "%02x", d[i]);
}

int main() {
    // SHA-1 Testvektoren
    {
        uint8_t d[20];
        char h[41];
        ws::sha1((const uint8_t*)"abc", 3, d);
        hex(d, 20, h);
        CHECK(!strcmp(h, "a9993e364706816aba3e25717850c26c9cd0d89d"));

        ws::sha1((const uint8_t*)"", 0, d);
        hex(d, 20, h);
        CHECK(!strcmp(h, "da39a3ee5e6b4b0d3255bfef95601890afd80709"));

        const char* m = "abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq";  // 56 Bytes: Padding-Grenzfall
        ws::sha1((const uint8_t*)m, strlen(m), d);
        hex(d, 20, h);
        CHECK(!strcmp(h, "84983e441c3bd26ebaae4aa1f95129e5e54670f1"));

        uint8_t big[1000];
        memset(big, 'a', sizeof(big));
        ws::sha1(big, sizeof(big), d);
        hex(d, 20, h);
        CHECK(!strcmp(h, "291e9a6c66994949b57ba5e650361e98fc36b1ba"));
    }

    // Base64
    {
        char o[32];
        CHECK(ws::base64((const uint8_t*)"Man", 3, o, sizeof(o)) == 4 && !strcmp(o, "TWFu"));
        CHECK(ws::base64((const uint8_t*)"Ma", 2, o, sizeof(o)) == 4 && !strcmp(o, "TWE="));
        CHECK(ws::base64((const uint8_t*)"M", 1, o, sizeof(o)) == 4 && !strcmp(o, "TQ=="));
        CHECK(ws::base64((const uint8_t*)"Man", 3, o, 4) == 0);  // zu klein
    }

    // RFC 6455, Abschnitt 1.3
    {
        char acc[40];
        CHECK(ws::acceptKey("dGhlIHNhbXBsZSBub25jZQ==", acc, sizeof(acc)));
        CHECK(!strcmp(acc, "s3pPLMBiTxaQ9kYGzzhZRbK+xOo="));
    }

    // Frame-Parsing: "Hello" maskiert (RFC 6455, Abschnitt 5.7)
    {
        uint8_t f[] = {0x81, 0x85, 0x37, 0xfa, 0x21, 0x3d, 0x7f, 0x9f, 0x4d, 0x51, 0x58};
        ws::Frame fr;
        CHECK(ws::parseFrame(f, sizeof(f), fr) == ws::FrameStatus::Ok);
        CHECK(fr.opcode == ws::kOpText && fr.fin && fr.payloadLen == 5 && fr.consumed == sizeof(f));
        CHECK(!memcmp(fr.payload, "Hello", 5));

        uint8_t part[] = {0x81, 0x85, 0x37, 0xfa};
        CHECK(ws::parseFrame(part, sizeof(part), fr) == ws::FrameStatus::NeedMore);

        uint8_t unmasked[] = {0x81, 0x05, 'H', 'e', 'l', 'l', 'o'};
        CHECK(ws::parseFrame(unmasked, sizeof(unmasked), fr) == ws::FrameStatus::Invalid);

        uint8_t rsv[] = {0xC1, 0x80, 0, 0, 0, 0};
        CHECK(ws::parseFrame(rsv, sizeof(rsv), fr) == ws::FrameStatus::Invalid);

        uint8_t len127[] = {0x82, 0xFF, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0};
        CHECK(ws::parseFrame(len127, sizeof(len127), fr) == ws::FrameStatus::Invalid);
    }

    // Frame bauen
    {
        uint8_t out[300];
        size_t n = ws::buildFrame(ws::kOpText, (const uint8_t*)"Hi", 2, out, sizeof(out));
        CHECK(n == 4 && out[0] == 0x81 && out[1] == 2 && out[2] == 'H' && out[3] == 'i');

        uint8_t payload[200];
        memset(payload, 'x', sizeof(payload));
        n = ws::buildFrame(ws::kOpBinary, payload, sizeof(payload), out, sizeof(out));
        CHECK(n == 204 && out[0] == 0x82 && out[1] == 126 && out[2] == 0 && out[3] == 200);
        CHECK(ws::buildFrame(ws::kOpText, payload, sizeof(payload), out, 10) == 0);
    }

    // Client-Nachrichten
    {
        uint8_t m[13] = {MSG_STATE};
        uint32_t b = BTN_A | BTN_ZR | BTN_SL | (1u << 31);  // Bit 31 ist unbekannt -> wird maskiert
        memcpy(m + 1, &b, 4);  // little endian Host
        int16_t lx = 32767, ly = -32768, rx = 100, ry = -100;
        memcpy(m + 5, &lx, 2);
        memcpy(m + 7, &ly, 2);
        memcpy(m + 9, &rx, 2);
        memcpy(m + 11, &ry, 2);
        ClientMessage cm = parseClientMessage(m, sizeof(m));
        CHECK(cm.kind == ParseKind::State);
        CHECK(cm.state.buttons == (BTN_A | BTN_ZR | BTN_SL));
        CHECK(cm.state.lx == 32767 && cm.state.ly == -32767 && cm.state.rx == 100 && cm.state.ry == -100);

        CHECK(parseClientMessage(m, 12).kind == ParseKind::Invalid);
        uint8_t t[2] = {MSG_SET_TYPE, 3};
        cm = parseClientMessage(t, 2);
        CHECK(cm.kind == ParseKind::SetType && cm.type == PadType::JoyRight);
        t[1] = 4;
        CHECK(parseClientMessage(t, 2).kind == ParseKind::Invalid);
        CHECK(parseClientMessage(nullptr, 0).kind == ParseKind::Invalid);
    }

    // Filter je Controller-Typ
    {
        InputState s;
        s.buttons = BTN_A | BTN_UP | BTN_SL | BTN_L | BTN_PLUS;
        s.lx = 10;
        s.rx = 20;

        InputState pro = sanitizeForType(s, PadType::Pro);
        CHECK(pro.buttons == (BTN_A | BTN_UP | BTN_L | BTN_PLUS) && pro.lx == 10 && pro.rx == 20);

        InputState left = sanitizeForType(s, PadType::JoyLeft);
        CHECK(left.buttons == (BTN_UP | BTN_SL | BTN_L) && left.lx == 10 && left.rx == 0);

        InputState right = sanitizeForType(s, PadType::JoyRight);
        CHECK(right.buttons == (BTN_A | BTN_SL | BTN_PLUS) && right.lx == 0 && right.rx == 20);
    }

    // JSON
    {
        char b[96];
        formatAssign(b, sizeof(b), 3, PadType::JoyLeft);
        CHECK(!strcmp(b, "{\"t\":\"assign\",\"player\":3,\"type\":2}"));
        formatStatus(b, sizeof(b), false, "p1");
        CHECK(!strcmp(b, "{\"t\":\"status\",\"active\":false,\"reason\":\"p1\"}"));
    }

    {
        char b[96];
        formatQueue(b, sizeof(b), 2, 5);
        CHECK(!strcmp(b, "{\"t\":\"queue\",\"pos\":2,\"total\":5}"));
    }

    // Konfiguration: Speichern, Laden, alter Schlüssel max_phones
    {
        const char* path = "/tmp/pnx_cfg_test.ini";
        Config c;
        c.maxPlayers = 4;
        c.dualPair = true;
        c.port = 9090;
        CHECK(saveConfig(path, c));
        Config l = loadConfig(path);
        CHECK(l.maxPlayers == 4 && l.dualPair && l.port == 9090 && l.requireRealPlayer1);

        FILE* f = fopen(path, "w");
        fputs("max_phones=3\n", f);
        fclose(f);
        CHECK(loadConfig(path).maxPlayers == 4);  // 3 Handys + Spieler 1
        f = fopen(path, "w");
        fputs("max_phones=3\nmax_players=8\n", f);
        fclose(f);
        CHECK(loadConfig(path).maxPlayers == 8);
        f = fopen(path, "w");
        fputs("max_players=1\n", f);
        fclose(f);
        CHECK(loadConfig(path).maxPlayers == kMaxPhones + 1);  // ungültig -> Standard
        remove(path);
    }

    if (g_fail) {
        fprintf(stderr, "%d Test(s) fehlgeschlagen\n", g_fail);
        return 1;
    }
    printf("alle Tests ok\n");
    return 0;
}
