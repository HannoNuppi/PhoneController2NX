# PhoneController2NX

Sysmodule für eine gemoddete Nintendo Switch (Atmosphère), das **Handys und Tablets als zusätzliche Controller** nutzbar macht.
Die Handys brauchen keine App: Es genügt, im Browser die Adresse der Switch zu öffnen (iOS und Android).

> **Status: v0.2.**
> - Die Grundfunktion (Handys als Controller) wurde auf echter Hardware getestet und funktioniert.
> - **Neu und noch nicht auf Hardware getestet:** Warteschlange und Rotation, das Ultrahand-/Tesla-Overlay, das Config-Menü der
>   Begleit-App sowie die größeren Verbindungsgrenzen (bis zu 24 Handys, angepasste Socket-Puffer). Die Logik ist auf dem Host getestet,
>   das Overlay und die Switch-Programme bauen in GitHub Actions fehlerfrei.

## So funktioniert es

1. Das Sysmodule startet beim Hochfahren (`boot2.flag`) und öffnet einen kleinen Webserver (Standard: Port `8080`).
2. Auf dem Handy im selben WLAN `http://<IP-der-Switch>:8080` öffnen. Die Seite zeigt Tasten und Sticks.
3. Das Handy bekommt eine Spielernummer (2 bis 8) und wird über libnx `hiddbg` (HDLS) als virtueller Controller angemeldet.

**Adresse und QR-Code:** Im Homebrew-Menü die App **PhoneController2NX** öffnen. Sie zeigt die Adresse und einen QR-Code,
den man mit der Handy-Kamera scannt. Dort steht auch, ob das Sysmodule läuft.
Die Adresse steht außerdem in `sd:/config/phonecontroller2nx/status.txt`
(und in den Switch-Netzwerkeinstellungen unter „Verbindungsstatus“).

### Events: Warteschlange, Rotation und Overlay

Für größere Runden gibt es ein **Ultrahand-/Tesla-Overlay** (`sd:/switch/.overlays/PhoneController2NX.ovl`, öffnet sich mit dem Overlay-Kombo, auch im Spiel):

- zeigt den **QR-Code** und die Adresse noch einmal,
- **Spieleranzahl** umschalten: **4** oder **8** Spieler insgesamt (inklusive Spieler 1). Gilt sofort und wird in `config.ini` gespeichert.
  Beim Verkleinern gehen die Handys auf den höchsten Plätzen an den **Anfang** der Warteschlange.
- **Spieler rotieren**: Alle Handys, die gerade spielen, gehen ans **Ende der Warteschlange**. Die Handys am Anfang der Warteschlange
  füllen die Plätze auf. Wer bleibt (wenn weniger Wartende als Plätze da sind), behält seinen Platz.
  Beispiel bei 4 Spielern (3 Plätze): spielen A, B, C und warten D, E, dann spielen nach der Rotation D, E, A und es warten B, C.
- zeigt, wie viele Handys spielen und wie viele warten.

Wer keinen freien Platz findet, wartet automatisch in der Warteschlange (bis zu 24 Handys gleichzeitig). Das Handy zeigt „Warteschlange, Platz X von Y“
und rückt auf, sobald ein Platz frei wird (jemand geht, Rotation oder höheres Limit).
Die Begleit-App hat zusätzlich ein (noch leeres) **Config**-Menü (Taste X).

Das Overlay steuert das Sysmodule über Dateien in `sd:/config/phonecontroller2nx/` (bewusst nicht über das Netzwerk):
`cmd.txt` (Befehle `rotate`, `players 4`, `players 8`; das Sysmodule liest sie etwa alle 250 ms und löscht die Datei) und `status.txt`
(Zeile 1: Adresse, danach `max_players`, `seated`, `queued`, `phones`, `rev`).

### Regeln

