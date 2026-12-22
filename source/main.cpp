// PhoneController2NX: Sysmodule, das Handys per Browser als zusätzliche Controller verfügbar macht.
#include <arpa/inet.h>
#include <sys/stat.h>
#include <switch.h>
#include <unistd.h>

#include <cstdio>
#include <cstring>

#include "config.h"
#include "control.h"
#include "hdls_backend.h"
#include "log.h"
#include "padmanager.h"
#include "webserver.h"
#include "webui.h"

using namespace pnx;

#define CONFIG_DIR "/config/phonecontroller2nx"
#define CONFIG_PATH CONFIG_DIR "/config.ini"
#define STATUS_PATH CONFIG_DIR "/status.txt"
#define CMD_PATH CONFIG_DIR "/cmd.txt"

extern "C" {
extern char* fake_heap_start;
extern char* fake_heap_end;

u32 __nx_applet_type = AppletType_None;
u32 __nx_fs_num_sessions = 1;

// Heap für das Sysmodule (inkl. Transfer-Memory der Sockets).
#define INNER_HEAP_SIZE 0x180000
size_t nx_inner_heap_size = INNER_HEAP_SIZE;
char nx_inner_heap[INNER_HEAP_SIZE];

void __libnx_initheap(void) {
    fake_heap_start = nx_inner_heap;
    fake_heap_end = nx_inner_heap + nx_inner_heap_size;
}

void __appInit(void) {
    Result rc = smInitialize();
    if (R_FAILED(rc)) diagAbortWithResult(MAKERESULT(Module_Libnx, LibnxError_InitFail_SM));

    // Firmware-Version setzen, damit libnx die passenden Aufrufvarianten nutzt.
    rc = setsysInitialize();
    if (R_SUCCEEDED(rc)) {
        SetSysFirmwareVersion fw;
        if (R_SUCCEEDED(setsysGetFirmwareVersion(&fw))) hosversionSet(MAKEHOSVERSION(fw.major, fw.minor, fw.micro));
        setsysExit();
    }

    rc = fsInitialize();
    if (R_FAILED(rc)) diagAbortWithResult(MAKERESULT(Module_Libnx, LibnxError_InitFail_FS));
    fsdevMountSdmc();

    // sm bleibt offen: Netzwerk und HID werden später (mit Wiederholung) initialisiert,
    // weil sie beim Systemstart noch nicht bereit sein können.
}

void __appExit(void) {
    fsdevUnmountAll();
    fsExit();
    smExit();
}
}

namespace {

// Große Objekte liegen im BSS, nicht auf dem (kleinen) Stack des Sysmodules.
HdlsBackend g_backend;
WebServer g_server;

uint32_t currentIp() { return (uint32_t)gethostid(); }

void sleepMs(uint64_t ms) { svcSleepThread(ms * 1000000ull); }

}  // namespace

int main(int, char**) {
    mkdir("/config", 0777);
    mkdir(CONFIG_DIR, 0777);
    writeDefaultConfigIfMissing(CONFIG_PATH);
    Config cfg = loadConfig(CONFIG_PATH);
    LOG("PhoneController2NX startet (Port %u, max %d Spieler, Spieler-1-Pflicht: %d)", (unsigned)cfg.port,
        cfg.maxPlayers, cfg.requireRealPlayer1 ? 1 : 0);

    // Netzwerk: beim Systemstart kann der Dienst noch fehlen -> wiederholen.
    SocketInitConfig sc = *socketGetDefaultInitConfig();
    // Bis zu 32 Verbindungen (Spieler plus Warteschlange): kleine Puffer, höhere Effizienz.
    sc.tcp_tx_buf_size = 0x2000;
    sc.tcp_rx_buf_size = 0x2000;
    sc.tcp_tx_buf_max_size = 0x4000;
    sc.tcp_rx_buf_max_size = 0x4000;
    sc.sb_efficiency = 4;
    while (R_FAILED(socketInitialize(&sc))) sleepMs(1000);

    g_backend.setDualPair(cfg.dualPair);
    while (!g_backend.init()) sleepMs(2000);

    PadManager* pads = new PadManager(g_backend, g_server, cfg.maxPlayers, cfg.requireRealPlayer1);

    while (!g_server.start(cfg.port, pads, kIndexHtml, kIndexHtmlSize)) {
        LOG("Webserver-Start auf Port %u fehlgeschlagen, neuer Versuch", (unsigned)cfg.port);
        sleepMs(2000);
    }

    uint32_t lastIp = currentIp();
    uint32_t lastRev = pads->revision();
    writeStatusFile(STATUS_PATH, lastIp, cfg.port, *pads);
    LOG("Server läuft, IP-Wert 0x%08x", lastIp);

    uint64_t lastNetCheck = nowMs();
    uint64_t lastCmdCheck = lastNetCheck;
    for (;;) {
        g_server.poll();
        pads->tick(nowMs());

        uint64_t now = nowMs();
        bool statusDirty = false;

        if (now - lastCmdCheck >= 250) {
            lastCmdCheck = now;
            pollCommands(CMD_PATH, *pads, cfg, CONFIG_PATH);
        }
        if (pads->revision() != lastRev) {
            lastRev = pads->revision();
            statusDirty = true;
        }
        if (now - lastNetCheck >= 2000) {
            lastNetCheck = now;
            uint32_t ip = currentIp();
            bool restart = g_server.needsRestart();
            if (ip != lastIp) {
                LOG("Netzwerkadresse geändert (0x%08x -> 0x%08x)", lastIp, ip);
                lastIp = ip;
                statusDirty = true;
                restart = true;
            }
            if (restart) {
                g_server.stop();  // trennt Clients, PadManager räumt die virtuellen Controller auf
                while (!g_server.start(cfg.port, pads, kIndexHtml, kIndexHtmlSize)) sleepMs(1000);
            }
        }
        if (statusDirty) writeStatusFile(STATUS_PATH, lastIp, cfg.port, *pads);

        sleepMs(2);
    }

    // Wird im Normalbetrieb nie erreicht (Sysmodule laufen bis zum Herunterfahren).
    g_server.stop();
    g_backend.shutdown();
    socketExit();
    return 0;
}
