#include "apps.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <ctime>
#include <vector>

#include "shell.h"
#include "ui.h"

using namespace holo;

namespace flowos {
namespace {
std::string shownNumber(const std::string& n) {
    if (n.find('*') != std::string::npos || n.find('#') != std::string::npos ||
        n.find(',') != std::string::npos || n.find(';') != std::string::npos) return n;
    if (normalizeNumber(n).size() == 10) return prettyNumber(n);
    return n;
}
// AOSP Dialtacts windowBackground / dialpad_background: near-black surface
// with the sparse #272727 diagonal dot texture.
void drawDialTexture(Canvas& c, const Rect& r) {
    c.fillRect(r, Color::hex(0x111111));
    int row = 0;
    for (float gy = r.y + 2; gy < r.bottom() - 1; gy += 10, row++) {
        int phase = (row * 3) % 10;
        for (float gx = r.x + 8 - phase; gx < r.right(); gx += 10) {
            if (gx >= r.x && gx + 1 < r.right())
                c.fillRect(Rect(gx, gy, 2, 2), Color::hex(0x272727));
        }
    }
}
std::string callStamp(time_t t, time_t now) {
    struct tm a {}, b {};
    localtime_r(&t, &a);
    localtime_r(&now, &b);
    char buf[48];
    if (a.tm_year == b.tm_year && a.tm_yday == b.tm_yday) {
        std::strftime(buf, sizeof(buf), "%l:%M %p", &a);
        std::string s = buf;
        if (!s.empty() && s[0] == ' ') s.erase(0, 1);
        return s;
    }
    if (a.tm_year == b.tm_year && a.tm_yday == b.tm_yday - 1) return "Yesterday";
    if (a.tm_year == b.tm_year) {
        std::strftime(buf, sizeof(buf), "%b %d", &a);
        return buf;
    }
    std::strftime(buf, sizeof(buf), "%b %d, %Y", &a);
    return buf;
}
std::string dayHeader(time_t t, time_t now) {
    struct tm a {}, b {};
    localtime_r(&t, &a);
    localtime_r(&now, &b);
    if (a.tm_year == b.tm_year && a.tm_yday == b.tm_yday) return "Today";
    if (a.tm_year == b.tm_year && a.tm_yday == b.tm_yday - 1) return "Yesterday";
    char buf[48];
    std::strftime(buf, sizeof(buf), "%A, %B %d", &a);
    return buf;
}
const char* digitAsset(int i) {
    static const char* names[12] = {
        "phone/dial_num_1_wht", "phone/dial_num_2_wht", "phone/dial_num_3_wht",
        "phone/dial_num_4_wht", "phone/dial_num_5_wht", "phone/dial_num_6_wht",
        "phone/dial_num_7_wht", "phone/dial_num_8_wht", "phone/dial_num_9_wht",
        "phone/dial_num_star_wht", "phone/dial_num_0_wht", "phone/dial_num_pound_wht"
    };
    return names[i];
}
const char* digitChar(int i) {
    static const char* chars[12] = {"1","2","3","4","5","6","7","8","9","*","0","#"};
    return chars[i];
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
    ui.confirm("Delete?", "All call history will be deleted.", "Delete", [this] {
        auto& tel = shell().system().telephony;
        tel.callLog().clear();
        tel.saveCallLog();
        shell().system().notifications.removeByApp("phone");
    });
}

void PhoneApp::draw(UI& ui) {
    // AOSP 4.0.4 Contacts Dialtacts: dark Holo window, stacked icon tabs.
    ui.theme = Theme::holoDark();
    Canvas& c = ui.c;
    auto& sys = shell().system();
    drawDialTexture(c, Rect(0, 0, 720, 1280));

    // Action bar with tabs (DialtactsActivity setupDialer/CallLog/Favorites).
    // The stock Galaxy Nexus Dialer tab collapses the title row, leaving the
    // 48dp stacked tab strip: icons 64x64, 3dp blue selected indicator.
    Rect bar(0, 48, 720, 96);
    c.fillRect(bar, Color::hex(0x111111));
    c.fillRect(Rect(bar.x, bar.y, bar.w, 2), Color::hex(0x1d1d1d));
    static const char* tabAssets[3] = {
        "phone/ic_ab_dialer_holo_dark",
        "phone/ic_ab_history_holo_dark",
        "phone/ic_contacts_holo_dark"
    };
    float tabW = 720.f / 3.f;
    for (int i = 0; i < 3; i++) {
        Rect tr(i * tabW, bar.y, tabW, bar.h);
        bool sel = tab_ == i;
        if (sel) c.fillRect(tr, Color::hex(0x1a1a1a));
        if (ui.pointer.down && tr.contains(ui.pointer.x, ui.pointer.y) && ui.appInputEnabled)
            c.fillRect(tr, ui.theme.rowPressed);
        Rect ib(tr.cx() - 32, bar.y + 13, 64, 64);
        if (!sel) drawImageAssetTinted(c, tabAssets[i], ib, Color(255, 255, 255, 110));
        else drawImageAsset(c, tabAssets[i], ib);
        if (ui.tap(UI::id("phone.tab.") + i * 37, tr)) {
            tab_ = i;
            ui.clearFocus();
            ui.hideKeyboard();
        }
        if (sel) c.fillRect(Rect(tr.x, bar.bottom() - 6, tr.w, 6), ui.theme.accent);
    }

    float top = 144;
    switch (tab_) {
        case 0: drawKeypad(ui, top); break;
        case 1: drawCallLog(ui, top); break;
        default: drawContacts(ui, top); break;
    }
}

void PhoneApp::drawKeypad(UI& ui, float top) {
    Canvas& c = ui.c;
    // AOSP dialpad_fragment.xml weights: digits 20, dialpad 65, additional 15,
    // 2dp vertical margins and a 2dp #66000000 divider before the bottom row.
    const float usable = 1184.f - top;              // 1040
    const float margin = 4.f, divider = 4.f;
    const float weighted = usable - margin - divider;
    const float digitsH = weighted * 20.f / 100.f;
    const float keypadH = weighted * 65.f / 100.f;
    const float addH = weighted * 15.f / 100.f;
    const float digitsY = top;
    const float keypadY = digitsY + digitsH + margin;
    const float divY = keypadY + keypadH;
    const float addY = divY + divider;

    // Digits field with the 56dp delete ImageButton on the right.
    drawDialTexture(c, Rect(0, digitsY, 720, digitsH));
    std::string shown = shownNumber(number_);
    Rect digitsField(0, digitsY, 608, digitsH);
    if (!shown.empty()) {
        Font* nf = ui.font(64);
        float nw = nf->measure(shown);
        float nx = digitsField.cx() - nw / 2;
        if (nx < 16) nx = 16;
        c.pushClip(digitsField);
        nf->draw(c, shown, nx, digitsY + digitsH / 2 + 22, ui.theme.textPrimary);
        c.popClip();
    }
    Rect delBtn(608, digitsY, 112, digitsH);
    {
        bool down = ui.pointer.down && delBtn.contains(ui.pointer.x, ui.pointer.y) && ui.appInputEnabled;
        if (down) c.fillRect(delBtn, ui.theme.rowPressed);
        Color col = number_.empty() ? Color(255, 255, 255, 70) : Color(255, 255, 255, 220);
        if (!number_.empty()) {
            drawImageAsset(c, "phone/ic_dial_action_delete",
                           Rect(delBtn.cx() - 32, delBtn.cy() - 32, 64, 64));
        } else {
            drawImageAssetTinted(c, "phone/ic_dial_action_delete",
                                 Rect(delBtn.cx() - 32, delBtn.cy() - 32, 64, 64), col);
        }
        if (!number_.empty()) {
            if (ui.tap(UI::id("phone.del"), delBtn)) number_.pop_back();
            if (ui.longPress(UI::id("phone.del.long"), delBtn)) number_.clear();
        }
    }

    // Keypad: 3 columns x 4 rows; AOSP xhdpi dial_num_*_wht drawables (180x125)
    // centered on selectableItemBackground cells.
    drawDialTexture(c, Rect(0, keypadY, 720, keypadH));
    const float padLR = 10.f, padBottom = 20.f;
    const float colW = (720.f - padLR * 2) / 3.f;
    const float rowH = (keypadH - padBottom) / 4.f;
    for (int i = 0; i < 12; i++) {
        int row = i / 3, col = i % 3;
        Rect cell(padLR + col * colW, keypadY + row * rowH, colW, rowH);
        bool down = ui.pointer.down && cell.contains(ui.pointer.x, ui.pointer.y) && ui.appInputEnabled;
        if (down) c.fillRect(cell, Color(0x33, 0xb5, 0xe5, 100));
        drawImageAsset(c, digitAsset(i),
                       Rect(cell.cx() - 90, cell.cy() - 62.5f, 180, 125));
        if (ui.tap(UI::id("phone.key.") + i * 17, cell)) {
            number_ += digitChar(i);
        }
    }

    // Divider and bottom button strip: search, dial, overflow (fake menu).
    c.fillRect(Rect(0, divY, 720, divider), Color(0, 0, 0, 0x66));
    drawDialTexture(c, Rect(0, addY, 720, addH));
    Rect searchHit(0, addY, 76, addH);
    Rect dialHit(76, addY, 568, addH);
    Rect overflowHit(644, addY, 76, addH);
    {
        bool down = ui.pointer.down && searchHit.contains(ui.pointer.x, ui.pointer.y) && ui.appInputEnabled;
        if (down) c.fillRect(searchHit, Color(0x33, 0xb5, 0xe5, 100));
        drawImageAsset(c, "phone/ic_dial_action_search",
                       Rect(searchHit.cx() - 32, searchHit.cy() - 32, 64, 64));
        if (ui.tap(UI::id("phone.search"), searchHit)) {
            tab_ = 2;
            ui.clearFocus();
        }
    }
    {
        bool down = ui.pointer.down && dialHit.contains(ui.pointer.x, ui.pointer.y) && ui.appInputEnabled;
        // btn_call.xml pressed state is the #8bc53f 50% green overlay.
        if (down) c.fillRect(dialHit, Color(0x8b, 0xc5, 0x3f, 128));
        drawImageAsset(c, "phone/ic_dial_action_call",
                       Rect(dialHit.cx() - 45, dialHit.cy() - 45, 90, 90));
        if (ui.tap(UI::id("phone.dial"), dialHit)) dial(ui);
    }
    {
        bool down = ui.pointer.down && overflowHit.contains(ui.pointer.x, ui.pointer.y) && ui.appInputEnabled;
        if (down) c.fillRect(overflowHit, Color(0x33, 0xb5, 0xe5, 100));
        drawImageAsset(c, "phone/ic_menu_overflow",
                       Rect(overflowHit.cx() - 32, overflowHit.cy() - 32, 64, 64));
        if (ui.tap(UI::id("phone.overflow"), overflowHit)) {
            ui.showMenu(360, (int)(addY - 310), {
                {Icon::None, "Add 2-sec pause", [this] { number_ += ","; }, false, false},
                {Icon::None, "Add wait", [this] { number_ += ";"; }, false, false},
                {Icon::None, "Call settings", [this] { shell().openSettings("mobile"); }, false, false}
            });
        }
    }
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
        ui.font(44)->drawCenter(c, "Call log is empty.", Rect(0, 380, 720, 56),
                                Color::hex(0x888888));
        return;
    }
    const float rowH = 128, headerH = 52;
    time_t nowT = (time_t)(sys.epochMs() / 1000);
    float contentH = 16;
    std::string lastHeader;
    for (auto& r : log) {
        std::string hdr = dayHeader((time_t)r.time, nowT);
        if (hdr != lastHeader) { contentH += headerH; lastHeader = hdr; }
        contentH += rowH;
    }
    contentH += 24;
    float y = ui.beginScroll(UI::id("phone.log.scroll"), Rect(0, top, 720, 1184 - top), contentH, 0);
    lastHeader.clear();
    const float outer = 32;   // 16dp call_log_outer_margin
    for (auto& r : log) {
        std::string hdr = dayHeader((time_t)r.time, nowT);
        if (hdr != lastHeader) {
            ui.bold(26)->draw(c, hdr, outer, y + 34, ui.theme.accent, 1.0f);
            y += headerH;
            lastHeader = hdr;
        }
        Rect row(0, y, 720, rowH);
        if (ui.pointer.down && row.contains(ui.pointer.x, ui.pointer.y))
            c.fillRect(row, ui.theme.rowPressed);
        // 64dp QuickContactBadge (holo dark default contact picture).
        drawImageAsset(c, "phone/ic_contact_picture_holo_dark",
                       Rect(outer, y + 2, 124, 124));
        const Contact* ct = sys.contacts.byNumber(r.number);
        std::string title = ct ? ct->name : prettyNumber(r.number);
        ui.font(36)->draw(c, ui.font(36)->ellipsize(title, 420), 176, y + 42,
                          Color::hex(0xffffff));
        ui.font(28)->draw(c, ct ? prettyNumber(r.number) : "", 176, y + 74,
                          Color::hex(0x888888));
        const char* typeIcon = r.type == CallType::Missed ? "phone/ic_call_missed_holo_dark" :
                               (r.type == CallType::Incoming ? "phone/ic_call_incoming_holo_dark"
                                                             : "phone/ic_call_outgoing_holo_dark");
        drawImageAsset(c, typeIcon, Rect(176, y + 82, 30, 30));
        std::string sub = callStamp((time_t)r.time, nowT);
        if (r.durationSec > 0) {
            char db[24];
            std::snprintf(db, sizeof(db), " · %d:%02d", r.durationSec / 60, r.durationSec % 60);
            sub += db;
        }
        ui.font(28)->draw(c, sub, 214, y + 106, Color::hex(0x888888));
        // Dashed vertical divider (ic_divider_dashed_holo_dark) + call action.
        for (float dy = y + 18; dy < y + rowH - 18; dy += 8)
            c.fillRect(Rect(644, dy, 2, 4), Color::hex(0x555555));
        drawImageAsset(c, "phone/ic_dial_action_call", Rect(660, y + 34, 60, 60));
        if (ui.tap(UI::id("phone.log.") + r.id * 29, row)) {
            number_ = r.number;
            tab_ = 0;
            dial(ui);
        }
        if (ui.longPress(UI::id("phone.log.") + r.id * 29, row)) {
            int rid = r.id;
            ui.showMenu(ui.pointer.x, ui.pointer.y, {
                {Icon::Delete, "Clear call log", [this, &ui] { clearLog(ui); }, true, false}
            });
            (void)rid;
        }
        y += rowH;
    }
    ui.endScroll();
}

void PhoneApp::drawContacts(UI& ui, float top) {
    Canvas& c = ui.c;
    auto& sys = shell().system();
    auto cs = sys.contacts.sorted();
    if (cs.empty()) {
        ui.font(44)->drawCenter(c, "No contacts", Rect(0, 380, 720, 56), Color::hex(0x888888));
        return;
    }
    const float rowH = 128;
    float contentH = std::max(1184.f - top, (float)cs.size() * rowH + 32);
    float y = ui.beginScroll(UI::id("phone.contacts.scroll"), Rect(0, top, 720, 1184 - top),
                             contentH, 0);
    for (auto* ct : cs) {
        Rect row(0, y, 720, rowH);
        if (ui.pointer.down && row.contains(ui.pointer.x, ui.pointer.y))
            c.fillRect(row, ui.theme.rowPressed);
        drawImageAsset(c, "phone/ic_contact_picture_holo_dark", Rect(32, y + 2, 124, 124));
        ui.font(36)->draw(c, ui.font(36)->ellipsize(ct->name, 440), 176, y + 54,
                          Color::hex(0xffffff));
        ui.font(28)->draw(c, prettyNumber(ct->number), 176, y + 90, Color::hex(0x888888));
        drawImageAsset(c, "phone/ic_dial_action_call", Rect(654, y + 36, 60, 60));
        c.fillRect(Rect(32, y + rowH - 1, 656, 1), Color(255, 255, 255, 24));
        if (ui.tap(UI::id("phone.contact.") + ct->id * 31, row)) {
            number_ = ct->number;
            dial(ui);
        }
        y += rowH;
    }
    ui.endScroll();
}

}  // namespace flowos
