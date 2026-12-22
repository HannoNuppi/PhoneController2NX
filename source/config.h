// Einfache Konfiguration: /config/phonecontroller2nx/config.ini (key=value, # = Kommentar)
#pragma once

#include <cstdint>

#include "protocol.h"

namespace pnx {

struct Config {
    uint16_t port = kDefaultPort;
    int maxPlayers = kMaxPhones + 1;  // Spieler insgesamt inklusive Spieler 1 (2..8), z. B. 4 oder 8
    bool requireRealPlayer1 = true;   // Handys erst anlegen, wenn Spieler 1 ein echter Controller ist
    bool dualPair = false;            // "Doppel-Joy-Con" als zwei zusammengeführte Joy-Con statt Pro-Controller
};

// Lädt die Datei, falls vorhanden. Unbekannte/ungültige Einträge werden ignoriert.
// Der alte Schlüssel max_phones (Handys ohne Spieler 1) wird weiter gelesen, max_players hat Vorrang.
Config loadConfig(const char* path);

// Schreibt die Konfiguration (mit Kommentaren). Rückgabe false bei Schreibfehler.
bool saveConfig(const char* path, const Config& cfg);

// Schreibt eine Standard-Konfiguration, falls die Datei noch nicht existiert.
void writeDefaultConfigIfMissing(const char* path);

}  // namespace pnx
