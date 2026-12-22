// Minimaler QR-Code-Encoder: Byte-Modus, Fehlerkorrektur M, Version 1 bis 6 (bis 106 Zeichen).
// Genügt für Adressen wie http://192.168.178.23:8080. Rein portabel.
#pragma once

#include <cstdint>

namespace pnx {

constexpr int kQrMaxVersion = 6;
constexpr int kQrMaxSize = 4 * kQrMaxVersion + 17;  // 41 Module

// Erzeugt den QR-Code für den Text (NUL-terminiert, als Bytes kodiert).
// modules: kQrMaxSize*kQrMaxSize Bytes, Zeile für Zeile, 1 = dunkel.
// Rückgabe: Kantenlänge in Modulen, oder 0, wenn der Text nicht in Version 6 passt.
int qrEncode(const char* text, uint8_t* modules);

}  // namespace pnx
