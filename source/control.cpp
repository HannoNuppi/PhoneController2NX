#include "control.h"

#include <arpa/inet.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "log.h"

namespace pnx {

bool executeCommand(const char* line, PadManager& pads, Config& cfg, const char* configPath) {
    if (!strncmp(line, "rotate", 6) && (line[6] == 0 || line[6] == ' ')) {
        pads.rotate();
        return true;
    }
    if (!strncmp(line, "players ", 8)) {
        long n = strtol(line + 8, nullptr, 10);
        if (n < 2 || n > kMaxPhones + 1) return false;
        pads.setMaxPlayers((int)n);
        cfg.maxPlayers = pads.maxPlayers();
        if (configPath) saveConfig(configPath, cfg);
        return true;
    }
    return false;
}

int pollCommands(const char* cmdPath, PadManager& pads, Config& cfg, const char* configPath) {
    char work[256];
    snprintf(work, sizeof(work), "%s.work", cmdPath);

    // Erst umbenennen: Befehle, die das Overlay danach anhängt, landen in einer neuen Datei und gehen nicht verloren.
    FILE* probe = fopen(cmdPath, "r");
    if (!probe) return 0;
    fclose(probe);
    remove(work);
    if (rename(cmdPath, work) != 0) return 0;

    FILE* f = fopen(work, "r");
    if (!f) return 0;
    int done = 0;
    char line[64];
    int lines = 0;
    while (fgets(line, sizeof(line), f) && lines++ < 64) {
        size_t n = strlen(line);
        while (n > 0 && (line[n - 1] == '\n' || line[n - 1] == '\r' || line[n - 1] == ' ')) line[--n] = 0;
        if (n == 0) continue;
        if (executeCommand(line, pads, cfg, configPath)) {
            done++;
        } else {
            LOG("Unbekannter Befehl: %s", line);
        }
    }
    fclose(f);
    remove(work);
    return done;
}

bool writeStatusFile(const char* path, uint32_t ip, uint16_t port, const PadManager& pads) {
    FILE* f = fopen(path, "w");
    if (!f) return false;
    if (ip) {
        in_addr a;
        a.s_addr = ip;
        fprintf(f, "http://%s:%u\n", inet_ntoa(a), (unsigned)port);
    } else {
        fprintf(f, "Kein Netzwerk\n");
    }
    fprintf(f, "max_players=%d\nseated=%d\nqueued=%d\nphones=%d\nrev=%u\n", pads.maxPlayers(), pads.seatedCount(),
            pads.queuedCount(), pads.phoneCount(), (unsigned)pads.revision());
    return fclose(f) == 0;
}

}  // namespace pnx
