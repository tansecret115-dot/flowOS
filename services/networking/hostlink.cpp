#include "flowos/services.h"

#include <arpa/inet.h>
#include <fcntl.h>
#include <ifaddrs.h>
#include <netdb.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>

#include <algorithm>
#include <cerrno>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>

namespace flowos {
namespace {
int64_t monoMs() {
    using namespace std::chrono;
    return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
}

std::string trimCopy(const std::string& s) {
    size_t a = 0, b = s.size();
    while (a < b && (s[a] == ' ' || s[a] == '\t' || s[a] == '\r' || s[a] == '\n')) a++;
    while (b > a && (s[b - 1] == ' ' || s[b - 1] == '\t' || s[b - 1] == '\r' || s[b - 1] == '\n')) b--;
    return s.substr(a, b - a);
}

bool readText(const char* path, std::string& out) {
    std::ifstream f(path);
    if (!f) return false;
    std::string line;
    std::getline(f, line);
    out = line;
    return true;
}

int64_t readInt(const char* path) {
    std::string v;
    if (!readText(path, v)) return 0;
    try { return std::stoll(trimCopy(v)); } catch (...) { return 0; }
}

void logLine(const std::string& s) {
    std::fprintf(stderr, "flowOS: %s\n", s.c_str());
}

// Runs on a worker thread. DNS + TCP + one HTTP HEAD, with short timeouts.
bool httpProbe(std::string& detail, int& ms) {
    const int64_t started = monoMs();
    struct addrinfo hints {};
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    struct addrinfo* res = nullptr;
    if (getaddrinfo("example.com", "80", &hints, &res) != 0 || !res) {
        detail = "DNS lookup failed";
        return false;
    }
    int fd = -1;
    for (auto* ai = res; ai; ai = ai->ai_next) {
        fd = socket(ai->ai_family, ai->ai_socktype, ai->ai_protocol);
        if (fd < 0) continue;
        const int flags = fcntl(fd, F_GETFL, 0);
        fcntl(fd, F_SETFL, flags | O_NONBLOCK);
        int rc = connect(fd, ai->ai_addr, ai->ai_addrlen);
        if (rc < 0 && errno == EINPROGRESS) {
            fd_set wfds;
            FD_ZERO(&wfds);
            FD_SET(fd, &wfds);
            struct timeval tv {};
            tv.tv_sec = 3;
            rc = select(fd + 1, nullptr, &wfds, nullptr, &tv);
            if (rc > 0) {
                int soError = 0;
                socklen_t len = sizeof(soError);
                if (getsockopt(fd, SOL_SOCKET, SO_ERROR, &soError, &len) == 0 && soError == 0) {
                    fcntl(fd, F_SETFL, flags);
                    break;
                }
            }
        } else if (rc == 0) {
            fcntl(fd, F_SETFL, flags);
            break;
        }
        close(fd);
        fd = -1;
    }
    freeaddrinfo(res);
    if (fd < 0) {
        detail = "No route to example.com";
        return false;
    }
    struct timeval tv {};
    tv.tv_sec = 3;
    setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
    setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv));
    static const char request[] =
        "HEAD / HTTP/1.0\r\n"
        "Host: example.com\r\n"
        "User-Agent: flowOS/1.1 (wired network test)\r\n"
        "Connection: close\r\n\r\n";
    if (send(fd, request, sizeof(request) - 1, 0) <= 0) {
        close(fd);
        detail = "Connected, but request failed";
        return false;
    }
    char buf[4096];
    const ssize_t n = recv(fd, buf, sizeof(buf) - 1, 0);
    close(fd);
    if (n <= 0) {
        detail = "Connected, but no HTTP response";
        return false;
    }
    std::string response(buf, (size_t)n);
    if (response.rfind("HTTP/", 0) != 0) {
        detail = "Unexpected HTTP response";
        return false;
    }
    int code = 0;
    const auto space = response.find(' ');
    if (space != std::string::npos) {
        try { code = std::stoi(response.substr(space + 1)); } catch (...) { code = 0; }
    }
    ms = (int)(monoMs() - started);
    detail = "HTTP " + std::to_string(code) + " from example.com in " +
             std::to_string(ms) + " ms";
    return code >= 200 && code < 400;
}
}  // namespace

HostNetworkService::~HostNetworkService() {
    if (testThread_.joinable()) testThread_.join();
}

void HostNetworkService::init() {
    refresh();
    logLine("wired network eth0 present=" + std::string(state_.present ? "1" : "0") +
            " up=" + std::string(state_.up ? "1" : "0") +
            " ip=" + (state_.ip.empty() ? "-" : state_.ip) +
            " gateway=" + (state_.gateway.empty() ? "-" : state_.gateway) +
            " dns=" + (state_.dns.empty() ? "-" : state_.dns));
}

