#include "log.h"

#include <cstdarg>
#include <cstdio>

#include "webserver.h"  // nowMs

namespace pnx {

#ifdef __SWITCH__
static constexpr const char* kLogPath = "/config/phonecontroller2nx/log.txt";
static constexpr long kMaxLogBytes = 64 * 1024;
static bool g_logTruncated = false;
#endif

void logf(const char* fmt, ...) {
    char msg[256];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(msg, sizeof(msg), fmt, ap);
    va_end(ap);

#ifdef __SWITCH__
    // Beim ersten Schreiben nach dem Start alte Logs verwerfen; danach begrenzt anhängen.
    FILE* f = fopen(kLogPath, g_logTruncated ? "ab" : "wb");
    if (!f) return;
    g_logTruncated = true;
    if (ftell(f) < kMaxLogBytes) fprintf(f, "[%8llu] %s\n", (unsigned long long)nowMs(), msg);
    fclose(f);
#else
    fprintf(stderr, "[%8llu] %s\n", (unsigned long long)nowMs(), msg);
#endif
}

}  // namespace pnx
