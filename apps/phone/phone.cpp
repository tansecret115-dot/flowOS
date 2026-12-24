#include "apps.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <vector>

#include "shell.h"
#include "ui.h"

using namespace holo;

namespace flowos {
namespace {
const char* keyLetters[] = {"", "ABC", "DEF", "GHI", "JKL", "MNO", "PQRS", "TUV", "WXYZ", "", "+", ""};
const char* keyDigits[] = {"1", "2", "3", "4", "5", "6", "7", "8", "9", "*", "0", "#"};
std::string shownNumber(const std::string& n) {
    if (n.find('*') != std::string::npos || n.find('#') != std::string::npos) return n;
    if (normalizeNumber(n).size() == 10) return prettyNumber(n);
    return n;
}
}  // namespace

void PhoneApp::onResume() {
    std::string req = shell().requestedSection();
    if (req == "calllog") tab_ = 1;
    else if (req == "contacts") tab_ = 2;
}

bool PhoneApp::onBack() {
    if (!number_.empty()) { number_.clear(); return true; }
    if (tab_ != 0) { tab_ = 0; return true; }
    return false;
}

void PhoneApp::dial(UI& ui) {
    if (normalizeNumber(number_).empty()) {
        ui.toast("Enter a number to place a simulated call");
        return;
    }
    shell().callNumber(number_);
}

void PhoneApp::clearLog(UI& ui) {
    ui.confirm("Clear call log", "Delete all call history? This cannot be undone.", "Clear", [this] {
        auto& tel = shell().system().telephony;
        tel.callLog().clear();
        tel.saveCallLog();
        shell().system().notifications.removeByApp("phone");
    });
}

void PhoneApp::draw(UI& ui) {
    // Stock ICS Phone is a Holo Dark surface (black dialer, dark keys, blue call key).
    if (!ui.theme.dark) ui.theme = holo::Theme::holoDark();
    Canvas& c = ui.c;
    auto& sys = shell().system();
    c.clear(ui.theme.window);
    std::vector<ActionItem> actions;
    if (tab_ == 1 && !sys.telephony.callLog().empty()) {
        actions.push_back({Icon::Delete, "Clear call log", [this, &ui] { clearLog(ui); }, true});
    }
    ui.actionBar(Rect(0, 48, 720, 96), "Phone", false, actions);
    int tab = tab_;
    if (ui.tabBar(Rect(0, 144, 720, 96), {"KEYPAD", "CALL LOG", "CONTACTS"}, tab)) {
        tab_ = tab;
        ui.clearFocus();
        ui.hideKeyboard();
    }
    float top = 240;
    switch (tab_) {
        case 0: drawKeypad(ui, top); break;
        case 1: drawCallLog(ui, top); break;
        default: drawContacts(ui, top); break;
    }
}

void PhoneApp::drawKeypad(UI& ui, float top) {
    Canvas& c = ui.c;
    float y = top + 34;
    std::string shown = shownNumber(number_);
    ui.font(16)->drawCenter(c, "SIMULATED LTE CALLING", Rect(0, top + 4, 720, 26),
                            ui.theme.accent);
    if (shown.empty()) {
        ui.font(21)->drawCenter(c, "Enter a number", Rect(0, top + 42, 720, 40), ui.theme.textSecondary);
    } else {
        ui.light(44)->drawCenter(c, shown, Rect(30, top + 26, 660, 64), ui.theme.textPrimary);
    }
    Rect del(624, top + 150, 66, 66);
    if (!number_.empty()) {
        drawIcon(c, Icon::Backspace, Rect(del.x + 14, del.y + 14, 38, 38),
                 ui.theme.textSecondary, 2.2f);
        if (ui.tap(UI::id("phone.del"), del)) number_.pop_back();
    }
    float startY = top + 230;
    float keyW = 196, keyH = 100;
    for (int i = 0; i < 12; i++) {
        int row = i / 3, col = i % 3;
        float x = 66 + col * 216;
        Rect key(x, startY + row * 112, keyW, keyH);
        bool down = ui.pointer.down && key.contains(ui.pointer.x, ui.pointer.y) && ui.appInputEnabled;
        c.gradientV(key, down ? Color::hex(0x363636) : Color::hex(0x252525),
                    down ? Color::hex(0x242424) : Color::hex(0x171717));
        c.strokeRoundRect(key, 6, Color(255, 255, 255, 30), 1);
        ui.light(38)->drawCenter(c, keyDigits[i], Rect(key.x, key.y + 2, key.w, 58), ui.theme.textPrimary);
        std::string letters = keyLetters[i];
        ui.medium(13)->drawCenter(c, letters, Rect(key.x, key.y + 64, key.w, 24), Color(255, 255, 255, 150));
        if (ui.tap(UI::id("phone.key.") + i * 17, key)) {
            number_ += keyDigits[i];
        }
    }
    // Call button.
    Rect dialBtn(312, 920, 96, 96);
    bool down = ui.pointer.down && dialBtn.contains(ui.pointer.x, ui.pointer.y);
    c.fillCircle(dialBtn.cx(), dialBtn.cy(), 56, down ? Color::hex(0x25a9d8) : Color::hex(0x33b5e5));
    c.strokeCircle(dialBtn.cx(), dialBtn.cy(), 61, Color(255, 255, 255, 32), 2);
    drawIcon(c, Icon::Phone, Rect(dialBtn.cx() - 26, dialBtn.cy() - 26, 52, 52),
             Color::hex(0xf3f3f3), 3);
    if (ui.tap(UI::id("phone.dial"), dialBtn)) dial(ui);
    ui.font(17)->drawCenter(c, "Simulated call · no carrier charges",
                            Rect(0, 1040, 720, 26), Color(255, 255, 255, 85));
}

void PhoneApp::drawCallLog(UI& ui, float top) {
    Canvas& c = ui.c;
    auto& sys = shell().system();
    auto& log = sys.telephony.callLog();
    if (!logSeen_) {
        sys.telephony.markCallLogSeen();
        std::vector<int> removeIds;
        for (auto& n : sys.notifications.all())
            if (n.kind == NotificationKind::MissedCall) removeIds.push_back(n.id);
        for (int id : removeIds) sys.notifications.remove(id);
        logSeen_ = true;
    }
    if (log.empty()) {
        ui.font(24)->drawCenter(c, "No calls yet", Rect(0, 380, 720, 40), ui.theme.textSecondary);
        ui.font(19)->drawCenter(c, "Simulated calls appear here", Rect(0, 430, 720, 30),
                                Color(255, 255, 255, 80));
        return;
    }
    float contentH = std::max(944.f, (float)log.size() * 112.f);
    float y = ui.beginScroll(UI::id("phone.log.scroll"), Rect(0, top, 720, 1184 - top), contentH, 0);
    for (auto& r : log) {
        Rect row(0, y, 720, 112);
        if (ui.pointer.down && row.contains(ui.pointer.x, ui.pointer.y))
            c.fillRect(row, ui.theme.rowPressed);
        Icon ic = r.type == CallType::Missed ? Icon::PhoneMissed :
                  (r.type == CallType::Incoming ? Icon::PhoneIncoming : Icon::PhoneOutgoing);
        Color icCol = r.type == CallType::Missed ? Color::hex(0xff4444) : ui.theme.textSecondary;
        drawIcon(c, ic, Rect(28, y + 28, 52, 52), icCol, 2.2f);
        const Contact* ct = sys.contacts.byNumber(r.number);
        std::string name = ct ? ct->name : "Unknown caller";
        ui.font(32)->draw(c, name, 104, y + 48, ui.theme.textPrimary);
        std::string sub = prettyNumber(r.number) + " · " + formatRelative(r.time * 1000, sys.epochMs());
        if (r.durationSec > 0) {
            char db[24];
            std::snprintf(db, sizeof(db), " · %d:%02d", r.durationSec / 60, r.durationSec % 60);
            sub += db;
        }
        ui.font(26)->draw(c, sub, 104, y + 82, ui.theme.textSecondary);
        drawIcon(c, Icon::Phone, Rect(660, y + 34, 36, 36), ui.theme.accent.withAlpha(210), 2.2f);
        c.fillRect(Rect(28, y + 111, 664, 1), ui.theme.divider);
        if (ui.tap(UI::id("phone.log.") + r.id * 29, row)) {
            number_ = r.number;
            tab_ = 0;
            dial(ui);
        }
        y += 112;
    }
    ui.endScroll();
}

void PhoneApp::drawContacts(UI& ui, float top) {
    Canvas& c = ui.c;
    auto& sys = shell().system();
    auto cs = sys.contacts.sorted();
    if (cs.empty()) {
        ui.font(24)->drawCenter(c, "No contacts", Rect(0, 380, 720, 40), ui.theme.textSecondary);
        return;
    }
    float contentH = std::max(944.f, (float)cs.size() * 104.f);
    float y = ui.beginScroll(UI::id("phone.contacts.scroll"), Rect(0, top, 720, 1184 - top), contentH, 0);
    for (auto* ct : cs) {
        Rect row(0, y, 720, 104);
        if (ui.pointer.down && row.contains(ui.pointer.x, ui.pointer.y))
            c.fillRect(row, ui.theme.rowPressed);
        c.fillCircle(60, y + 52, 28, palette::avatarColor(ct->colorIndex));
        char ini[4] = {(char)toupper((unsigned char)ct->name[0]), 0, 0, 0};
        ui.medium(24)->drawCenter(c, ini, Rect(32, y + 24, 56, 56), Color::hex(0xffffff));
        ui.font(32)->draw(c, ct->name, 108, y + 46, ui.theme.textPrimary);
        ui.font(26)->draw(c, prettyNumber(ct->number), 108, y + 80, ui.theme.textSecondary);
        drawIcon(c, Icon::Phone, Rect(650, y + 32, 40, 40), ui.theme.accent.withAlpha(210), 2.2f);
        c.fillRect(Rect(28, y + 103, 664, 1), ui.theme.divider);
        if (ui.tap(UI::id("phone.contact.") + ct->id * 31, row)) {
            number_ = ct->number;
            dial(ui);
        }
        y += 104;
    }
    ui.endScroll();
}

}  // namespace flowos
