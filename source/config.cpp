#include "config.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace pnx {

static char* trim(char* s) {
    while (*s == ' ' || *s == '\t') s++;
    size_t n = strlen(s);
    while (n > 0 && (s[n - 1] == ' ' || s[n - 1] == '\t' || s[n - 1] == '\r' || s[n - 1] == '\n')) s[--n] = 0;
    return s;
}

static bool parseBool(const char* v, bool def) {
    if (!strcmp(v, "1") || !strcmp(v, "true") || !strcmp(v, "yes")) return true;
    if (!strcmp(v, "0") || !strcmp(v, "false") || !strcmp(v, "no")) return false;
    return def;
}

Config loadConfig(const char* path) {
    Config cfg;
    FILE* f = fopen(path, "r");
    if (!f) return cfg;

    bool haveMaxPlayers = false;
    char line[128];
    while (fgets(line, sizeof(line), f)) {
        char* s = trim(line);
        if (*s == 0 || *s == '#') continue;
        char* eq = strchr(s, '=');
        if (!eq) continue;
        *eq = 0;
        char* key = trim(s);
        char* val = trim(eq + 1);

        if (!strcmp(key, "port")) {
            long p = strtol(val, nullptr, 10);
            if (p >= 1024 && p <= 65535) cfg.port = (uint16_t)p;
        } else if (!strcmp(key, "max_players")) {
            long n = strtol(val, nullptr, 10);
            if (n >= 2 && n <= kMaxPhones + 1) {
                cfg.maxPlayers = (int)n;
                haveMaxPlayers = true;
            }
        } else if (!strcmp(key, "max_phones")) {  // alter Schlüssel
            long n = strtol(val, nullptr, 10);
            if (n >= 1 && n <= kMaxPhones && !haveMaxPlayers) cfg.maxPlayers = (int)n + 1;
        } else if (!strcmp(key, "require_real_player1")) {
            cfg.requireRealPlayer1 = parseBool(val, cfg.requireRealPlayer1);
        } else if (!strcmp(key, "dual_joycon")) {
            if (!strcmp(val, "pair")) cfg.dualPair = true;
            else if (!strcmp(val, "pro")) cfg.dualPair = false;
        }
    }
    fclose(f);
    return cfg;
}

bool saveConfig(const char* path, const Config& cfg) {
    FILE* f = fopen(path, "w");
    if (!f) return false;
    fprintf(f,
            "# PhoneController2NX\n"
            "# Port des Webservers (Handy-Browser: http://<Switch-IP>:<port>)\n"
            "port=%u\n"
            "# Spieler insgesamt inklusive Spieler 1 (2-%d), z. B. 4 oder 8. Spieler 1 bleibt immer ein echter\n"
            "# Controller. Weitere Handys warten in der Warteschlange. Auch im Ultrahand-Overlay umschaltbar.\n"
            "max_players=%d\n"
            "# 1 = Handys erst verbinden, wenn ein echter Controller als Spieler 1 da ist\n"
            "require_real_player1=%d\n"
            "# Doppel-Joy-Con: pro = als Pro-Controller anmelden (sicher), pair = zwei zusammengeführte\n"
            "# Joy-Con (experimentell, braucht Hardware-Test)\n"
            "dual_joycon=%s\n",
            (unsigned)cfg.port, kMaxPhones + 1, cfg.maxPlayers, cfg.requireRealPlayer1 ? 1 : 0,
            cfg.dualPair ? "pair" : "pro");
    return fclose(f) == 0;
}

void writeDefaultConfigIfMissing(const char* path) {
    FILE* f = fopen(path, "r");
    if (f) {
        fclose(f);
        return;
    }
    saveConfig(path, Config());
}

}  // namespace pnx
