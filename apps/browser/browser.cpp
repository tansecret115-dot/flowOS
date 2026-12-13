#include "apps.h"

#include <arpa/inet.h>
#include <fcntl.h>
#include <netdb.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>

#include "shell.h"
#include "ui.h"

using namespace holo;

namespace flowos {
namespace {
std::string decodeEntities(std::string s) {
    struct Ent { const char* from; const char* to; };
    Ent ents[] = {{"&amp;", "&"}, {"&lt;", "<"}, {"&gt;", ">"}, {"&quot;", "\""},
                  {"&#39;", "'"}, {"&apos;", "'"}, {"&nbsp;", " "}, {"&mdash;", "-"}};
    for (auto& e : ents) {
        size_t p;
        while ((p = s.find(e.from)) != std::string::npos) s.replace(p, strlen(e.from), e.to);
    }
    return s;
}
std::string collapse(const std::string& in) {
    std::string out;
    bool space = false;
    for (char c : in) {
        if (c == '\n') { out += '\n'; space = false; }
        else if (c == '\t' || c == '\r' || c == ' ') {
            if (!space && !out.empty()) { out += ' '; space = true; }
        } else { out += c; space = false; }
    }
    return trim(out);
}
std::string resolveHref(const std::string& base, const std::string& href) {
    if (href.empty()) return "";
    if (href[0] == '#') return "";
    if (href.rfind("flow://", 0) == 0 || href.rfind("http://", 0) == 0 ||
        href.rfind("https://", 0) == 0 || href.rfind("file://", 0) == 0) return href;
    if (href[0] == '/') {
        auto pos = base.find("://");
        if (pos == std::string::npos) return href;
        auto end = base.find('/', pos + 3);
        return base.substr(0, end == std::string::npos ? base.size() : end) + href;
    }
    auto slash = base.find_last_of('/');
    if (slash == std::string::npos) return href;
    return base.substr(0, slash + 1) + href;
}
bool httpFetch(const std::string& url, std::string& body, std::string& error, int depth = 0) {
    if (depth > 3) { error = "Too many redirects"; return false; }
    if (url.rfind("https://", 0) == 0) {
        error = "HTTPS is not supported in flowOS Browser 1.0 (no TLS stack).";
        return false;
    }
    if (url.rfind("http://", 0) != 0) { error = "Unsupported URL"; return false; }
    std::string rest = url.substr(7);
    auto slash = rest.find('/');
    std::string hostport = slash == std::string::npos ? rest : rest.substr(0, slash);
    std::string path = slash == std::string::npos ? "/" : rest.substr(slash);
    std::string host = hostport, port = "80";
    auto colon = hostport.rfind(':');
    if (colon != std::string::npos) { host = hostport.substr(0, colon); port = hostport.substr(colon + 1); }
    if (host.empty()) { error = "Empty host name"; return false; }
    struct addrinfo hints {};
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    struct addrinfo* res = nullptr;
    int rc = getaddrinfo(host.c_str(), port.c_str(), &hints, &res);
    if (rc != 0 || !res) { error = "Could not resolve " + host; return false; }
    int fd = -1;
    for (auto* ai = res; ai; ai = ai->ai_next) {
        fd = socket(ai->ai_family, ai->ai_socktype, ai->ai_protocol);
        if (fd < 0) continue;
        struct timeval tv {};
        tv.tv_sec = 4;
        setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
        setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv));
        if (connect(fd, ai->ai_addr, ai->ai_addrlen) == 0) break;
        close(fd);
        fd = -1;
    }
    freeaddrinfo(res);
    if (fd < 0) { error = "Could not connect to " + host; return false; }
    std::string req = "GET " + path + " HTTP/1.0\r\nHost: " + host +
                      "\r\nUser-Agent: flowOSBrowser/1.0 (Holo)\r\nConnection: close\r\n\r\n";
    send(fd, req.data(), req.size(), 0);
    std::string resp;
    char buf[8192];
    while (resp.size() < 512 * 1024) {
        ssize_t n = recv(fd, buf, sizeof(buf), 0);
        if (n <= 0) break;
        resp.append(buf, (size_t)n);
    }
    close(fd);
    auto hdrEnd = resp.find("\r\n\r\n");
    if (hdrEnd == std::string::npos) { error = "Malformed HTTP response"; return false; }
    std::string headers = resp.substr(0, hdrEnd);
    body = resp.substr(hdrEnd + 4);
    auto firstLine = headers.find("\r\n");
    std::string statusLine = headers.substr(0, firstLine);
    int status = 0;
    auto ssp = statusLine.find(' ');
    if (ssp != std::string::npos) {
        try { status = std::stoi(statusLine.substr(ssp + 1)); } catch (...) { status = 0; }
    }
    if (status >= 300 && status < 400) {
        std::string location;
        std::istringstream in(headers);
        std::string line;
        while (std::getline(in, line)) {
            if (line.rfind("\r", line.size()) == 0) break;
            if (!line.empty() && line.back() == '\r') line.pop_back();
            std::string lowerLine = lower(line);
            if (lowerLine.rfind("location:", 0) == 0) {
                location = trim(line.substr(9));
            }
        }
        if (!location.empty()) return httpFetch(resolveHref(url, location), body, error, depth + 1);
    }
    if (status != 0 && status != 200) { error = "HTTP error " + std::to_string(status); return false; }
    return true;
}
}  // namespace