- **Spieler 1 ist immer ein echter Controller.** Handys belegen die Plätze dahinter: Spieler 2 bis 8, maximal 7 gleichzeitig; weitere warten in der Warteschlange.
  Solange kein echter Controller als Spieler 1 erkannt wird, warten die Handys (Anzeige: „Warte auf echten Controller“).
  Abschaltbar mit `require_real_player1=0`.
- **Spiele mit nur 4 Spielern** sehen nur die ersten 3 Handys, weil sie nur die Controller-Plätze 1 bis 4 lesen.
- **Controller-Typ** pro Handy wählbar: Pro-Controller, Doppel-Joy-Con, Joy-Con links, Joy-Con rechts.
  Die Oberfläche zeigt nur die Tasten, die der Typ wirklich hat. Die Auswahl wird im Browser gemerkt.
- **Bildschirm** passt sich Handy und Tablet an (Querformat empfohlen; im Hochformat erscheint auf Handys ein Hinweis).
- Mehrfach-Touch funktioniert: Stick und Tasten gleichzeitig, Rutschen zwischen Tasten, D-Pad mit Diagonalen.

### Bekannte Einschränkungen

- **Doppel-Joy-Con** wird standardmäßig als Pro-Controller angemeldet (gleicher Funktionsumfang, aber das Spiel sieht einen Pro-Controller).
  Mit `dual_joycon=pair` meldet das Modul stattdessen zwei Joy-Con an, die laut libnx-Dokumentation zusammengeführt werden sollen.
  Das ist **experimentell**: Im schlimmsten Fall erscheinen zwei getrennte Spieler.
- **SL und SR** der einzelnen Joy-Con: libnx maskiert beim Setzen des Zustands die Tastenbits 20 bis 27, dazu gehören SL/SR.
  Die Tasten werden gesendet, kommen aber evtl. nicht an. Das zeigt erst ein Test.
- **Kein Home- und kein Capture-Knopf** (technisch möglich, bewusst weggelassen).
- **Kein Bewegungssensor** (Gyro) und keine HD-Vibration.
- **Bildschirm wach halten** geht im Browser nur über HTTPS; hier (HTTP im LAN) stellt man die Display-Sperre am Handy am besten selbst aus.
- Die Erkennung „echter Controller = Spieler 1“ ist best effort. Wird nie ein echter Controller erkannt, blockiert die Sperre nicht.
- Kein Passwort: Wer im selben Netz die Adresse kennt, kann sich als Controller verbinden. Nur in vertrauten Netzen nutzen.

## Installation

Unter **Releases** den Eintrag „Aktueller Stand (main)“ öffnen, `PhoneController2NX-sd-card.zip` herunterladen,
den Inhalt in den Hauptordner der SD-Karte entpacken und die Switch neu starten.
(Jeder Push auf `main` baut automatisch neu und aktualisiert dieses Release; ohne Anmeldung herunterladbar.)

```
sd:/atmosphere/contents/00FF0000504E5801/exefs.nsp
sd:/atmosphere/contents/00FF0000504E5801/flags/boot2.flag
sd:/switch/PhoneController2NX/PhoneController2NX.nro      (Begleit-App mit QR-Code)
sd:/switch/.overlays/PhoneController2NX.ovl               (Ultrahand-/Tesla-Overlay)
```

Konfiguration (wird beim ersten Start angelegt): `sd:/config/phonecontroller2nx/config.ini`

```ini
port=8080
max_players=8          # Spieler insgesamt inkl. Spieler 1 (2-8), im Overlay auf 4/8 umschaltbar
require_real_player1=1
dual_joycon=pro        # oder: pair (experimentell)
```

Der ältere Schlüssel `max_phones` (Handys ohne Spieler 1) wird noch gelesen; `max_players` hat Vorrang.

Log: `sd:/config/phonecontroller2nx/log.txt` (wird bei jedem Start neu begonnen, max. 64 KB).

## Bauen

Mit devkitPro (devkitA64, libnx 4.x) oder im Docker-Image `devkitpro/devkita64`:

