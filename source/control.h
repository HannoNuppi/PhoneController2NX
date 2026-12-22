// Steuerkanal zwischen Overlay/Companion und Sysmodule über Dateien auf der SD-Karte (portabel).
//
//   cmd.txt     Overlay -> Sysmodule: Zeilen "rotate" oder "players <2-8>", werden angehängt.
//               Das Sysmodule benennt die Datei um, liest sie, führt die Befehle aus und löscht sie.
//               Es gibt bewusst keine Steuerung über das Netzwerk.
//   status.txt  Sysmodule -> Overlay/Companion:
//                 Zeile 1: URL (http://IP:Port) oder "Kein Netzwerk"
//                 danach:  key=value (max_players, seated, queued, phones, rev)
#pragma once

#include <cstdint>

#include "config.h"
#include "padmanager.h"

namespace pnx {

// Liest und führt ausstehende Befehle aus. Rückgabe: Anzahl ausgeführter Befehle.
// Bei "players" wird cfg aktualisiert und, wenn configPath nicht null ist, gespeichert.
int pollCommands(const char* cmdPath, PadManager& pads, Config& cfg, const char* configPath);

// Führt eine einzelne Befehlszeile aus (für Tests). Rückgabe true, wenn der Befehl bekannt war.
bool executeCommand(const char* line, PadManager& pads, Config& cfg, const char* configPath);

// Schreibt die Statusdatei. ip = 0: kein Netzwerk (IPv4 in Netzwerk-Byte-Reihenfolge, wie gethostid()).
bool writeStatusFile(const char* path, uint32_t ip, uint16_t port, const PadManager& pads);

}  // namespace pnx
