#include "webserver.h"

#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <strings.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "wsproto.h"

#ifndef MSG_NOSIGNAL
#define MSG_NOSIGNAL 0
#endif

namespace pnx {

uint64_t nowMs() {
    timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000ull + (uint64_t)ts.tv_nsec / 1000000ull;
}

static constexpr uint64_t kHttpTimeoutMs = 5000;
static constexpr uint64_t kWsIdleTimeoutMs = 10000;
static constexpr uint64_t kPingIntervalMs = 3000;
static constexpr uint64_t kCloseTimeoutMs = 2000;

static bool wouldBlock() { return errno == EAGAIN || errno == EWOULDBLOCK; }

static void setNonBlocking(int fd) {
    int fl = fcntl(fd, F_GETFL, 0);
    if (fl >= 0) fcntl(fd, F_SETFL, fl | O_NONBLOCK);
}

// Sucht einen Header (ohne Groß-/Kleinschreibung) und kopiert den Wert nach out.
static bool headerValue(const char* req, const char* name, char* out, size_t cap) {
    size_t nl = strlen(name);
    const char* line = strstr(req, "\r\n");
    while (line) {
        line += 2;
        if (strncasecmp(line, name, nl) == 0 && line[nl] == ':') {
            const char* v = line + nl + 1;
            while (*v == ' ' || *v == '\t') v++;
            size_t i = 0;
            while (v[i] && v[i] != '\r' && v[i] != '\n' && i + 1 < cap) {
                out[i] = v[i];
                i++;
            }
            while (i > 0 && (out[i - 1] == ' ' || out[i - 1] == '\t')) i--;
            out[i] = 0;
            return true;
        }
        line = strstr(line, "\r\n");
    }
    return false;
}

static bool containsNoCase(const char* hay, const char* needle) {
    size_t nl = strlen(needle);
    for (; *hay; hay++) {
        if (strncasecmp(hay, needle, nl) == 0) return true;
    }
    return false;
}

WebServer::WebServer() {}

WebServer::~WebServer() { stop(); }

void WebServer::resetClient(Client& c) {
    c.fd = -1;
    c.state = State::Http;
    c.wsOpened = false;
    c.closeAfterFlush = false;
    c.openedMs = c.lastRx = c.lastPing = c.closeMs = 0;
    c.reqLen = 0;
    c.inLen = 0;
    c.outOff = c.outLen = 0;
    c.body = nullptr;
    c.bodyOff = c.bodyLen = 0;
}

bool WebServer::start(uint16_t port, Handler* handler, const char* html, size_t htmlLen) {
    stop();
    handler_ = handler;
    acceptErrors_ = 0;
    html_ = html;
    htmlLen_ = htmlLen;
    for (auto& c : clients_) resetClient(c);

    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) return false;

    int one = 1;
    setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &one, sizeof(one));

    sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(port);

    if (bind(fd, (sockaddr*)&addr, sizeof(addr)) < 0 || listen(fd, 8) < 0) {
        close(fd);
        return false;
    }
    setNonBlocking(fd);
    listenFd_ = fd;
    return true;
}

void WebServer::stop() {
    for (int i = 0; i < kMaxClients; i++) {
        if (clients_[i].fd >= 0) drop(i);
    }
    if (listenFd_ >= 0) {
        close(listenFd_);
        listenFd_ = -1;
    }
}

void WebServer::drop(int ci) {
    Client& c = clients_[ci];
    if (c.fd < 0) return;
    int fd = c.fd;
    bool opened = c.wsOpened;
    c.fd = -1;  // zuerst: Handler darf nicht mehr an diesen Client senden
    c.wsOpened = false;
    close(fd);
    if (opened && handler_) handler_->onClose(ci);
    resetClient(c);
}

void WebServer::acceptClients(uint64_t now) {
    for (int n = 0; n < 4; n++) {
        int fd = accept(listenFd_, nullptr, nullptr);
        if (fd < 0) {
            if (!wouldBlock() && errno != ECONNABORTED && errno != EINTR) acceptErrors_++;
            return;
        }
        acceptErrors_ = 0;

        int slot = -1;
        for (int i = 0; i < kMaxClients; i++) {
            if (clients_[i].fd < 0) {
                slot = i;
                break;
            }
        }
        if (slot < 0) {
            close(fd);
            continue;
        }

        setNonBlocking(fd);
        int one = 1;
        setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &one, sizeof(one));

        Client& c = clients_[slot];
        resetClient(c);
        c.fd = fd;
        c.openedMs = c.lastRx = c.lastPing = now;
    }
}

void WebServer::poll() {
    if (listenFd_ < 0) return;
    uint64_t now = nowMs();
    acceptClients(now);
    for (int i = 0; i < kMaxClients; i++) {
        if (clients_[i].fd >= 0) service(i, now);
    }
}

