// Einfache Konfiguration: /config/phonecontroller2nx/config.ini (key=value, # = Kommentar)
#pragma once

#include <cstdint>

#include "protocol.h"

namespace pnx {

struct Config {
    uint16_t port = kDefaultPort;
    int maxPhones = kMaxPhones;       // 1..7
    bool requireRealPlayer1 = true;   // Handys erst anlegen, wenn Spieler 1 ein echter Controller ist
    bool dualPair = false;            // "Doppel-Joy-Con" als zwei zusammengeführte Joy-Con statt Pro-Controller
};

// Lädt die Datei, falls vorhanden. Unbekannte/ungültige Einträge werden ignoriert.
Config loadConfig(const char* path);

// Schreibt eine Standard-Konfiguration, falls die Datei noch nicht existiert.
void writeDefaultConfigIfMissing(const char* path);

}  // namespace pnx
