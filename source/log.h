// Minimales Logging: Host -> stderr, Switch -> /config/phonecontroller2nx/log.txt
#pragma once

namespace pnx {
void logf(const char* fmt, ...) __attribute__((format(printf, 1, 2)));
}

#define LOG(...) ::pnx::logf(__VA_ARGS__)