bool WebServer::queue(Client& c, const uint8_t* data, size_t n) {
    if (c.outOff == c.outLen) {
        c.outOff = c.outLen = 0;
    } else if (c.outOff > 0) {
        memmove(c.out, c.out + c.outOff, c.outLen - c.outOff);
        c.outLen -= c.outOff;
        c.outOff = 0;
    }
    if (c.outLen + n > sizeof(c.out)) return false;
    memcpy(c.out + c.outLen, data, n);
    c.outLen += n;
    return true;
}

void WebServer::sendText(int ci, const char* text) {
    if (ci < 0 || ci >= kMaxClients) return;
    Client& c = clients_[ci];
    if (c.fd < 0 || c.state != State::Ws) return;

    uint8_t frame[200];
    size_t n = ws::buildFrame(ws::kOpText, (const uint8_t*)text, strlen(text), frame, sizeof(frame));
    if (n == 0) return;
    if (!queue(c, frame, n)) drop(ci);  // Client liest nicht mehr -> trennen
}

void WebServer::closeClient(int ci) {
    if (ci < 0 || ci >= kMaxClients) return;
    Client& c = clients_[ci];
    if (c.fd < 0 || c.state == State::Closing) return;

    if (c.state == State::Ws) {
        const uint8_t code[2] = {0x03, 0xE8};  // 1000 normal closure
        uint8_t frame[8];
        size_t n = ws::buildFrame(ws::kOpClose, code, 2, frame, sizeof(frame));
        if (n) queue(c, frame, n);
    }
    c.state = State::Closing;
    c.closeAfterFlush = true;
    c.closeMs = nowMs();
}

void WebServer::respondSimple(int ci, int code, const char* reason) {
    Client& c = clients_[ci];
    int n = snprintf((char*)c.out, sizeof(c.out),
                     "HTTP/1.1 %d %s\r\nContent-Length: 0\r\nConnection: close\r\n\r\n", code, reason);
    c.outOff = 0;
    c.outLen = n > 0 ? (size_t)n : 0;
    c.state = State::Closing;
    c.closeAfterFlush = true;
    c.closeMs = nowMs();
}

void WebServer::handleRequest(int ci, uint64_t now) {
    Client& c = clients_[ci];
    c.req[c.reqLen] = 0;

    char method[8] = {0}, path[64] = {0};
    if (sscanf(c.req, "%7s %63s", method, path) != 2) {
        respondSimple(ci, 400, "Bad Request");
        return;
    }
    if (strcmp(method, "GET") != 0) {
        respondSimple(ci, 405, "Method Not Allowed");
        return;
    }
    char* q = strchr(path, '?');
    if (q) *q = 0;

    if (strcmp(path, "/ws") == 0) {
        char upgrade[32] = {0}, key[64] = {0}, accept[40] = {0};
        if (!headerValue(c.req, "Upgrade", upgrade, sizeof(upgrade)) ||
            !containsNoCase(upgrade, "websocket") ||
            !headerValue(c.req, "Sec-WebSocket-Key", key, sizeof(key)) ||
            !ws::acceptKey(key, accept, sizeof(accept))) {
            respondSimple(ci, 400, "Bad Request");
            return;
        }
        int n = snprintf((char*)c.out, sizeof(c.out),
                         "HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\n"
                         "Connection: Upgrade\r\nSec-WebSocket-Accept: %s\r\n\r\n", accept);
        c.outOff = 0;
        c.outLen = n > 0 ? (size_t)n : 0;
        c.state = State::Ws;
        c.wsOpened = true;
        c.lastRx = c.lastPing = now;
        c.reqLen = 0;
        c.inLen = 0;
        if (handler_ && !handler_->onOpen(ci)) {
            // Handler hat abgelehnt und ggf. selbst closeClient aufgerufen
            if (clients_[ci].fd >= 0) closeClient(ci);
        }
        return;
    }

    if (strcmp(path, "/") == 0 || strcmp(path, "/index.html") == 0) {
        int n = snprintf((char*)c.out, sizeof(c.out),
                         "HTTP/1.1 200 OK\r\nContent-Type: text/html; charset=utf-8\r\n"
                         "Content-Length: %zu\r\nCache-Control: no-store\r\nConnection: close\r\n\r\n",
                         htmlLen_);
        c.outOff = 0;
        c.outLen = n > 0 ? (size_t)n : 0;
        c.body = html_;
        c.bodyOff = 0;
        c.bodyLen = htmlLen_;
        c.state = State::Closing;
        c.closeAfterFlush = true;
        c.closeMs = now;
        return;
    }

    if (strcmp(path, "/favicon.ico") == 0) {
        respondSimple(ci, 204, "No Content");
        return;
    }
    respondSimple(ci, 404, "Not Found");
}

