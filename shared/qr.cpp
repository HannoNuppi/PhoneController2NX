// Algorithmus nach ISO/IEC 18004 (Byte-Modus, Fehlerkorrektur M, Masken 0-7 mit Strafpunkten).
#include "qr.h"

#include <cstring>

namespace pnx {

namespace {

// Fehlerkorrektur M, Versionen 1..6
constexpr int kEccPerBlock[kQrMaxVersion + 1] = {0, 10, 16, 26, 18, 24, 16};
constexpr int kNumBlocks[kQrMaxVersion + 1] = {0, 1, 1, 1, 2, 2, 4};
constexpr int kTotalCodewords[kQrMaxVersion + 1] = {0, 26, 44, 70, 100, 134, 172};

constexpr int kMaxCodewords = 172;

int dataCodewords(int ver) { return kTotalCodewords[ver] - kEccPerBlock[ver] * kNumBlocks[ver]; }

// ---- Reed-Solomon über GF(256), Polynom 0x11D ----
uint8_t gfMul(uint8_t x, uint8_t y) {
    int z = 0;
    for (int i = 7; i >= 0; i--) {
        z = (z << 1) ^ ((z >> 7) * 0x11D);
        z ^= ((y >> i) & 1) * x;
    }
    return (uint8_t)z;
}

void rsGenerator(int degree, uint8_t* out) {  // out: degree Koeffizienten (ohne führende 1)
    memset(out, 0, degree);
    out[degree - 1] = 1;
    uint8_t root = 1;
    for (int i = 0; i < degree; i++) {
        for (int j = 0; j < degree; j++) {
            out[j] = gfMul(out[j], root);
            if (j + 1 < degree) out[j] ^= out[j + 1];
        }
        root = gfMul(root, 0x02);
    }
}

void rsRemainder(const uint8_t* data, int len, const uint8_t* gen, int degree, uint8_t* out) {
    memset(out, 0, degree);
    for (int i = 0; i < len; i++) {
        uint8_t factor = data[i] ^ out[0];
        memmove(out, out + 1, degree - 1);
        out[degree - 1] = 0;
        for (int j = 0; j < degree; j++) out[j] ^= gfMul(gen[j], factor);
    }
}

// ---- Matrix ----
struct Matrix {
    int ver, size;
    uint8_t mod[kQrMaxSize * kQrMaxSize];
    uint8_t fn[kQrMaxSize * kQrMaxSize];  // 1 = Funktionsmodul (nicht maskieren, keine Daten)

