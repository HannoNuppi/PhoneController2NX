// Gibt einen QR-Code als PBM (Text) aus; Aufruf: qr_dump "text" > out.pbm
#include <cstdio>
#include <cstring>

#include "../shared/qr.h"

int main(int argc, char** argv) {
    if (argc < 2) return 2;
    static uint8_t m[pnx::kQrMaxSize * pnx::kQrMaxSize];
    int n = pnx::qrEncode(argv[1], m);
    if (!n) { fprintf(stderr, "passt nicht\n"); return 1; }
    const int quiet = 4, scale = 8;
    int dim = (n + 2 * quiet) * scale;
    printf("P1\n%d %d\n", dim, dim);
    for (int y = 0; y < dim; y++) {
        for (int x = 0; x < dim; x++) {
            int mx = x / scale - quiet, my = y / scale - quiet;
            bool dark = mx >= 0 && my >= 0 && mx < n && my < n && m[my * n + mx];
            putchar(dark ? '1' : '0');
        }
        putchar('\n');
    }
    return 0;
}
