#include "apps.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <ctime>

#include "shell.h"
#include "ui.h"

using namespace holo;

namespace flowos {
namespace {
std::string initialOf(const std::string& name) {
    for (char c : name) if (c != ' ') return std::string(1, (char)toupper((unsigned char)c));
    return "?";
}
std::string dayLabel(int64_t ms) {
    time_t t = (time_t)(ms / 1000);
    struct tm a {}, b {};
    localtime_r(&t, &a);
    time_t nowt = time(nullptr);
    localtime_r(&nowt, &b);
    if (a.tm_year == b.tm_year && a.tm_yday == b.tm_yday) return "Today";
    if (std::abs(a.tm_yday - b.tm_yday) == 1 && a.tm_year == b.tm_year) return "Yesterday";
    char buf[64];
    strftime(buf, sizeof(buf), "%A, %B %d", &a);
    return buf;
}
std::string statusText(SmsStatus s) {
    switch (s) {
        case SmsStatus::Delivered: return "Delivered";
        case SmsStatus::Sent: return "Sending...";
        case SmsStatus::Failed: return "Failed";
        default: return "";
    }
}
std::string shortTime(int64_t ms) {
    time_t t = (time_t)(ms / 1000);
    struct tm tm {};
    localtime_r(&t, &tm);
    char b[16];
    strftime(b, sizeof(b), "%H:%M", &tm);
    return b;
}
}  // namespace

void MessagingApp::onResume() {
    int req = shell().requestedThread();
    if (req > 0) {
        openConversation(req);
        return;
    }
    int tid = -1;
    (void)tid;
    screen_ = 0;
    threadId_ = -1;
    shell().system().setActiveThread(-1);
}

void MessagingApp::openConversation(int threadId) {
    auto& sys = shell().system();
    SmsThread* t = sys.messaging.thread(threadId);
    if (!t) return;
    threadId_ = threadId;
    screen_ = 1;
    scrollBottom_ = true;
    lastMessageCount_ = (int64_t)t->messages.size();
    sys.messaging.markRead(threadId);
    sys.setActiveThread(threadId);
    shell().ui().clearFocus();
    shell().ui().hideKeyboard();
}

bool MessagingApp::onBack() {
    if (screen_ == 1 || screen_ == 2) {
        screen_ = 0;
        threadId_ = -1;
        newNumber_.clear();
        compose_.clear();
        shell().system().setActiveThread(-1);
        shell().ui().clearFocus();
        shell().ui().hideKeyboard();
        return true;
    }
    return false;
}

void MessagingApp::draw(UI& ui) {
    // ICS Messaging uses the dark Holo palette (black thread/list surfaces).
    if (!ui.theme.dark) ui.theme = holo::Theme::holoDark();
    Canvas& c = ui.c;
    c.clear(ui.theme.window);
    int req = shell().requestedThread();
    if (req > 0 && req != threadId_) openConversation(req);
    switch (screen_) {
        case 1: drawThread(ui); break;
        case 2: drawNewMessage(ui); break;
        default: drawList(ui); break;
    }
}

void MessagingApp::drawList(UI& ui) {
    Canvas& c = ui.c;
    auto& sys = shell().system();
    sys.setActiveThread(-1);
    std::vector<ActionItem> actions;
    actions.push_back({Icon::Add, "New message", [this] {
        screen_ = 2;
        newNumber_.clear();
        newFocus_ = true;
        shell().ui().clearFocus();
    }});
    ui.actionBar(Rect(0, 48, 720, 96), "Messaging", false, actions);
    auto threads = sys.messaging.threadsSorted();
    if (threads.empty()) {
        ui.font(24)->drawCenter(c, "No conversations", Rect(0, 380, 720, 40),
                                ui.theme.textSecondary);
        ui.font(19)->drawCenter(c, "Tap + to start a simulated SMS conversation",
                                Rect(0, 430, 720, 30), Color(255, 255, 255, 80));
        return;
    }
    float contentH = std::max(1040.f, (float)threads.size() * 122.f);
    float y = ui.beginScroll(UI::id("msg.list"), Rect(0, 144, 720, 1040), contentH, 0);
    for (auto* t : threads) {
        Rect row(0, y, 720, 122);
        bool down = ui.pointer.down && row.contains(ui.pointer.x, ui.pointer.y);
        if (down) c.fillRect(row, ui.theme.rowPressed);
        const Contact* ct = sys.contacts.byNumber(t->number);
        int colorIdx = ct ? ct->colorIndex : 3;
        std::string name = ct ? ct->name : prettyNumber(t->number);
        c.fillCircle(66, y + 61, 35, palette::avatarColor(colorIdx));
        ui.medium(28)->drawCenter(c, initialOf(name), Rect(30, y + 24, 72, 72), Color::hex(0xffffff));
        ui.medium(30)->draw(c, name, 120, y + 52, ui.theme.textPrimary);
        std::string snippet;
        if (!t->messages.empty()) {
            snippet = (t->messages.back().direction == SmsDirection::Outgoing ? "You: " : "") +
                      t->messages.back().body;
        }
        ui.font(24)->draw(c, ui.font(24)->ellipsize(snippet, 470), 120, y + 86,
                          t->unread ? Color(255, 255, 255, 190) : ui.theme.textSecondary);
        ui.font(20)->drawRightCenter(c, formatRelative(t->updated, sys.epochMs()), 684,
                                    Rect(0, y + 28, 720, 26),
                                    t->unread ? ui.theme.accent : Color(255, 255, 255, 100));
        if (t->unread > 0) {
            Rect badge(624, y + 62, 34, 34);
            c.fillCircle(badge.cx(), badge.cy(), 17, ui.theme.accent);
            ui.bold(22)->drawCenter(c, std::to_string(t->unread), badge, Color::hex(0xf3f3f3));
        }
        c.fillRect(Rect(30, y + 121, 660, 1), ui.theme.divider);
        if (ui.tap(UI::id("msg.thread.") + t->id * 71, row)) {
            openConversation(t->id);
        }
        if (ui.longPress(UI::id("msg.thread.") + t->id * 71, row)) {
            int id = t->id;
            std::string nm = name;
            ui.showMenu(ui.pointer.x, ui.pointer.y, {
                {Icon::Delete, "Delete conversation", [this, &ui, id, nm] {
                    ui.confirm("Delete conversation", "Delete the entire thread with " + nm + "?",
                               "Delete", [this, id] {
                                   shell().system().messaging.deleteThread(id);
                                   shell().system().notifications.removeByThread(id);
                               });
                }, true, false},
                {Icon::Phone, "Call " + nm, [this, nm] {
                    if (const Contact* cc = shell().system().contacts.byNumber(nm)) shell().callNumber(cc->number);
                }, false, false}
            });
        }
        y += 122;
    }
    ui.endScroll();
}

void MessagingApp::drawThread(UI& ui) {
    Canvas& c = ui.c;
    auto& sys = shell().system();
    SmsThread* t = sys.messaging.thread(threadId_);
    if (!t) { screen_ = 0; threadId_ = -1; return; }
    sys.setActiveThread(threadId_);
    if (t->unread) sys.messaging.markRead(threadId_);
    const Contact* ct = sys.contacts.byNumber(t->number);
    std::string name = ct ? ct->name : prettyNumber(t->number);
    if ((int64_t)t->messages.size() != lastMessageCount_) {
        if ((int64_t)t->messages.size() > lastMessageCount_) scrollBottom_ = true;
        lastMessageCount_ = (int64_t)t->messages.size();
    }
    std::vector<ActionItem> actions;
    actions.push_back({Icon::Phone, "Call", [this, t] { shell().callNumber(t->number); }, true});
    actions.push_back({Icon::Delete, "Delete thread", [this, &ui, name] {
        int id = threadId_;
        ui.confirm("Delete conversation", "Delete the entire thread with " + name + "?", "Delete",
                   [this, id] {
                       shell().system().messaging.deleteThread(id);
                       shell().system().notifications.removeByThread(id);
                       threadId_ = -1;
                       screen_ = 0;
                       shell().system().setActiveThread(-1);
                   });
    }, true});
    ui.actionBar(Rect(0, 48, 720, 96), name, true, actions, [this] {
        screen_ = 0;
        threadId_ = -1;
        shell().system().setActiveThread(-1);
        shell().ui().clearFocus();
        shell().ui().hideKeyboard();
    });
    ui.font(18)->drawRightCenter(c, prettyNumber(t->number), 690, Rect(0, 108, 720, 30),
                                 Color(255, 255, 255, 90));

    float viewBottom = ui.keyboardOpen() ? (float)ui.keyboardTop() : 1184.f;
    float composeH = 96;
    float composeY = viewBottom - composeH;
    float viewportTop = 144;
    Rect viewport(0, viewportTop, 720, std::max(80.f, composeY - viewportTop - 4));
    Font* mf = ui.font(26);
    float lineH = 34;
    float maxBubbleW = 520;

    struct Layout {
        const SmsMessage* m;
        float y, height, bubbleW, bubbleH;
        bool date;
        std::string dateLabel;
    };
    std::vector<Layout> lays;
    float cy = 16;
    std::string lastDay;
    for (auto& m : t->messages) {
        std::string day = dayLabel(m.time);
        if (day != lastDay) {
            lays.push_back({&m, cy, 48.f, 0, 0, true, day});
            cy += 52;
            lastDay = day;
        }
        float textW = mf->measure(m.body);
        float bubbleW = std::min(maxBubbleW, std::max(150.f, textW + 36));
        float textH = ui.wrappedHeight(mf, m.body, maxBubbleW - 36, lineH);
        if (textW > maxBubbleW - 36) bubbleW = maxBubbleW;
        float bubbleH = textH + 24;
        lays.push_back({&m, cy, bubbleH + 34, bubbleW, bubbleH, false, ""});
        cy += bubbleH + 34;
    }
    float contentH = cy + 16;
    int scrollId = UI::id("msg.thread.scroll.") + threadId_ * 97;
    if (scrollBottom_) {
        ui.setScrollOffset(scrollId, std::max(0.f, contentH - viewport.h));
        scrollBottom_ = false;
    }
    float contentY = ui.beginScroll(scrollId, viewport, contentH, 0);
    for (auto& L : lays) {
        if (L.date) {
            float ly = contentY + L.y;
            c.fillRect(Rect(40, ly + 22, 150, 1), Color(255, 255, 255, 32));
            ui.font(18)->drawCenter(c, L.dateLabel, Rect(0, ly + 6, 720, 34),
                                    Color(255, 255, 255, 110));
            c.fillRect(Rect(530, ly + 22, 150, 1), Color(255, 255, 255, 32));
            continue;
        }
        const SmsMessage& m = *L.m;
        bool out = m.direction == SmsDirection::Outgoing;
        float bubbleY = contentY + L.y;
        Rect bubble(out ? 680 - L.bubbleW : 40, bubbleY, L.bubbleW, L.bubbleH);
        Color bc = out ? Color::hex(0x116a8b) : Color::hex(0x2b2b2b);
        c.fillRoundRect(bubble, 8, bc);
        if (out) c.strokeRoundRect(bubble, 8, Color(51, 181, 229, 70), 1);
        // Bubble tail.
        if (out)
            c.fillTriangle(bubble.right() - 1, bubble.bottom() - 22, bubble.right() + 12, bubble.bottom() - 10,
                           bubble.right() - 1, bubble.bottom() - 2, bc);
        else
            c.fillTriangle(bubble.x + 1, bubble.bottom() - 22, bubble.x - 12, bubble.bottom() - 10,
                           bubble.x + 1, bubble.bottom() - 2, bc);
        ui.drawWrapped(mf, m.body, bubble.x + 18, bubble.y + 12, bubble.w - 36,
                       Color(245, 247, 248), lineH);
        std::string bottom = shortTime(m.time);
        if (out && m.status != SmsStatus::Received) {
            bottom += "  ·  " + statusText(m.status);
        }
        ui.font(15)->draw(c, bottom, out ? bubble.right() - ui.font(15)->measure(bottom) : bubble.x,
                          bubble.bottom() + 20, Color(255, 255, 255, 105));
        int msgId = m.id;
        if (ui.longPress(UI::id("msg.bubble.") + msgId * 101, bubble)) {
            Rect b = bubble;
            ui.showMenu(ui.pointer.x, ui.pointer.y, {
                {Icon::Delete, "Delete message", [this, msgId, &ui] {
                    shell().system().messaging.deleteMessage(threadId_, msgId);
                    scrollBottom_ = true;
                }, true, false},
                {Icon::Info, "Message details", [this, msgId, &ui] {
                    int id = msgId;
                    auto* th = shell().system().messaging.thread(threadId_);
                    if (th) for (auto& mm : th->messages) if (mm.id == id) {
                        ui.alert("Message details", "Simulated SMS\nDelivered by flowOS telephony service\n" +
                                 std::to_string(mm.body.size()) + " characters");
                    }
                }, false, false}
            });
        }
    }
    ui.endScroll();

    // Compose bar above the keyboard.
    c.fillRect(Rect(0, composeY, 720, composeH), Color::hex(0x1a1a1a));
    c.fillRect(Rect(0, composeY, 720, 2), Color(255, 255, 255, 22));
    Rect attach(16, composeY + 22, 52, 52);
    drawIcon(c, Icon::Attach, attach.inset(9), ui.theme.textSecondary, 2.2f);
    if (ui.tap(UI::id("msg.attach"), attach)) {
        ui.toast("MMS attachments are not supported in flowOS 1.0");
    }
    Rect field(84, composeY + 18, 500, 58);
    if (composeFocusRequest_) {
        ui.focusText(UI::id("msg.compose"), &compose_, InputType::Text, field, true);
        composeFocusRequest_ = false;
    }
    bool submit = ui.textField(UI::id("msg.compose"), field, compose_, "Type message", InputType::Text);
    Rect send(618, composeY + 20, 58, 58);
    drawIcon(c, Icon::Send, send.inset(12), ui.theme.accent, 2.2f);
    bool sendTapped = ui.tap(UI::id("msg.send"), send);
    if ((submit || sendTapped) && !trim(compose_).empty()) {
        sys.messaging.send(threadId_, compose_);
        compose_.clear();
        scrollBottom_ = true;
        composeFocusRequest_ = ui.keyboardOpen();
    }
}

void MessagingApp::drawNewMessage(UI& ui) {
    Canvas& c = ui.c;
    auto& sys = shell().system();
    ui.actionBar(Rect(0, 48, 720, 96), "New message", true, {}, [this] {
        screen_ = 0;
        shell().ui().clearFocus();
        shell().ui().hideKeyboard();
    });
    float top = 160;
    ui.font(20)->draw(c, "TO", 32, top + 28, ui.theme.accent, 1.4f);
    Rect field(100, top, 480, 58);
    if (newFocus_) {
        ui.focusText(UI::id("msg.new.number"), &newNumber_, InputType::Phone, field, true);
        newFocus_ = false;
    }
    if (ui.textField(UI::id("msg.new.number"), field, newNumber_, "Phone number", InputType::Phone)) {
        if (!trim(newNumber_).empty()) {
            int id = sys.messaging.openThread(newNumber_);
            newNumber_.clear();
            openConversation(id);
            return;
        }
    }
    Rect go(600, top + 6, 52, 52);
    drawIcon(c, Icon::Forward, go.inset(10), ui.theme.accent, 2.2f);
    if (ui.tap(UI::id("msg.new.go"), go) && !trim(newNumber_).empty()) {
        int id = sys.messaging.openThread(newNumber_);
        newNumber_.clear();
        openConversation(id);
        return;
    }
    c.fillRect(Rect(32, top + 72, 656, 1), ui.theme.divider);
    ui.sectionHeader("Contacts", 32, top + 90);
    auto contacts = sys.contacts.sorted();
    float y = ui.beginScroll(UI::id("msg.new.contacts"), Rect(0, top + 140, 720, 1184 - top - 140),
                             std::max(1184.f, (float)contacts.size() * 104.f), 0);
    for (auto* ct : contacts) {
        Rect row(0, y, 720, 104);
        if (ui.pointer.down && row.contains(ui.pointer.x, ui.pointer.y))
            c.fillRect(row, ui.theme.rowPressed);
        c.fillCircle(58, y + 52, 28, palette::avatarColor(ct->colorIndex));
        ui.medium(24)->drawCenter(c, initialOf(ct->name), Rect(30, y + 24, 56, 56), Color::hex(0xffffff));
        ui.font(25)->draw(c, ct->name, 104, y + 46, ui.theme.textPrimary);
        ui.font(20)->draw(c, prettyNumber(ct->number), 104, y + 76, ui.theme.textSecondary);
        if (ui.tap(UI::id("msg.new.contact.") + ct->id * 61, row)) {
            int id = sys.messaging.openThread(ct->number);
            openConversation(id);
            return;
        }
        y += 104;
    }
    ui.endScroll();
}

}  // namespace flowos