void BrowserApp::onResume() {
    std::string req = shell().requestedUrl();
    if (!req.empty()) {
        history_.clear();
        historyPos_ = -1;
        navigate(req, true);
    }
}

bool BrowserApp::onBack() {
    if (editingAddress_) {
        editingAddress_ = false;
        addressFocus_ = false;
        shell().ui().clearFocus();
        shell().ui().hideKeyboard();
        return true;
    }
    if (historyPos_ > 0) {
        historyPos_--;
        loadPage(history_[historyPos_]);
        resetScroll_ = true;
        return true;
    }
    return false;
}

void BrowserApp::navigate(const std::string& url, bool addHistory) {
    if (url.empty()) return;
    if (addHistory) {
        history_.resize(historyPos_ + 1);
        history_.push_back(url);
        historyPos_ = (int)history_.size() - 1;
    }
    url_ = url;
    editingAddress_ = false;
    addressFocus_ = false;
    shell().ui().clearFocus();
    shell().ui().hideKeyboard();
    loadPage(url);
    resetScroll_ = true;
}

void BrowserApp::loadPage(const std::string& url) {
    error_.clear();
    blocks_.clear();
    title_ = "Browser";
    address_ = url;
    std::string html;
    if (url.rfind("flow://", 0) == 0) {
        std::string page = url.substr(7);
        if (page.empty()) page = "start";
        std::string path = shell().assetPath("pages/" + page + ".html");
        std::ifstream f(path, std::ios::binary);
        if (!f) { error_ = "Local page not found: " + page; return; }
        std::ostringstream ss;
        ss << f.rdbuf();
        html = ss.str();
    } else if (url.rfind("file://", 0) == 0) {
        std::string path = url.substr(7);
        if (path.rfind("/data", 0) != 0 && path.rfind("/usr/share/flowos", 0) != 0) {
            error_ = "File access outside the shared pages is blocked.";
            return;
        }
        std::ifstream f(path, std::ios::binary);
        if (!f) { error_ = "File not found: " + path; return; }
        std::ostringstream ss;
        ss << f.rdbuf();
        html = ss.str();
    } else if (url.rfind("http://", 0) == 0 || url.rfind("https://", 0) == 0) {
        std::string body;
        if (!httpFetch(url, body, error_)) return;
        html = body;
    } else {
        // Treat bare input as a local flowOS page.
        std::string page = url;
        std::string path = shell().assetPath("pages/" + page + ".html");
        std::ifstream f(path, std::ios::binary);
        if (f) {
            std::ostringstream ss;
            ss << f.rdbuf();
            html = ss.str();
        } else {
            error_ = "Unknown address. Try flow://start or an http:// URL.";
            return;
        }
    }
    parseHtml(html, url);
}

