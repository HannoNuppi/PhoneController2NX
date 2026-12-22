// PhoneController2NX Begleit-App (Homebrew-Menü): zeigt Adresse und QR-Code des Sysmodules.
// Das Sysmodule schreibt seine Adresse nach sdmc:/config/phonecontroller2nx/status.txt.
#include <switch.h>

#include <cstdio>
#include <cstring>

#include "qr.h"

static const char* kStatusPath = "sdmc:/config/phonecontroller2nx/status.txt";
static const u64 kSysmoduleTitleId = 0x00FF0000504E5801ULL;

// Die Konsole kann nur ASCII: deshalb keine Umlaute.
enum class Running { Unknown, No, Yes };

static Running sysmoduleRunning(bool pmOk) {
    if (!pmOk) return Running::Unknown;
    u64 pid = 0;
    return R_SUCCEEDED(pmdmntGetProcessId(&pid, kSysmoduleTitleId)) ? Running::Yes : Running::No;
}

// Liest die erste Zeile; gibt true zurück, wenn sie eine http-Adresse ist.
static bool readUrl(char* out, size_t cap, bool* fileExists) {
    out[0] = 0;
    FILE* f = fopen(kStatusPath, "r");
    *fileExists = f != nullptr;
    if (!f) return false;
    bool ok = fgets(out, (int)cap, f) != nullptr;
    fclose(f);
    if (!ok) return false;
    out[strcspn(out, "\r\n")] = 0;
    return strncmp(out, "http://", 7) == 0;
}

static void moveTo(int row, int col) { printf("\x1b[%d;%dH", row, col); }

static void drawQr(const char* url) {
    static uint8_t modules[pnx::kQrMaxSize * pnx::kQrMaxSize];
    int n = pnx::qrEncode(url, modules);
    if (!n) {
        moveTo(3, 2);
        printf("Adresse zu lang fuer den QR-Code");
        return;
    }
    // Ein Modul = eine Konsolenzelle (16x16 Pixel, quadratisch). Ruhezone moeglichst 4 Module.
    int quiet = (38 - n) / 2;
    if (quiet > 4) quiet = 4;
    if (quiet < 2) quiet = 2;
    int dim = n + 2 * quiet;

    for (int y = 0; y < dim; y++) {
        moveTo(2 + y, 2);
        bool inverse = false;  // helle Module = invertiertes Leerzeichen (weiss), dunkle = normal (schwarz)
        for (int x = 0; x < dim; x++) {
            int mx = x - quiet, my = y - quiet;
            bool dark = mx >= 0 && my >= 0 && mx < n && my < n && modules[my * n + mx];
            if (dark == inverse) {  // Zustand wechseln
                inverse = !dark;
                printf(inverse ? "\x1b[7m" : "\x1b[0m");
            }
            putchar(' ');
        }
        printf("\x1b[0m");
    }
}

static void draw(const char* url, bool haveUrl, bool fileExists, Running running) {
    printf("\x1b[0m\x1b[2J");
    if (haveUrl) drawQr(url);

    const int col = 44;
    int row = 2;
    moveTo(row++, col);
    printf("PhoneController2NX");
    moveTo(row++, col);
    printf("------------------");
    row++;
    moveTo(row++, col);
    printf("Sysmodule: %s", running == Running::Yes ? "laeuft" : running == Running::No ? "LAEUFT NICHT" : "unbekannt");
    row++;

    if (haveUrl) {
        moveTo(row++, col);
        printf("Adresse im Handy-Browser:");
        moveTo(row++, col);
        printf("%s", url);
        row++;
        moveTo(row++, col);
        printf("Handy und Switch muessen im");
        moveTo(row++, col);
        printf("selben WLAN sein. Kamera auf");
        moveTo(row++, col);
        printf("den Code richten oder die");
        moveTo(row++, col);
        printf("Adresse eintippen.");
    } else if (running == Running::No) {
        moveTo(row++, col);
        printf("Das Sysmodule ist nicht aktiv.");
        moveTo(row++, col);
        printf("Pruefe, ob auf der SD-Karte");
        moveTo(row++, col);
        printf("atmosphere/contents/");
        moveTo(row++, col);
        printf("00FF0000504E5801/flags/");
        moveTo(row++, col);
        printf("boot2.flag liegt, und starte");
        moveTo(row++, col);
        printf("die Switch neu.");
    } else {
        moveTo(row++, col);
        printf(fileExists ? "Keine Netzwerkadresse." : "Noch keine Adresse.");
        moveTo(row++, col);
        printf(fileExists ? "Mit dem WLAN verbinden." : "Das Sysmodule startet noch");
        moveTo(row++, col);
        printf(fileExists ? "" : "oder wurde nie gestartet.");
    }

    moveTo(44, col);
    printf("[X] Config   [+] Beenden");
}

// Config-Menue: bewusst noch leer, weitere Einstellungen folgen spaeter.
static void drawConfig() {
    printf("\x1b[0m\x1b[2J");
    moveTo(2, 2);
    printf("PhoneController2NX - Config");
    moveTo(3, 2);
    printf("---------------------------");
    moveTo(6, 2);
    printf("Hier ist noch nichts einstellbar.");
    moveTo(7, 2);
    printf("Weitere Funktionen folgen spaeter.");
    moveTo(10, 2);
    printf("Spieleranzahl und Rotation stellst du im");
    moveTo(11, 2);
    printf("Ultrahand-Overlay ein (waehrend eines Spiels).");
    moveTo(44, 2);
    printf("[B] Zurueck   [+] Beenden");
}

enum class Screen { Main, Config };

int main(int, char**) {
    consoleInit(nullptr);
    padConfigureInput(1, HidNpadStyleSet_NpadStandard);
    PadState pad;
    padInitializeDefault(&pad);

    bool pmOk = R_SUCCEEDED(pmdmntInitialize());

    char url[96] = {0}, lastUrl[96] = {1};
    bool lastHave = false, lastExists = false, first = true;
    Running lastRunning = Running::Unknown;

    Screen screen = Screen::Main;
    int frame = 0;
    while (appletMainLoop()) {
        padUpdate(&pad);
        u64 down = padGetButtonsDown(&pad);
        if (down & HidNpadButton_Plus) break;
        if (screen == Screen::Main && (down & HidNpadButton_X)) {
            screen = Screen::Config;
            drawConfig();
        } else if (screen == Screen::Config && (down & HidNpadButton_B)) {
            screen = Screen::Main;
            first = true;
            frame = 0;  // Hauptbild sofort neu zeichnen
        }

        if (screen == Screen::Main && frame % 60 == 0) {  // etwa einmal pro Sekunde
            bool exists = false;
            bool have = readUrl(url, sizeof(url), &exists);
            Running running = sysmoduleRunning(pmOk);
            if (first || have != lastHave || exists != lastExists || running != lastRunning ||
                strcmp(url, lastUrl) != 0) {
                draw(url, have, exists, running);
                memcpy(lastUrl, url, sizeof(url));
                lastHave = have;
                lastExists = exists;
                lastRunning = running;
                first = false;
            }
        }
        frame++;
        consoleUpdate(nullptr);
    }

    if (pmOk) pmdmntExit();
    consoleExit(nullptr);
    return 0;
}