    bool get(int x, int y) const { return mod[y * size + x] != 0; }
    void set(int x, int y, bool dark) { mod[y * size + x] = dark ? 1 : 0; }
    void setFn(int x, int y, bool dark) {
        set(x, y, dark);
        fn[y * size + x] = 1;
    }
};

int abs_(int v) { return v < 0 ? -v : v; }
int max_(int a, int b) { return a > b ? a : b; }

void drawFinder(Matrix& m, int cx, int cy) {
    for (int dy = -4; dy <= 4; dy++) {
        for (int dx = -4; dx <= 4; dx++) {
            int x = cx + dx, y = cy + dy;
            if (x < 0 || y < 0 || x >= m.size || y >= m.size) continue;
            int dist = max_(abs_(dx), abs_(dy));
            m.setFn(x, y, dist != 2 && dist != 4);
        }
    }
}

void drawAlignment(Matrix& m, int cx, int cy) {
    for (int dy = -2; dy <= 2; dy++) {
        for (int dx = -2; dx <= 2; dx++) m.setFn(cx + dx, cy + dy, max_(abs_(dx), abs_(dy)) != 1);
    }
}

void drawFormat(Matrix& m, int mask) {
    const int eccBitsM = 0;  // Format-Kennung für Stufe M
    int data = (eccBitsM << 3) | mask;
    int rem = data;
    for (int i = 0; i < 10; i++) rem = (rem << 1) ^ ((rem >> 9) * 0x537);
    int bits = ((data << 10) | rem) ^ 0x5412;
    auto bit = [&](int i) { return ((bits >> i) & 1) != 0; };

    for (int i = 0; i <= 5; i++) m.setFn(8, i, bit(i));
    m.setFn(8, 7, bit(6));
    m.setFn(8, 8, bit(7));
    m.setFn(7, 8, bit(8));
    for (int i = 9; i < 15; i++) m.setFn(14 - i, 8, bit(i));

    for (int i = 0; i < 8; i++) m.setFn(m.size - 1 - i, 8, bit(i));
    for (int i = 8; i < 15; i++) m.setFn(8, m.size - 15 + i, bit(i));
    m.setFn(8, m.size - 8, true);  // festes dunkles Modul
}

void drawFunctionPatterns(Matrix& m) {
    for (int i = 0; i < m.size; i++) {
        m.setFn(6, i, i % 2 == 0);
        m.setFn(i, 6, i % 2 == 0);
    }
    drawFinder(m, 3, 3);
    drawFinder(m, m.size - 4, 3);
    drawFinder(m, 3, m.size - 4);

    if (m.ver >= 2) {
        // Versionen 2-6: nur eine Ausrichtungsmarke unten rechts. Die Positionen (6,p) und (p,6)
        // würden die Finder-Muster überlappen und entfallen.
        int p = m.size - 7;
        drawAlignment(m, p, p);
    }
    drawFormat(m, 0);  // reserviert die Bereiche, Inhalt wird später überschrieben
}

void placeData(Matrix& m, const uint8_t* data, int len) {
    int i = 0;
    for (int right = m.size - 1; right >= 1; right -= 2) {
        if (right == 6) right = 5;
        for (int vert = 0; vert < m.size; vert++) {
            for (int j = 0; j < 2; j++) {
                int x = right - j;
                bool upward = ((right + 1) & 2) == 0;
                int y = upward ? m.size - 1 - vert : vert;
                if (!m.fn[y * m.size + x] && i < len * 8) {
                    m.set(x, y, ((data[i >> 3] >> (7 - (i & 7))) & 1) != 0);
                    i++;
                }
            }
        }
    }
}

void applyMask(Matrix& m, int mask) {
    for (int y = 0; y < m.size; y++) {
        for (int x = 0; x < m.size; x++) {
            bool invert;
            switch (mask) {
                case 0: invert = (x + y) % 2 == 0; break;
                case 1: invert = y % 2 == 0; break;
                case 2: invert = x % 3 == 0; break;
                case 3: invert = (x + y) % 3 == 0; break;
                case 4: invert = (x / 3 + y / 2) % 2 == 0; break;
                case 5: invert = x * y % 2 + x * y % 3 == 0; break;
                case 6: invert = (x * y % 2 + x * y % 3) % 2 == 0; break;
                default: invert = ((x + y) % 2 + x * y % 3) % 2 == 0; break;
            }
            if (invert && !m.fn[y * m.size + x]) m.mod[y * m.size + x] ^= 1;
        }
    }
}

int penalty(const Matrix& m) {
    int result = 0;
    int n = m.size;

    // N1: Reihen und Spalten mit 5 oder mehr gleichen Modulen
    for (int dir = 0; dir < 2; dir++) {
        for (int a = 0; a < n; a++) {
            int run = 1;
            for (int b = 1; b < n; b++) {
                bool cur = dir ? m.get(a, b) : m.get(b, a);
                bool prev = dir ? m.get(a, b - 1) : m.get(b - 1, a);
                if (cur == prev) {
                    run++;
                    if (run == 5) result += 3;
                    else if (run > 5) result += 1;
                } else {
                    run = 1;
                }
            }
        }
    }

    // N2: 2x2-Blöcke gleicher Farbe
    for (int y = 0; y < n - 1; y++) {
        for (int x = 0; x < n - 1; x++) {
            bool c = m.get(x, y);
            if (c == m.get(x + 1, y) && c == m.get(x, y + 1) && c == m.get(x + 1, y + 1)) result += 3;
        }
    }

    // N3: Finder-ähnliche Muster 1011101 mit 4 hellen Modulen davor oder danach
    static const int pat[11] = {1, 0, 1, 1, 1, 0, 1, 0, 0, 0, 0};
    static const int patRev[11] = {0, 0, 0, 0, 1, 0, 1, 1, 1, 0, 1};
    for (int dir = 0; dir < 2; dir++) {
        for (int a = 0; a < n; a++) {
            for (int b = 0; b + 11 <= n; b++) {
                bool okA = true, okB = true;
                for (int k = 0; k < 11; k++) {
                    int v = dir ? m.get(a, b + k) : m.get(b + k, a);
                    if (v != pat[k]) okA = false;
                    if (v != patRev[k]) okB = false;
                }
                if (okA) result += 40;
                if (okB) result += 40;
            }
        }
    }

    // N4: Anteil dunkler Module
    int dark = 0;
    for (int i = 0; i < n * n; i++) dark += m.mod[i];
    int total = n * n;
    int diff = abs_(dark * 20 - total * 10);
    int k = (diff + total - 1) / total - 1;  // ceil(diff / total) - 1
    if (k < 0) k = 0;
    result += k * 10;

    return result;
}

}  // namespace

int qrEncode(const char* text, uint8_t* modules) {
    int len = (int)strlen(text);

    int ver = 0;
    for (int v = 1; v <= kQrMaxVersion; v++) {
        if (4 + 8 + 8 * len <= dataCodewords(v) * 8) {
            ver = v;
            break;
        }
    }
    if (ver == 0) return 0;

    // Datenbits: Modus 0100 (Byte), Länge (8 Bit bei Version 1-9), Bytes, Abschluss, Füllbytes
    int dataLen = dataCodewords(ver);
    uint8_t data[kMaxCodewords];
    memset(data, 0, sizeof(data));
    int bitPos = 0;
    auto put = [&](uint32_t value, int count) {
        for (int i = count - 1; i >= 0; i--) {
            if ((value >> i) & 1) data[bitPos >> 3] |= (uint8_t)(0x80 >> (bitPos & 7));
            bitPos++;
        }
    };
    put(0x4, 4);
    put((uint32_t)len, 8);
    for (int i = 0; i < len; i++) put((uint8_t)text[i], 8);
    int used = bitPos;
    int cap = dataLen * 8;
    int term = cap - used < 4 ? cap - used : 4;
    bitPos += term;  // Abschlussbits sind Nullen
    bitPos = (bitPos + 7) & ~7;
    for (uint8_t pad = 0xEC; bitPos < cap; pad ^= (0xEC ^ 0x11)) {
        data[bitPos >> 3] = pad;
        bitPos += 8;
    }

    // Fehlerkorrektur je Block und Verschränkung
    int numBlocks = kNumBlocks[ver];
    int eccLen = kEccPerBlock[ver];
    int total = kTotalCodewords[ver];
    int numShort = numBlocks - total % numBlocks;
    int shortLen = total / numBlocks;

    uint8_t gen[32];
    rsGenerator(eccLen, gen);

    uint8_t blocks[4][72];  // Blocklänge (inkl. Platzhalter) höchstens 68
    int blockLen = shortLen + 1;
    int k = 0;
    for (int i = 0; i < numBlocks; i++) {
        int datLen = shortLen - eccLen + (i < numShort ? 0 : 1);
        uint8_t ecc[32];
        rsRemainder(data + k, datLen, gen, eccLen, ecc);
        memcpy(blocks[i], data + k, datLen);
        k += datLen;
        int pos = datLen;
        if (i < numShort) blocks[i][pos++] = 0;  // Platzhalter, wird beim Verschränken übersprungen
        memcpy(blocks[i] + pos, ecc, eccLen);
    }

    uint8_t all[kMaxCodewords];
    int n = 0;
    for (int i = 0; i < blockLen; i++) {
        for (int j = 0; j < numBlocks; j++) {
            if (i != shortLen - eccLen || j >= numShort) all[n++] = blocks[j][i];
        }
    }

    // Matrix aufbauen, beste Maske wählen
    static Matrix m;  // groß (~3,4 KB), daher nicht auf dem Stack
    memset(&m, 0, sizeof(m));
    m.ver = ver;
    m.size = 4 * ver + 17;
    drawFunctionPatterns(m);
    placeData(m, all, n);

    int bestMask = 0, bestPenalty = 0x7FFFFFFF;
    for (int mask = 0; mask < 8; mask++) {
        applyMask(m, mask);
        drawFormat(m, mask);
        int p = penalty(m);
        if (p < bestPenalty) {
            bestPenalty = p;
            bestMask = mask;
        }
        applyMask(m, mask);  // XOR rückgängig machen
    }
    applyMask(m, bestMask);
    drawFormat(m, bestMask);

    memcpy(modules, m.mod, (size_t)m.size * m.size);
    return m.size;
}

}  // namespace pnx