void BrowserApp::parseHtml(const std::string& html, const std::string& baseUrl) {
    auto titleStart = lower(html).find("<title>");
    if (titleStart != std::string::npos) {
        auto titleEnd = lower(html).find("</title>", titleStart);
        if (titleEnd != std::string::npos)
            title_ = decodeEntities(html.substr(titleStart + 7, titleEnd - titleStart - 7));
    }
    if (title_.empty()) title_ = baseUrl;
    Block::Type type = Block::Type::Body;
    bool bold = false, skip = false;
    std::string href;
    std::string text;
    auto flush = [&]() {
        std::string t = collapse(decodeEntities(text));
        text.clear();
        if (t.empty()) return;
        Block b;
        b.type = type;
        b.text = t;
        b.href = href;
        b.bold = bold;
        blocks_.push_back(b);
        if (blocks_.size() > 400) blocks_.resize(400);
    };
    size_t i = 0;
    while (i < html.size()) {
        if (html[i] != '<') { text += html[i++]; continue; }
        size_t end = html.find('>', i);
        if (end == std::string::npos) break;
        std::string tag = trim(html.substr(i + 1, end - i - 1));
        i = end + 1;
        if (tag.rfind("!--", 0) == 0) {
            auto cend = html.find("-->", i);
            i = cend == std::string::npos ? html.size() : cend + 3;
            continue;
        }
        std::string lt = lower(tag);
        bool closing = !lt.empty() && lt[0] == '/';
        std::string name = closing ? trim(lt.substr(1)) : lt;
        auto sp = name.find(' ');
        if (sp != std::string::npos) name = name.substr(0, sp);
        if (name == "script" || name == "style" || name == "head") {
            if (!closing) {
                auto close = html.find("</" + name, i);
                i = close == std::string::npos ? html.size() : html.find('>', close) + 1;
            }
            continue;
        }
        (void)skip;
        if (name == "br") { text += '\n'; continue; }
        if (name == "hr") { flush(); Block b; b.type = Block::Type::Divider; blocks_.push_back(b); continue; }
        if (name == "title") { continue; }
        if (closing) {
            flush();
            if (name == "a") href.clear();
            if (name == "b" || name == "strong") bold = false;
            if (name == "h1" || name == "h2" || name == "p" || name == "li") type = Block::Type::Body;
            continue;
        }
        flush();
        if (name == "h1") type = Block::Type::Heading1;
        else if (name == "h2" || name == "h3") type = Block::Type::Heading2;
        else if (name == "p") type = Block::Type::Body;
        else if (name == "li") type = Block::Type::ListItem;
        else if (name == "a") {
            type = Block::Type::Body;
            auto hp = lt.find("href=");
            if (hp != std::string::npos) {
                size_t q = hp + 5;
                char quote = q < tag.size() ? tag[q] : '"';
                if (quote == '"' || quote == '\'') {
                    size_t qe = tag.find(quote, q + 1);
                    if (qe != std::string::npos) href = tag.substr(q + 1, qe - q - 1);
                } else {
                    size_t qe = tag.find_first_of(" \t>", q);
                    href = tag.substr(q, qe == std::string::npos ? std::string::npos : qe - q);
                }
            }
        } else if (name == "b" || name == "strong") bold = true;
    }
    flush();
}