```sh
make            # erzeugt PhoneController2NX.nsp
```

```sh
make -C companion   # erzeugt die Begleit-App companion/PhoneController2NX.nro
```

```sh
git clone https://github.com/WerWolv/libtesla libtesla   # Overlay-Bibliothek (CI nutzt Commit f766e9b)
make -C overlay      # erzeugt overlay/PhoneController2NX.ovl
```

GitHub Actions baut bei jedem Push (`.github/workflows/build.yml`): Host-Tests, Sysmodule, Begleit-App und Overlay.
Das fertige SD-Karten-Paket liegt als Artifact am Lauf und (nur für `main`) als Release „latest“.

### Web-Oberfläche ändern

Die Seite liegt in `web/index.html`. Der Switch-Build bettet sie als `source/webui.h` ein:

```sh
python3 tools/embed_web.py
```

### Host-Tests (ohne Switch)

Der gesamte Netzwerk- und Slot-Code läuft auch auf Linux/macOS mit einem Fake-Backend:

```sh
make -C host test      # Einheitentests (SHA-1, Base64, WebSocket-Frames, Protokoll, Config)
make -C host host_server && node host/test_queue.js   # Warteschlange und Rotation (Node 22)
python3 tools/verify_qr.py   # QR-Encoder gegen ZXing/OpenCV prüfen (pip install zxing-cpp opencv-python-headless numpy)
make -C host server    # Testserver auf http://127.0.0.1:8080 (Eingaben erscheinen im Terminal)
kill -USR1 <pid>       # simuliert „echter Controller als Spieler 1 verschwindet/kommt“
```

## Aufbau

| Datei | Aufgabe |
| --- | --- |
| `web/index.html` | Controller-Oberfläche im Browser (Pointer-Events, Multi-Touch) |
| `source/webserver.*` | nicht blockierender HTTP- und WebSocket-Server (POSIX-Sockets) |
| `source/wsproto.*` | SHA-1, Base64, WebSocket-Handshake und -Frames |
| `source/protocol.*` | Nachrichtenformat, Filter je Controller-Typ |
| `source/padmanager.*` | Spielerplätze, Warteschlange, Rotation, Spieler-1-Regel, Weitergabe an das Backend |
| `source/control.*` | Befehlsdatei `cmd.txt` und Statusdatei `status.txt` |
| `source/hdls_backend.*` | **Switch-spezifisch:** virtuelle Controller über `hiddbg` |
| `source/main.cpp` | **Switch-spezifisch:** Sysmodule-Start, Hauptschleife, Netzwerk-Überwachung |
| `companion/` | Begleit-App (NRO): Adresse, QR-Code, Sysmodule-Status, Config-Menü (leer) |
| `overlay/` | Ultrahand-/Tesla-Overlay (libtesla): QR-Code, 4/8 Spieler, Rotation |
| `shared/qr.*` | QR-Encoder (Byte-Modus, Version 1 bis 6), auf dem Host gegen ZXing geprüft |
| `main.json` | Atmosphère-Berechtigungen (Title-ID `00FF0000504E5801`) |

### Protokoll (WebSocket `/ws`)

Handy → Switch, binär, little endian:

- `0x01` Zustand: `u32 Tasten, i16 lx, i16 ly, i16 rx, i16 ry` (13 Bytes, Sticks −32767..32767, y positiv = oben)
- `0x02` Typ wählen: `u8` (0 Pro, 1 Doppel, 2 Links, 3 Rechts)

Switch → Handy, JSON-Text: `{"t":"assign","player":2,"type":0}`, `{"t":"status","active":true,"reason":""}`, `{"t":"queue","pos":2,"total":5}` (Handy wartet), `{"t":"full"}` (mehr als 24 Verbindungen).

Der Browser sendet alle 100 ms den aktuellen Zustand als Lebenszeichen. Antwortet ein Handy 10 Sekunden nicht, wird der Platz freigegeben.
