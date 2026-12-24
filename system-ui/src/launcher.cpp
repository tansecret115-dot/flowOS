#include "launcher.h"

#include <algorithm>
#include <cmath>
#include <cctype>
#include <cstdio>

#include "app.h"
#include "shell.h"
#include "holo/icons.h"

using namespace holo;

namespace flowos {
namespace {
constexpr float kSearchY = 72;
constexpr float kHomeGridY1 = 322;
constexpr float kHomeGridY2 = 492;
constexpr float kIndicatorY = 956;
constexpr float kDockY = 1006;
constexpr float kDockIcon = 104;
constexpr float kDockCenters[5] = {90, 225, 360, 495, 630};
const char* kDockApps[5] = {"phone", "messaging", nullptr, "contacts", "browser"};
const char* kHomeApps[] = {"clock", "calculator", "gallery", "music", "files", "settings", "apk"};

std::vector<AppMeta> sortedCatalog() {
    auto cat = appCatalog();
    std::sort(cat.begin(), cat.end(), [](const AppMeta& a, const AppMeta& b) {
        return lower(a.title) < lower(b.title);
    });
    return cat;
}

void label(Canvas& c, Font* f, const std::string& text, const Rect& r, Color col) {
    f->drawCenter(c, text, r.offset(0, 1.5f), Color(0, 0, 0, 190));
    f->drawCenter(c, text, r, col);
}
}  // namespace

Launcher::Launcher(Shell& shell) : shell_(shell), fonts_(shell.fontManager()) {
    openedAt_ = 0;
}

holo::Color Launcher::themeAccent() const { return shell_.holoTheme().accent; }

void Launcher::reset() {
    drawerOpen_ = false;
    drawerTarget_ = 0.f;
    drawerProgress_ = 0.f;
    searchOpen_ = false;
    searchText_.clear();
    pageDragging_ = false;
    pageF_ = (float)page_;
    longPressMenuHandled_ = false;
    UI& ui = shell_.ui();
    ui.clearFocus();
}

void Launcher::goHomePage() {
    page_ = 0;
    pageF_ = 0;
    drawerOpen_ = false;
    drawerTarget_ = 0;
    drawerProgress_ = 0;
    searchOpen_ = false;
    UI& ui = shell_.ui();
    ui.clearFocus();
    ui.hideKeyboard();
}

void Launcher::setPage(int page) {
    page_ = std::clamp(page, 0, 1);
    pageF_ = (float)page_;
    drawerOpen_ = false;
    drawerTarget_ = 0;
    drawerProgress_ = 0;
}

void Launcher::openDrawer(bool open) {
    drawerOpen_ = open;
    drawerTarget_ = open ? 1.f : 0.f;
    if (open) {
        searchOpen_ = false;
        UI& ui = shell_.ui();
        ui.clearFocus();
        ui.hideKeyboard();
    }
}

void Launcher::openSearch() {
    searchOpen_ = true;
    searchText_.clear();
    searchFocusRequest_ = true;
    drawerOpen_ = false;
    drawerTarget_ = 0;
    drawerProgress_ = 0;
    openedAt_ = shell_.nowMs();
    longPressMenuHandled_ = false;
}

void Launcher::closeSearch() {
    searchOpen_ = false;
    UI& ui = shell_.ui();
    ui.clearFocus();
    ui.hideKeyboard();
}

bool Launcher::onBack() {
    if (searchOpen_) { closeSearch(); return true; }
    if (drawerOpen_ || drawerProgress_ > 0.05f) { openDrawer(false); return true; }
    if (page_ != 0) { setPage(0); return true; }
    return false;
}

void Launcher::draw(UI& ui) {
    float dt = (float)std::max<int64_t>(1, ui.frameTimeMs);
    if (!pageDragging_) {
        pageF_ += ((float)page_ - pageF_) * std::min(1.f, dt / 125.f);
        if (std::abs(pageF_ - page_) < 0.002f) pageF_ = (float)page_;
    }
    if (!searchOpen_ && drawerProgress_ < 0.05f && ui.appInputEnabled) {
        if (ui.pointer.pressed && ui.pointer.y > 48 && ui.pointer.y < 940) {
            dragStartPage_ = pageF_;
            pressStartedOnIcon_ = false;
        }
        if (ui.pointer.down && !pageDragging_ &&
            std::abs(ui.pointer.x - ui.pointer.downX) > 14 &&
            std::abs(ui.pointer.x - ui.pointer.downX) > std::abs(ui.pointer.y - ui.pointer.downY)) {
            pageDragging_ = true;
        }
        if (pageDragging_ && ui.pointer.down) {
            float raw = dragStartPage_ - (ui.pointer.x - ui.pointer.downX) / 720.f;
            if (raw < 0) raw *= 0.35f;
            else if (raw > 1) raw = 1 + (raw - 1) * 0.35f;
            pageF_ = std::clamp(raw, -0.15f, 1.15f);
        }
    }
    bool dragEnded = false;
    if (pageDragging_ && ui.pointer.released) {
        float target = pageF_ < 0.5f ? 0.f : 1.f;
        page_ = (int)target;
        pageF_ = std::clamp(pageF_, 0.f, 1.f);
        dragEnded = true;
    }
    interactive_ = !pageDragging_ && !drawerOpen_ && drawerProgress_ < 0.02f && !searchOpen_;
    if (drawerOpen_) drawerTarget_ = 1.f;
    if (!drawerOpen_) drawerTarget_ = 0.f;
    drawerProgress_ += (drawerTarget_ - drawerProgress_) * std::min(1.f, dt / 105.f);
    if (std::abs(drawerProgress_ - drawerTarget_) < 0.003f) drawerProgress_ = drawerTarget_;

    if (searchOpen_) {
        drawSearch(ui);
        return;
    }

    float off0 = -pageF_ * 720.f;
    float off1 = (1.f - pageF_) * 720.f;
    ui.c.pushClip(Rect(0, 48, 720, 900));
    if (off0 > -719.f && off0 < 719.f) drawHomePage(ui, 0, off0);
    if (off1 > -719.f && off1 < 719.f) drawWidgetPage(ui, 1, off1);
    ui.c.popClip();

    // Fade home content into the dock area.
    ui.c.gradientV(Rect(0, 880, 720, 304), Color(0, 0, 0, 0), Color(0, 0, 0, 155));
    // Page indicators.
    for (int i = 0; i < 2; i++) {
        bool active = (pageF_ < 0.5f ? 0 : 1) == i;
        Color col = active ? Color(238, 242, 244) : Color(255, 255, 255, 110);
        ui.c.fillCircle(360 + (i == 0 ? -10 : 10), kIndicatorY, active ? 4.5f : 3.5f, col);
    }
    drawDock(ui);
    if (drawerProgress_ > 0.001f) drawDrawer(ui);
    if (dragEnded) pageDragging_ = false;
}

void Launcher::drawDock(UI& ui) {
    float baseY = kDockY;
    bool canTap = interactive_ && drawerProgress_ < 0.05f;
    for (int i = 0; i < 5; i++) {
        float cx = kDockCenters[i];
        Rect hit(cx - 52, baseY - 12, 104, 118);
        bool down = canTap && ui.pointer.down && hit.contains(ui.pointer.x, ui.pointer.y);
        if (down) ui.c.fillCircle(cx, baseY + kDockIcon / 2, 52, Color(255, 255, 255, 20));
        if (i == 2) {
            // All-apps handle: the classic ring of dots.
            Color dot = drawerOpen_ ? themeAccent() : Color(242, 246, 248);
            if (down) dot = themeAccent();
            for (int yy = 0; yy < 3; yy++)
                for (int xx = 0; xx < 3; xx++)
                    ui.c.fillCircle(cx - 14 + xx * 14, baseY + 30 + yy * 14, 3.6f, dot);
            if (canTap && ui.tap(UI::id("launcher.allapps"), hit)) {
                openDrawer(!drawerOpen_);
            }
            continue;
        }
        const char* id = kDockApps[i];
        Rect icon(cx - kDockIcon / 2, baseY, kDockIcon, kDockIcon);
        drawAppIcon(ui.c, id, icon);
        if (canTap && ui.tap(UI::id("launcher.dock.") + i * 73, hit)) {
            shell_.launchApp(id);
        }
    }
    // Label-free dock, like the Galaxy Nexus launcher.
    (void)baseY;
}

void Launcher::drawHomePage(UI& ui, int pageIndex, float ox) {
    (void)pageIndex;
    bool interactive = interactive_ && std::abs(ox) < 0.5f;
    auto& sys = shell_.system();
    // ICS search widget (semi-transparent dark bar with search + voice icons).
    Rect search(32 + ox, kSearchY, 656, 80);
    ui.c.fillRoundRect(search, 4, Color(0, 0, 0, 110));
    ui.c.strokeRoundRect(search, 4, Color(255, 255, 255, 34), 1);
    ui.c.fillRect(Rect(search.x + 2, search.y + 2, search.w - 4, 1), Color(255, 255, 255, 18));
    if (!drawImageAssetTinted(ui.c, "action/qsb_search",
                              Rect(search.x + 20, search.y + 22, 36, 36),
                              Color(255, 255, 255, 225)))
        drawIcon(ui.c, Icon::Search, Rect(search.x + 20, search.y + 23, 34, 34),
                 Color(235, 240, 242, 220), 2.2f);
    fonts_.regular(26)->draw(ui.c, "Search flowOS", search.x + 68, search.y + 51,
                             Color(255, 255, 255, 120));
    if (!drawImageAssetTinted(ui.c, "action/qsb_voice",
                              Rect(search.right() - 59, search.y + 22, 25, 36),
                              Color(255, 255, 255, 205)))
        drawIcon(ui.c, Icon::Mic, Rect(search.right() - 58, search.y + 22, 36, 36),
                 Color(235, 240, 242, 190), 2.0f);
    if (interactive && ui.tap(UI::id("launcher.searchbar"), search)) {
        openSearch();
    }

    // Clock widget (ICS Roboto Light, large thin digits).
    float y = 160;
    std::string clock = ui.clockText(false);
    fonts_.light(84)->draw(ui.c, clock, 34 + ox, y + 82, Color::hex(0xf5f8f9));
    fonts_.regular(24)->draw(ui.c, ui.dateText(), 38 + ox, y + 122, Color(230, 236, 238, 185));
    ui.c.fillRect(Rect(38 + ox, y + 138, 64, 2), themeAccent().withAlpha(180));

    // App icons: 48dp (96px) Holo launcher grid with 13sp labels.
    int n = (int)(sizeof(kHomeApps) / sizeof(kHomeApps[0]));
    for (int i = 0; i < n; i++) {
        int row = i / 4, col = i % 4;
        float cx = 90 + col * 180 + ox;
        float iconTop = (row == 0 ? kHomeGridY1 : kHomeGridY2);
        Rect cell(cx - 86, iconTop - 10, 172, 150);
        bool down = interactive && ui.pointer.down && cell.contains(ui.pointer.x, ui.pointer.y);
        if (down) ui.c.fillCircle(cx, iconTop + 48, 56, Color(255, 255, 255, 17));
        drawAppIcon(ui.c, kHomeApps[i], Rect(cx - 48, iconTop, 96, 96));
        label(ui.c, fonts_.regular(24), appTitleFor(kHomeApps[i]),
              Rect(cx - 86, iconTop + 101, 172, 32), Color(242, 245, 246, 235));
        if (interactive && ui.tap(UI::id("launcher.homeapp.") + i * 57, cell)) {
            shell_.launchApp(kHomeApps[i]);
        }
    }

    // Carrier / simulation widget.
    Rect carrier(32 + ox, 666, 656, 142);
    ui.c.fillRoundRect(carrier, 4, Color(0, 0, 0, 100));
    ui.c.strokeRoundRect(carrier, 4, Color(255, 255, 255, 22), 1);
    const auto& net = sys.network.state();
    float sx = carrier.x + 30, sy = carrier.y + 76;
    for (int i = 0; i < 4; i++) {
        int h = 8 + i * 6;
        Color c = i < net.signalBars && !net.airplane ? themeAccent() : Color(255, 255, 255, 55);
        ui.c.fillRect(Rect(sx + i * 10, sy - h, 6, h), c);
        (void)c;
    }
    fonts_.medium(28)->draw(ui.c, net.airplane ? "Airplane mode" : net.operatorName,
                            carrier.x + 96, carrier.y + 60, Color::hex(0xf0f3f4));
    std::string sub = net.airplane ? "Radio disabled" :
        (net.registered ? "LTE · Simulated cellular network" : "No service · simulated");
    fonts_.regular(22)->draw(ui.c, sub, carrier.x + 96, carrier.y + 94, Color(215, 224, 228, 155));
    fonts_.regular(17)->drawRightCenter(ui.c, "SIMULATED", carrier.right() - 24,
                                        Rect(carrier.x, carrier.y + 18, carrier.w, 26), themeAccent());
    drawIcon(ui.c, Icon::ChevronRight, Rect(carrier.right() - 48, carrier.cy() - 12, 26, 26),
             Color(255, 255, 255, 110), 2);
    if (interactive && ui.tap(UI::id("launcher.carrier"), carrier)) {
        shell_.openSettings("mobile");
    }
}

void Launcher::drawWidgetPage(UI& ui, int pageIndex, float ox) {
    (void)pageIndex;
    auto& sys = shell_.system();
    fonts_.light(58)->draw(ui.c, ui.clockText(false), 34 + ox, 232, Color::hex(0xf5f8f9));
    fonts_.regular(22)->draw(ui.c, ui.dateText(), 38 + ox, 270, Color(230, 236, 238, 180));
    ui.c.fillRect(Rect(38 + ox, 288, 64, 2), themeAccent().withAlpha(180));

    // People widget.
    Rect card(32 + ox, 324, 656, 338);
    ui.c.fillRoundRect(card, 4, Color(0, 0, 0, 115));
    ui.c.strokeRoundRect(card, 4, Color(255, 255, 255, 22), 1);
    fonts_.bold(22)->draw(ui.c, "PEOPLE", card.x + 24, card.y + 40, themeAccent(), 1.4f);
    fonts_.regular(18)->drawRightCenter(ui.c, "SIMULATED CONTACTS", card.right() - 24,
                                       Rect(card.x, card.y + 18, card.w, 28), Color(255, 255, 255, 120));
    auto cs = sys.contacts.sorted();
    int shown = 0;
    bool interactive = interactive_ && std::abs(ox) < 0.5f;
    for (int i = 0; i < (int)cs.size() && shown < 3; i++, shown++) {
        const Contact* c = cs[i];
        float ry = card.y + 58 + shown * 88;
        ui.c.fillRect(Rect(card.x + 24, ry + 86, card.w - 48, 1), Color(255, 255, 255, 14));
        ui.c.fillCircle(card.x + 52, ry + 40, 28, palette::avatarColor(c->colorIndex));
        char ini[4];
        ini[0] = (char)toupper((unsigned char)c->name.empty() ? '?' : c->name[0]);
        ini[1] = 0;
        fonts_.medium(26)->drawCenter(ui.c, ini, Rect(card.x + 24, ry + 16, 56, 56), Color(255, 255, 255));
        fonts_.regular(28)->draw(ui.c, c->name, card.x + 94, ry + 38, Color::hex(0xf2f4f5));
        fonts_.regular(22)->draw(ui.c, prettyNumber(c->number), card.x + 94, ry + 68,
                                 Color(230, 236, 238, 130));
        Rect callBtn(card.right() - 116, ry + 15, 44, 50);
        Rect msgBtn(card.right() - 60, ry + 15, 44, 50);
        drawIcon(ui.c, Icon::Phone, callBtn.inset(7), Color(220, 236, 240, 220), 2);
        drawIcon(ui.c, Icon::Message, msgBtn.inset(7), Color(220, 236, 240, 220), 2);
        if (interactive) {
            if (ui.tap(UI::id("launcher.people.call.") + i * 37, callBtn)) {
                shell_.callNumber(c->number);
            } else if (ui.tap(UI::id("launcher.people.msg.") + i * 41, msgBtn)) {
                shell_.composeTo(c->number);
            } else if (ui.tap(UI::id("launcher.people.row.") + i * 43,
                              Rect(card.x + 20, ry + 8, 380, 76))) {
                shell_.openContact(c->id);
            }
        }
    }

    // Music 4x1 widget in the AOSP Holo media layout: album art on the left,
    // track text, and previous/play/next transport controls on the right.
    Rect music(32 + ox, 694, 656, 172);
    ui.c.fillRoundRect(music, 4, Color(0, 0, 0, 120));
    ui.c.strokeRoundRect(music, 4, Color(255, 255, 255, 24), 1);
    Rect art(music.x + 20, music.y + 20, 132, 132);
    ui.c.gradientV(art, Color::hex(0x3c4b52), Color::hex(0x12181c));
    drawIcon(ui.c, Icon::Music, art.inset(32), Color(244, 166, 35, 230), 3.2f);
    fonts_.regular(28)->draw(ui.c, "No song playing", music.x + 176, music.y + 70,
                             Color(243, 243, 243, 235));
    fonts_.regular(22)->draw(ui.c, "flowOS Music · tap to open player", music.x + 176, music.y + 104,
                             Color(190, 190, 190, 210));
    fonts_.medium(18)->draw(ui.c, "MUSIC", music.x + 176, music.y + 42, themeAccent(), 1.4f);
    struct WBtn { float x; const char* asset; Icon fallback; Color col; };
    WBtn wbtns[] = {
        {music.right() - 148, "media_previous", Icon::Prev, Color(243, 243, 243, 150)},
        {music.right() - 88, "media_play", Icon::Play, Color(243, 243, 243, 235)},
        {music.right() - 28, "media_next", Icon::Next, Color(243, 243, 243, 150)},
    };
    for (auto& b : wbtns) {
        Rect br(b.x - 24, music.cy() - 24, 48, 48);
        if (!drawImageAssetTinted(ui.c, std::string("action/") + b.asset, br, b.col, true))
            drawIcon(ui.c, b.fallback, br.inset(8), b.col, 2.2f);
    }
    if (interactive && ui.tap(UI::id("launcher.musicwidget"), music)) {
        shell_.launchApp("music");
    }
}

void Launcher::drawDrawer(UI& ui) {
    float p = std::clamp(drawerProgress_, 0.f, 1.f);
    int alpha = (int)(255 * p);
    ui.c.fillRect(Rect(0, 48, 720, 1136), Color(5, 6, 7, (uint8_t)alpha));
    if (p < 0.5f) return;
    bool canTap = p > 0.92f;
    float slide = (1.f - p) * 40.f;
    // Header tabs.
    Rect tabRow(0, 48, 720, 76);
    ui.c.fillRect(tabRow, Color(0, 0, 0, (uint8_t)(210 * p)));
    ui.c.fillRect(Rect(0, 122, 720, 1), Color(255, 255, 255, 26));
    const char* tabs[2] = {"APPS", "WIDGETS"};
    for (int i = 0; i < 2; i++) {
        bool sel = drawerTab_ == i;
        Rect r(0 + i * 320, 48, 320, 76);
        fonts_.bold(24)->drawCenter(ui.c, tabs[i], r,
                                    sel ? Color::hex(0xffffff) : Color::hex(0x808080));
        if (sel) ui.c.fillRect(Rect(r.cx() - 106, 120, 212, 3), themeAccent());
        if (canTap && ui.tap(UI::id("launcher.drawertab.") + i, r)) drawerTab_ = i;
    }
    Rect searchBtn(628, 56, 52, 52);
    if (!drawImageAssetTinted(ui.c, "action/qsb_search", searchBtn.inset(9),
                              Color(255, 255, 255, 215)))
        drawIcon(ui.c, Icon::Search, searchBtn.inset(8), Color(235, 240, 242, 210), 2.2f);
    if (canTap && ui.tap(UI::id("launcher.drawersearch"), searchBtn)) {
        openSearch();
        return;
    }
    ui.c.pushClip(Rect(0, 126, 720, 1058));
    if (drawerTab_ == 0) {
        auto cat = sortedCatalog();
        for (int i = 0; i < (int)cat.size(); i++) {
            int row = i / 4, col = i % 4;
            float cx = 90 + col * 180;
            float top = 152 + slide + row * 172;
            Rect cell(cx - 86, top - 10, 172, 150);
            bool down = canTap && ui.pointer.down && cell.contains(ui.pointer.x, ui.pointer.y);
            if (down) ui.c.fillCircle(cx, top + 48, 56, Color(255, 255, 255, 17));
            drawAppIcon(ui.c, cat[i].id, Rect(cx - 48, top, 96, 96));
            label(ui.c, fonts_.regular(24), fonts_.regular(24)->ellipsize(cat[i].title, 164),
                  Rect(cx - 86, top + 101, 172, 30), Color(238, 242, 244, 235));
            if (canTap && ui.tap(UI::id("launcher.drawerapp.") + i * 59, cell)) {
                const std::string id = cat[i].id;
                drawerProgress_ = 0;
                drawerOpen_ = false;
                ui.c.popClip();
                shell_.launchApp(id);
                return;
            }
        }
        fonts_.regular(17)->drawCenter(ui.c, std::to_string(cat.size()) + " applications",
                                      Rect(0, 950, 720, 26), Color(255, 255, 255, 70));
    } else {
        fonts_.regular(18)->draw(ui.c, "Widgets on your home screen", 32, 162,
                                 Color(255, 255, 255, 120));
        struct WCard { const char* title; const char* sub; int page; };
        WCard cards[] = {{"Clock", "Time and date · page 0 and 1", 0},
                         {"People", "Simulated contacts · page 1", 1},
                         {"Carrier status", "Simulated LTE · page 0", 0}};
        for (int i = 0; i < 3; i++) {
            Rect card(32, 200 + i * 226 + slide, 656, 198);
            ui.c.fillRoundRect(card, 4, Color(255, 255, 255, 10));
            ui.c.strokeRoundRect(card, 4, Color(255, 255, 255, 28), 1);
            fonts_.medium(24)->draw(ui.c, cards[i].title, card.x + 24, card.y + 46, themeAccent());
            fonts_.regular(19)->draw(ui.c, cards[i].sub, card.x + 24, card.y + 78,
                                     Color(255, 255, 255, 120));
            if (i == 0) {
                fonts_.light(44)->draw(ui.c, ui.clockText(false), card.x + 24, card.y + 160,
                                       Color(245, 248, 249));
            } else if (i == 1) {
                auto cs = shell_.system().contacts.sorted();
                for (int k = 0; k < 4 && k < (int)cs.size(); k++) {
                    const Contact* c = cs[k];
                    ui.c.fillCircle(card.x + 60 + k * 66, card.y + 122, 25,
                                    palette::avatarColor(c->colorIndex));
                    char ini[4] = { (char)toupper((unsigned char)c->name[0]), 0, 0, 0 };
                    fonts_.medium(21)->drawCenter(ui.c, ini, Rect(card.x + 35 + k * 66, card.y + 100, 50, 44),
                                                  Color(255, 255, 255));
                }
            } else {
                const auto& net = shell_.system().network.state();
                fonts_.regular(23)->draw(ui.c, net.operatorName, card.x + 24, card.y + 130,
                                         Color(240, 244, 245));
                fonts_.regular(17)->draw(ui.c, "SIMULATED NETWORK", card.x + 24, card.y + 158,
                                         themeAccent());
            }
            if (canTap && ui.tap(UI::id("launcher.widgetcard.") + i * 61, card)) {
                page_ = cards[i].page;
                pageF_ = (float)page_;
                drawerOpen_ = false;
                drawerTarget_ = 0;
                drawerProgress_ = 0;
            }
        }
    }
    ui.c.popClip();
    fonts_.regular(16)->drawCenter(ui.c, "flowOS · Holo launcher", Rect(0, 1140, 720, 24),
                                  Color(255, 255, 255, 60));
}

void Launcher::drawSearchWidget(UI& ui, float x, float y, float w) {
    Rect r(x, y, w, 72);
    ui.c.fillRoundRect(r, 4, Color(0, 0, 0, 110));
    ui.c.strokeRoundRect(r, 4, Color(255, 255, 255, 28), 1);
    drawIcon(ui.c, Icon::Search, Rect(x + 18, y + 20, 32, 32), Color(255, 255, 255, 140), 2);
    fonts_.regular(24)->draw(ui.c, "Search flowOS", x + 64, y + 46, Color(255, 255, 255, 120));
}

void Launcher::drawSearch(UI& ui) {
    ui.c.fillRect(Rect(0, 48, 720, 1136), Color::hex(0x0c0d0e));
    Rect top(0, 48, 720, 108);
    ui.c.gradientV(top, Color::hex(0x1e1e1e), Color::hex(0x141414));
    ui.c.fillRect(Rect(0, 155, 720, 1), themeAccent().withAlpha(120));
    Rect back(18, 76, 52, 52);
    drawIcon(ui.c, Icon::Back, back.inset(10), Color(232, 238, 240, 230), 2.4f);
    if (ui.tap(UI::id("launcher.search.back"), back)) { closeSearch(); return; }
    Rect field(88, 76, 528, 54);
    if (searchFocusRequest_) {
        ui.focusText(UI::id("launcher.search.input"), &searchText_, InputType::Search, field, true);
        searchFocusRequest_ = false;
    }
    ui.textField(UI::id("launcher.search.input"), field, searchText_, "Search flowOS", InputType::Search);
    fonts_.medium(21)->drawRightCenter(ui.c, "Cancel", 696,
                                      Rect(0, 76, 720, 54), Color(220, 227, 230, 200));
    if (ui.tap(UI::id("launcher.search.cancel"), Rect(612, 70, 100, 64))) { closeSearch(); return; }
    drawIcon(ui.c, Icon::Search, Rect(640, 88, 28, 28), Color(255, 255, 255, 100), 2);

    auto& sys = shell_.system();
    std::string q = lower(trim(searchText_));
    auto cat = sortedCatalog();
    auto contacts = sys.contacts.search(searchText_);
    std::vector<SmsThread*> threads = sys.messaging.threadsSorted();
    auto matchesThread = [&](SmsThread* t) {
        if (q.empty()) return true;
        if (lower(sys.contacts.displayName(t->number)).find(q) != std::string::npos) return true;
        for (auto& m : t->messages) if (lower(m.body).find(q) != std::string::npos) return true;
        return false;
    };
    std::vector<const AppMeta*> apps;
    for (auto& a : cat) if (q.empty() || lower(a.title).find(q) != std::string::npos) apps.push_back(&a);
    std::vector<SmsThread*> tms;
    for (auto* t : threads) if (matchesThread(t)) tms.push_back(t);
    if (!q.empty() && contacts.size() > 6) contacts.resize(6);
    if (!q.empty() && tms.size() > 5) tms.resize(5);

    float topList = 168;
    Rect viewport(0, topList, 720, (ui.keyboardOpen() ? ui.keyboardTop() - topList : 1184 - topList));
    float contentH = 60 + apps.size() * 86 + (contacts.empty() ? 0 : 60 + std::min<int>(contacts.size(), 5) * 86)
                   + (tms.empty() ? 0 : 60 + tms.size() * 92) + 40;
    float y = ui.beginScroll(UI::id("launcher.search.scroll"), viewport, contentH);
    Font* head = fonts_.medium(19);
    if (!apps.empty()) {
        head->draw(ui.c, "APPLICATIONS", 32, y + 48, themeAccent(), 1.5f);
        y += 58;
        for (auto* a : apps) {
            Rect row(0, y, 720, 84);
            bool down = ui.pointer.down && row.contains(ui.pointer.x, ui.pointer.y);
            if (down) ui.c.fillRect(row, Color(255, 255, 255, 10));
            drawAppIcon(ui.c, a->id, Rect(28, y + 12, 60, 60));
            fonts_.regular(26)->draw(ui.c, a->title, 106, y + 48, Color::hex(0xf0f3f4));
            if (ui.tap(UI::id("launcher.search.app.") + (int)(y * 7), row)) {
                std::string id = a->id;
                closeSearch();
                shell_.launchApp(id);
                ui.endScroll();
                return;
            }
            y += 86;
        }
    }
    if (!contacts.empty()) {
        head->draw(ui.c, "CONTACTS", 32, y + 48, themeAccent(), 1.5f);
        y += 58;
        int n = 0;
        for (auto* c : contacts) {
            if (n++ >= 5) break;
            Rect row(0, y, 720, 84);
            bool down = ui.pointer.down && row.contains(ui.pointer.x, ui.pointer.y);
            if (down) ui.c.fillRect(row, Color(255, 255, 255, 10));
            ui.c.fillCircle(58, y + 42, 26, palette::avatarColor(c->colorIndex));
            char ini[4] = { (char)toupper((unsigned char)c->name[0]), 0, 0, 0 };
            fonts_.medium(23)->drawCenter(ui.c, ini, Rect(32, y + 16, 52, 52), Color::hex(0xffffff));
            fonts_.regular(25)->draw(ui.c, c->name, 102, y + 38, Color::hex(0xf0f3f4));
            fonts_.regular(19)->draw(ui.c, prettyNumber(c->number), 102, y + 65,
                                     Color(255, 255, 255, 110));
            if (ui.tap(UI::id("launcher.search.contact.") + n * 71, row)) {
                int id = c->id;
                closeSearch();
                shell_.openContact(id);
                ui.endScroll();
                return;
            }
            y += 86;
        }
    }
    if (!tms.empty()) {
        head->draw(ui.c, "MESSAGES", 32, y + 48, themeAccent(), 1.5f);
        y += 58;
        for (auto* t : tms) {
            Rect row(0, y, 720, 90);
            bool down = ui.pointer.down && row.contains(ui.pointer.x, ui.pointer.y);
            if (down) ui.c.fillRect(row, Color(255, 255, 255, 10));
            drawAppIcon(ui.c, "messaging", Rect(26, y + 14, 58, 58));
            const Contact* c = sys.contacts.byNumber(t->number);
            std::string title = c ? c->name : prettyNumber(t->number);
            std::string body = t->messages.empty() ? "No messages" : t->messages.back().body;
            fonts_.regular(25)->draw(ui.c, fonts_.regular(25)->ellipsize(title, 560),
                                     100, y + 38, Color::hex(0xf0f3f4));
            fonts_.regular(19)->draw(ui.c, fonts_.regular(19)->ellipsize(body, 580),
                                     100, y + 66, Color(255, 255, 255, 110));
            if (ui.tap(UI::id("launcher.search.thread.") + t->id * 83, row)) {
                int id = t->id;
                closeSearch();
                shell_.openThread(id);
                ui.endScroll();
                return;
            }
            y += 92;
        }
    }
    if (!q.empty() && apps.empty() && contacts.empty() && tms.empty()) {
        fonts_.regular(24)->draw(ui.c, "No results for \"" + searchText_ + "\"", 32, y + 80,
                                 Color(255, 255, 255, 120));
    }
    ui.endScroll();
}

}  // namespace flowos