void HostNetworkService::refresh() {
    state_.iface = "eth0";
    state_.present = access("/sys/class/net/eth0", F_OK) == 0;
    lastRefreshMs_ = monoMs();
    if (!state_.present) {
        state_.up = false;
        state_.hasIp = false;
        state_.operstate = "absent";
        state_.ip.clear();
        state_.gateway.clear();
        state_.dns.clear();
        state_.mac.clear();
        state_.rxBytes = state_.txBytes = 0;
        return;
    }
    std::string v;
    if (readText("/sys/class/net/eth0/operstate", v)) state_.operstate = trimCopy(v);
    bool carrier = false;
    if (readText("/sys/class/net/eth0/carrier", v)) carrier = trimCopy(v) == "1";
    state_.up = state_.operstate == "up" || carrier;
    if (readText("/sys/class/net/eth0/address", v)) state_.mac = trimCopy(v);
    state_.rxBytes = readInt("/sys/class/net/eth0/statistics/rx_bytes");
    state_.txBytes = readInt("/sys/class/net/eth0/statistics/tx_bytes");

    state_.ip.clear();
    state_.hasIp = false;
    struct ifaddrs* ifs = nullptr;
    if (getifaddrs(&ifs) == 0) {
        for (auto* it = ifs; it; it = it->ifa_next) {
            if (!it->ifa_addr || it->ifa_addr->sa_family != AF_INET) continue;
            if (std::strcmp(it->ifa_name, "eth0") != 0) continue;
            char text[INET_ADDRSTRLEN] = {};
            auto* sin = reinterpret_cast<struct sockaddr_in*>(it->ifa_addr);
            if (inet_ntop(AF_INET, &sin->sin_addr, text, sizeof(text))) {
                state_.ip = text;
                state_.hasIp = true;
                break;
            }
        }
        freeifaddrs(ifs);
    }

    state_.gateway.clear();
    std::ifstream route("/proc/net/route");
    std::string line;
    std::getline(route, line);
    while (std::getline(route, line)) {
        std::istringstream in(line);
        std::string iface, dest, gw, flags;
        in >> iface >> dest >> gw >> flags;
        if (iface != "eth0" || dest != "00000000" || gw.empty()) continue;
        unsigned long raw = std::strtoul(gw.c_str(), nullptr, 16);
        struct in_addr addr {};
        addr.s_addr = (uint32_t)raw;
        char text[INET_ADDRSTRLEN] = {};
        if (inet_ntop(AF_INET, &addr, text, sizeof(text))) state_.gateway = text;
        break;
    }

    state_.dns.clear();
    std::ifstream resolv("/etc/resolv.conf");
    while (std::getline(resolv, line)) {
        std::istringstream in(line);
        std::string key, value;
        in >> key >> value;
        if (key != "nameserver" || value.empty()) continue;
        if (!state_.dns.empty()) state_.dns += ", ";
        state_.dns += value;
    }
}

void HostNetworkService::startTest() {
    if (state_.testing) return;
    if (!state_.present || !state_.hasIp) {
        state_.testing = false;
        state_.tested = true;
        state_.online = false;
        state_.testMs = 0;
        state_.testedAtMs = monoMs();
        state_.testResult = !state_.present ? "No wired interface detected"
                                           : "No IPv4 address yet (DHCP)";
        logLine("wired network test skipped: " + state_.testResult);
        return;
    }
    if (testThread_.joinable()) testThread_.join();
    {
        std::lock_guard<std::mutex> lock(testMutex_);
        test_ = ProbeResult{};
    }
    state_.testing = true;
    state_.tested = false;
    state_.online = false;
    state_.testResult.clear();
    state_.testMs = 0;
    logLine("wired network test started: example.com over HTTP");
    testThread_ = std::thread([this] {
        ProbeResult result;
        result.ok = httpProbe(result.detail, result.ms);
        result.done = true;
        std::lock_guard<std::mutex> lock(testMutex_);
        test_ = result;
    });
}

void HostNetworkService::tick(int64_t nowMs) {
    if (state_.testing) {
        bool done = false;
        ProbeResult result;
        {
            std::lock_guard<std::mutex> lock(testMutex_);
            if (test_.done) {
                result = test_;
                test_.done = false;
                done = true;
            }
        }
        if (done) {
            state_.testing = false;
            state_.tested = true;
            state_.online = result.ok;
            state_.testResult = result.detail;
            state_.testMs = result.ms;
            state_.testedAtMs = nowMs;
            logLine("wired network test " + std::string(result.ok ? "OK: " : "FAILED: ") +
                    result.detail);
            if (testThread_.joinable()) testThread_.join();
        }
    }
    if (!state_.testing && testThread_.joinable()) testThread_.join();
    if (nowMs - lastRefreshMs_ > 2000) refresh();
}
}  // namespace flowos