void BrowserApp::draw(UI& ui) {
    Canvas& c = ui.c;
    if (blocks_.empty() && error_.empty()) navigate("flow://start", true);
    c.clear(ui.theme.window);
    std::vector<ActionItem> actions;
    actions.push_back({Icon::Refresh, "Reload", [this] {
        loadPage(url_);
        resetScroll_ = true;
    }, true});
    actions.push_back({Icon::Overflow, "More", [this, &ui] {
        ui.showMenu(420, 150, {
            {Icon::Home, "Home page", [this] { navigate("flow://start", true); }, false, false},
            {Icon::Back, "Back", [this] {
                if (historyPos_ > 0) { historyPos_--; loadPage(history_[historyPos_]); resetScroll_ = true; }
            }, false, false},
            {Icon::Forward, "Forward", [this] {
                if (historyPos_ + 1 < (int)history_.size()) { historyPos_++; loadPage(history_[historyPos_]); resetScroll_ = true; }
            }, false, false},
            {Icon::Info, "About Browser", [this] { navigate("flow://about", true); }, false, false}
        });
    }, true});
    ui.actionBar(Rect(0, 48, 720, 96), title_, true, actions, [this] {
        if (historyPos_ > 0) {
            historyPos_--;
            loadPage(history_[historyPos_]);
            resetScroll_ = true;
        } else {
            shell().goHome();
        }
    });
    // URL bar.
    Rect urlbar(0, 144, 720, 82);
    c.gradientV(urlbar, Color::hex(0x161616), Color::hex(0x0e0e0e));
    c.fillRect(Rect(0, 225, 720, 1), Color(255, 255, 255, 25));
    drawIcon(c, Icon::Globe, Rect(22, 166, 38, 38), ui.theme.accent, 2.f);
    Rect field(74, 156, 560, 56);
    if (editingAddress_) {
        if (addressFocus_) {
            ui.focusText(UI::id("browser.address"), &address_, InputType::Text, field, true);
            addressFocus_ = false;
        }
        if (ui.textField(UI::id("browser.address"), field, address_, "Address",
                         InputType::Text)) {
            std::string a = trim(address_);
            if (!a.empty() && a.find("://") == std::string::npos) {
                if (a.find('.') != std::string::npos) a = "http://" + a;
                else a = "flow://" + a;
            }
            if (!a.empty()) navigate(a, true);
        }
    } else {
        ui.font(24)->draw(c, ui.font(24)->ellipsize(url_, 548), 74, 198,
                          Color(235, 238, 240));
        if (ui.tap(UI::id("browser.urlbar"), Rect(20, 152, 640, 68))) {
            editingAddress_ = true;
            addressFocus_ = true;
            address_ = url_;
        }
    }
    Rect go(646, 160, 52, 52);
    drawIcon(c, Icon::Forward, go.inset(10), ui.theme.accent, 2.2f);
    if (ui.tap(UI::id("browser.go"), go) && editingAddress_) {
        std::string a = trim(address_);
        if (!a.empty() && a.find("://") == std::string::npos) {
            if (a.find('.') != std::string::npos) a = "http://" + a;
            else a = "flow://" + a;
        }
        if (!a.empty()) navigate(a, true);
    }
    float top = 238;
    Rect viewport(0, top, 720, 1184 - top);
    if (!error_.empty()) {
        drawIcon(c, Icon::Warning, Rect(320, 320, 80, 80), Color::hex(0xffb74d), 2.4f);
        ui.font(30)->drawCenter(c, "This page could not be loaded", Rect(0, 430, 720, 40),
                                ui.theme.textPrimary);
        ui.drawWrapped(ui.font(22), error_, 60, 500, 600, ui.theme.textSecondary, 32);
        ui.font(19)->drawCenter(c, "Only simple HTTP and local flow:// pages are supported.",
                                Rect(0, 740, 720, 30), Color(255, 255, 255, 90));
        return;
    }
    Font* h1 = ui.medium(42);
    Font* h2 = ui.medium(31);
    Font* body = ui.font(25);
    Font* link = ui.font(25);
    float contentH = 20;
    for (auto& b : blocks_) {
        switch (b.type) {
            case Block::Type::Heading1: contentH += 72 + ui.wrappedHeight(h1, b.text, 656, 50); break;
            case Block::Type::Heading2: contentH += 58 + ui.wrappedHeight(h2, b.text, 656, 40); break;
            case Block::Type::ListItem: contentH += 18 + ui.wrappedHeight(body, b.text, 610, 35); break;
            case Block::Type::Divider: contentH += 42; break;
            default: contentH += 22 + ui.wrappedHeight(body, b.text, 656, 35); break;
        }
    }
    contentH += 40;
    int scrollId = UI::id("browser.page");
    if (resetScroll_) {
        ui.setScrollOffset(scrollId, 0);
        resetScroll_ = false;
    }
    float sy = ui.beginScroll(scrollId, viewport, std::max(viewport.h, contentH), 0);
    std::string pending;
    int bi = 0;
    for (auto& b : blocks_) {
        float x = 36;
        float width = 648;
        if (b.type == Block::Type::Divider) {
            c.fillRect(Rect(36, sy + 20, 648, 1), Color(255, 255, 255, 40));
            sy += 42;
        } else if (b.type == Block::Type::Heading1) {
            sy += 22;
            ui.drawWrapped(h1, b.text, x, sy, width, ui.theme.textPrimary, 50);
            sy += ui.wrappedHeight(h1, b.text, width, 50) + 24;
            c.fillRect(Rect(x, sy, 80, 3), ui.theme.accent.withAlpha(160));
            sy += 26;
        } else if (b.type == Block::Type::Heading2) {
            sy += 14;
            ui.drawWrapped(h2, b.text, x, sy, width, ui.theme.textPrimary, 40);
            sy += ui.wrappedHeight(h2, b.text, width, 40) + 22;
        } else if (b.type == Block::Type::ListItem) {
            c.fillCircle(44, sy + 19, 5, ui.theme.accent);
            ui.drawWrapped(body, b.text, 64, sy, 620, ui.theme.textPrimary, 35);
            sy += ui.wrappedHeight(body, b.text, 620, 35) + 18;
        } else {
            if (!b.href.empty()) {
                bool down = ui.pointer.down && Rect(x, sy, width, ui.wrappedHeight(link, b.text, width, 35)).contains(ui.pointer.x, ui.pointer.y);
                ui.drawWrapped(link, b.text, x, sy, width,
                               down ? ui.theme.accent : ui.theme.accentDark, 35);
                float h = ui.wrappedHeight(link, b.text, width, 35);
                c.fillRect(Rect(x, sy + h - 4, std::min(width, link->measure(b.text)), 1),
                           ui.theme.accent.withAlpha(130));
                if (ui.tap(UI::id("browser.link.") + bi * 131, Rect(x, sy, width, h)))
                    pending = resolveHref(url_, b.href);
                sy += h + 22;
            } else {
                ui.drawWrapped(body, b.text, x, sy, width,
                               b.bold ? ui.theme.textPrimary : Color(230, 233, 235), 35);
                sy += ui.wrappedHeight(body, b.text, width, 35) + 22;
            }
        }
        bi++;
    }
    ui.endScroll();
    if (!pending.empty()) navigate(pending, true);
}

}  // namespace flowos