bool WebServer::readClient(int ci, uint64_t now) {
    Client& c = clients_[ci];
    for (;;) {
        uint8_t* dst;
        size_t cap;
        if (c.state == State::Http) {
            dst = (uint8_t*)c.req + c.reqLen;
            cap = sizeof(c.req) - 1 - c.reqLen;
        } else if (c.state == State::Ws) {
            dst = c.in + c.inLen;
            cap = sizeof(c.in) - c.inLen;
        } else {
            return true;
        }
        if (cap == 0) return true;

        ssize_t n = recv(c.fd, dst, cap, 0);
        if (n > 0) {
            c.lastRx = now;
            if (c.state == State::Http) c.reqLen += (size_t)n;
            else c.inLen += (size_t)n;
            if (c.state == State::Http) return true;  // erst Header auswerten
            continue;
        }
        if (n == 0) {
            drop(ci);
            return false;
        }
        if (wouldBlock()) return true;
        drop(ci);
        return false;
    }
}

bool WebServer::processFrames(int ci) {
    Client& c = clients_[ci];
    while (c.state == State::Ws && c.inLen > 0) {
        ws::Frame f;
        ws::FrameStatus st = ws::parseFrame(c.in, c.inLen, f);
        if (st == ws::FrameStatus::NeedMore) {
            if (c.inLen == sizeof(c.in)) {  // Frame größer als Puffer
                drop(ci);
                return false;
            }
            break;
        }
        if (st == ws::FrameStatus::Invalid) {
            drop(ci);
            return false;
        }

        switch (f.opcode) {
            case ws::kOpText:
            case ws::kOpBinary:
                if (!f.fin) {  // Fragmentierung wird nicht unterstützt
                    drop(ci);
                    return false;
                }
                if (handler_) handler_->onMessage(ci, f.payload, f.payloadLen);
                break;
            case ws::kOpPing: {
                uint8_t frame[140];
                size_t n = ws::buildFrame(ws::kOpPong, f.payload, f.payloadLen, frame, sizeof(frame));
                if (n) queue(c, frame, n);
                break;
            }
            case ws::kOpPong:
                break;
            case ws::kOpClose:
                closeClient(ci);
                break;
            default:  // Continuation oder unbekannt
                drop(ci);
                return false;
        }
        if (clients_[ci].fd < 0) return false;

        size_t rest = c.inLen - f.consumed;
        if (rest) memmove(c.in, c.in + f.consumed, rest);
        c.inLen = rest;
    }
    return true;
}

bool WebServer::flush(int ci) {
    Client& c = clients_[ci];
    while (c.outOff < c.outLen) {
        ssize_t n = send(c.fd, c.out + c.outOff, c.outLen - c.outOff, MSG_NOSIGNAL);
        if (n > 0) {
            c.outOff += (size_t)n;
        } else if (n < 0 && !wouldBlock()) {
            drop(ci);
            return false;
        } else {
            return true;
        }
    }
    c.outOff = c.outLen = 0;

    while (c.bodyOff < c.bodyLen) {
        ssize_t n = send(c.fd, c.body + c.bodyOff, c.bodyLen - c.bodyOff, MSG_NOSIGNAL);
        if (n > 0) {
            c.bodyOff += (size_t)n;
        } else if (n < 0 && !wouldBlock()) {
            drop(ci);
            return false;
        } else {
            return true;
        }
    }

    if (c.closeAfterFlush) {
        drop(ci);
        return false;
    }
    return true;
}

void WebServer::service(int ci, uint64_t now) {
    Client& c = clients_[ci];

    if (!readClient(ci, now)) return;

    if (c.state == State::Http) {
        c.req[c.reqLen] = 0;
        if (strstr(c.req, "\r\n\r\n")) {
            handleRequest(ci, now);
        } else if (c.reqLen >= sizeof(c.req) - 1) {
            respondSimple(ci, 431, "Request Header Fields Too Large");
        }
    }
    if (clients_[ci].fd < 0) return;

    if (c.state == State::Ws && !processFrames(ci)) return;

    if (!flush(ci)) return;

    // Zeitüberwachung
    switch (c.state) {
        case State::Http:
            if (now - c.openedMs > kHttpTimeoutMs) drop(ci);
            break;
        case State::Ws:
            if (now - c.lastRx > kWsIdleTimeoutMs) {
                drop(ci);
            } else if (now - c.lastPing >= kPingIntervalMs) {
                c.lastPing = now;
                uint8_t frame[4];
                size_t n = ws::buildFrame(ws::kOpPing, nullptr, 0, frame, sizeof(frame));
                if (n) queue(c, frame, n);
            }
            break;
        case State::Closing:
            if (now - c.closeMs > kCloseTimeoutMs) drop(ci);
            break;
    }
}

}  // namespace pnx
