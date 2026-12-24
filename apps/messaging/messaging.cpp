#include "apps.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <utility>

#include "shell.h"
#include "ui.h"

using namespace holo;

namespace flowos {
namespace {
// AOSP Mms MessageUtils.formatTimeStampString(): today -> time, same year ->
// abbreviated date, other years -> date + year; full format adds date + time.
std::string aospStamp(int64_t ms, bool full) {
    time_t t = (time_t)(ms / 1000);
    time_t nowt = time(nullptr);
    struct tm a {}, b {};
    localtime_r(&t, &a);
    localtime_r(&nowt, &b);
    bool sameYear = a.tm_year == b.tm_year;
    bool sameDay = sameYear && a.tm_yday == b.tm_yday;
    char dateBuf[48] = "", timeBuf[32] = "", out[96];
    if (sameDay) std::strftime(timeBuf, sizeof(timeBuf), "%l:%M %p", &a);
    else if (sameYear) std::strftime(dateBuf, sizeof(dateBuf), "%b %d", &a);
    else std::strftime(dateBuf, sizeof(dateBuf), "%b %d, %Y", &a);
    if (!timeBuf[0]) std::strftime(timeBuf, sizeof(timeBuf), "%l:%M %p", &a);
    auto trimLead = [](char* s) {
        if (s[0] == ' ') std::memmove(s, s + 1, std::strlen(s));
    };
    trimLead(timeBuf);
    if (full) {
        if (dateBuf[0]) std::snprintf(out, sizeof(out), "%s, %s", dateBuf, timeBuf);
        else {
            std::strftime(dateBuf, sizeof(dateBuf), "%b %d, %Y", &a);
            std::snprintf(out, sizeof(out), "%s, %s", dateBuf, timeBuf);
        }
        return out;
    }
    return dateBuf[0] ? dateBuf : timeBuf;
}

std::vector<std::string> wrapLines(Font* f, const std::string& text, float maxW) {
    std::vector<std::string> lines;
    if (!f || text.empty()) return lines;
    size_t pos = 0;
    while (pos <= text.size()) {
        size_t nl = text.find('\n', pos);
        std::string para = text.substr(pos, nl == std::string::npos ? std::string::npos : nl - pos);
        if (para.empty()) {
            lines.push_back("");
        } else {
            std::string cur;
            size_t i = 0;
            while (i < para.size()) {
                size_t j = para.find(' ', i);
                std::string word = para.substr(i, j == std::string::npos ? std::string::npos : j - i);
                std::string cand = cur.empty() ? word : cur + " " + word;
                if (f->measure(cand) > maxW && !cur.empty()) {
                    lines.push_back(cur);
                    cur = word;
                } else {
                    cur = cand;
                }
                if (j == std::string::npos) break;
                i = j + 1;
            }
            if (!cur.empty() || para.empty()) lines.push_back(cur);
        }
        if (nl == std::string::npos) break;
        pos = nl + 1;
    }
    return lines;
}

std::string attachmentIconAsset(const std::string& kind) {
    if (kind == "picture") return "mms/ic_attach_picture_holo_light";
    if (kind == "video") return "mms/ic_attach_video_holo_light";
    if (kind == "audio") return "mms/ic_attach_audio_holo_light";
    if (kind == "slideshow") return "mms/ic_attach_slideshow_holo_light";
    return "mms/ic_attach_picture_holo_light";
}

std::string attachmentKindLabel(const std::string& kind) {
    if (kind == "picture") return "Picture";
    if (kind == "video") return "Video";
    if (kind == "audio") return "Audio";
    if (kind == "slideshow") return "Slideshow";
    return "Attachment";
}

std::string pictureAssetFor(const std::string& name) {
    if (name == "nebula.png") return "images/nebula.png";
    if (name == "dawn.png" || name.rfind("IMG_", 0) == 0) return "images/dawn.png";
    if (name == "signal.png") return "images/signal.png";
    if (name == "grid.png") return "images/grid.png";
    if (name == "holo-dusk.png") return "wallpapers/holo-dusk.png";
    if (name == "holo-grid.png") return "wallpapers/holo-grid.png";
    return "";
}

std::string threadSnippet(const SmsMessage& m) {
    if (!trim(m.body).empty()) return m.body;
    if (!m.attachmentKind.empty())
        return "[" + attachmentKindLabel(m.attachmentKind) + "] " + m.attachmentName;
    return "";
}
}  // namespace

void MessagingApp::onResume() {
    int req = shell().requestedThread();
    if (req > 0) {
        openConversation(req);
        return;
    }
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
    compose_.clear();
    attachKind_.clear();
    attachName_.clear();
    attachDetail_.clear();
    attachAsset_.clear();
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
        attachKind_.clear();
        attachName_.clear();
        attachDetail_.clear();
        attachAsset_.clear();
        shell().system().setActiveThread(-1);
        shell().ui().clearFocus();
        shell().ui().hideKeyboard();
        return true;
    }
    return false;
}

void MessagingApp::draw(UI& ui) {
    // AOSP 4.0.4 Mms uses Theme.Holo.Light.DarkActionBar: white/light chat
    // surfaces with a dark action bar in both flowOS themes.
    ui.theme = Theme::holoLightDarkActionBar();
    Canvas& c = ui.c;
    int req = shell().requestedThread();
    if (req > 0 && req != threadId_) openConversation(req);
    switch (screen_) {
        case 1: drawThread(ui); break;
        case 2: drawNewMessage(ui); break;
        default:
            c.clear(Color::hex(0xffffff));
            drawList(ui);
            break;
    }
}

void MessagingApp::drawMessageDetails(const SmsMessage& m, const SmsThread& t) {
    auto& sys = shell().system();
    std::string name = sys.contacts.displayName(t.number);
    bool out = m.direction == SmsDirection::Outgoing;
    bool mms = !m.attachmentKind.empty();
    std::string details;
    details += "Type: " + std::string(mms ? "Multimedia message" : "Text message");
    details += std::string("\n") + (out ? "To: " : "From: ") + name + " <" + prettyNumber(t.number) + ">";
    details += std::string("\n") + (out ? "Sent: " : "Received: ") + aospStamp(m.time, true);
    if (mms) {
        details += "\nPriority: Normal";
        details += "\nMessage size: " + m.attachmentDetail;
        details += "\nAttachment: " + m.attachmentName + " (" +
                   attachmentKindLabel(m.attachmentKind) + ")";
    }
    shell().ui().alert("Message details", details);
}

void MessagingApp::drawList(UI& ui) {
    Canvas& c = ui.c;
    auto& sys = shell().system();
    sys.setActiveThread(-1);
    auto threads = sys.messaging.threadsSorted();
    std::vector<ActionItem> actions;
    ActionItem compose;
    compose.label = "New message";
    compose.asset = "mms/ic_menu_msg_compose_holo_dark";
    compose.action = [this] {
        screen_ = 2;
        newNumber_.clear();
        newFocus_ = true;
        compose_.clear();
        attachKind_.clear();
        attachName_.clear();
        attachDetail_.clear();
        attachAsset_.clear();
        shell().ui().clearFocus();
    };
    actions.push_back(compose);
    if (!threads.empty()) {
        ActionItem more;
        more.icon = Icon::Overflow;
        more.label = "More";
        more.action = [this, &ui] {
            ui.showMenu(620, 144, {
                {Icon::Delete, "Delete all threads", [this, &ui] {
                    ui.confirm("Delete?", "All threads will be deleted.", "Delete", [this] {
                        auto& sys2 = shell().system();
                        auto all = sys2.messaging.threadsSorted();
                        std::vector<int> ids;
                        for (auto* t : all) ids.push_back(t->id);
                        for (int id : ids) {
                            sys2.messaging.deleteThread(id);
                            sys2.notifications.removeByThread(id);
                        }
                    });
                }, true, false}
            });
        };
        actions.push_back(more);
    }
    ui.actionBar(Rect(0, 48, 720, 96), "Messaging", false, actions);

    if (threads.empty()) {
        ui.font(36)->drawCenter(c, "No conversations.", Rect(0, 380, 720, 48),
                                ui.theme.textSecondary);
        return;
    }
    const float rowH = 128;
    float contentH = std::max(1040.f, (float)threads.size() * rowH);
    float y = ui.beginScroll(UI::id("msg.list"), Rect(0, 144, 720, 1040), contentH, 0);
    for (auto* t : threads) {
        Rect row(0, y, 720, rowH);
        // AOSP conversation_item_background: unread #ffffffff, read #ffeeeeee.
        c.fillRect(row, t->unread ? Color::hex(0xffffff) : Color::hex(0xeeeeee));
        bool down = ui.pointer.down && row.contains(ui.pointer.x, ui.pointer.y);
        if (down) c.fillRect(row, ui.theme.rowPressed);

        // 64dp QuickContactBadge avatar (default AOSP contact picture).
        drawImageAsset(c, "mms/ic_contact_picture", Rect(0, y, 128, 128));

        const Contact* ct = sys.contacts.byNumber(t->number);
        std::string name = ct ? ct->name : prettyNumber(t->number);
        std::string date = aospStamp(t->updated, false);
        Font* sf = ui.font(28);
        Font* nf = t->unread ? ui.bold(36) : ui.medium(36);
        float dateW = sf->measure(date);
        float dateX = 700 - dateW;
        float countW = 0;
        std::string countStr;
        if (t->messages.size() > 1) {
            countStr = std::to_string(t->messages.size());
            countW = ui.font(28)->measure(countStr) + 12;
        }
        float nameMax = dateX - 16 - 148 - countW;
        std::string shownName = nf->ellipsize(name, std::max(40.f, nameMax));
        nf->draw(c, shownName, 148, y + 44, Color::hex(0x000000));
        if (!countStr.empty()) {
            float nx = 148 + nf->measure(shownName) + 12;
            ui.font(28)->draw(c, countStr, nx, y + 44, Color::hex(0x333333, 0x66));
        }
        // Right-aligned date (14sp, secondary text).
        sf->draw(c, date, dateX, y + rowH - 26, Color::hex(0x323232));

        const SmsMessage& last = t->messages.empty() ? SmsMessage{} : t->messages.back();
        bool hasAttach = !last.attachmentKind.empty();
        float attachIconW = hasAttach ? 38.f : 0.f;
        if (hasAttach) {
            drawImageAsset(c, "mms/ic_attachment_universal_small",
                           Rect(dateX - 38, y + rowH - 50, 30, 30));
        }
        float subjRight = dateX - attachIconW - 10;
        std::string snippet = t->messages.empty() ? "" : threadSnippet(last);
        Font* subjF = ui.font(28);
        std::string shownSnippet = subjF->ellipsize(snippet, std::max(40.f, subjRight - 148));
        subjF->draw(c, shownSnippet, 148, y + rowH - 26, Color::hex(0x323232));
        // 1dp list_divider_holo_light hairline.
        c.fillRect(Rect(0, y + rowH - 1, 720, 1), Color(0, 0, 0, 32));

        if (ui.tap(UI::id("msg.thread.") + t->id * 71, row)) {
            openConversation(t->id);
        }
        if (ui.longPress(UI::id("msg.thread.") + t->id * 71, row)) {
            int id = t->id;
            std::string nm = name;
            std::string num = t->number;
            ui.showMenu(ui.pointer.x, ui.pointer.y, {
                {Icon::Delete, "Delete thread", [this, &ui, id] {
                    ui.confirm("Delete?", "The entire thread will be deleted.", "Delete", [this, id] {
                        shell().system().messaging.deleteThread(id);
                        shell().system().notifications.removeByThread(id);
                    });
                }, true, false},
                {Icon::Phone, "Call " + nm, [this, num] {
                    shell().callNumber(num);
                }, false, false}
            });
        }
        y += rowH;
    }
    ui.endScroll();
}

bool MessagingApp::sendCurrent(int threadId) {
    auto& sys = shell().system();
    std::string body = trim(compose_);
    if (body.empty() && attachKind_.empty()) return false;
    sys.messaging.send(threadId, body, attachKind_, attachName_, attachDetail_);
    compose_.clear();
    attachKind_.clear();
    attachName_.clear();
    attachDetail_.clear();
    attachAsset_.clear();
    scrollBottom_ = true;
    return true;
}

float MessagingApp::attachmentEditorHeight() const {
    if (attachKind_.empty()) return 0.f;
    return attachKind_ == "picture" ? 270.f : 150.f;
}

void MessagingApp::setAttachment(int which) {
    auto setPic = [this](const std::string& name, const std::string& detail, const std::string& asset) {
        attachKind_ = "picture";
        attachName_ = name;
        attachDetail_ = detail;
        attachAsset_ = asset;
    };
    switch (which) {
        case 0: setPic("nebula.png", "720 × 960 · 412 KB", "images/nebula.png"); break;
        case 1: setPic("IMG_20121116_1042.jpg", "720 × 960 · 842 KB", "images/dawn.png"); break;
        case 2: attachKind_ = "video"; attachName_ = "holo_trailer.mp4";
                attachDetail_ = "0:12 · 480p · 1.8 MB"; attachAsset_.clear(); break;
        case 3: attachKind_ = "video"; attachName_ = "VIDEO_0042.mp4";
                attachDetail_ = "0:06 · 720p · 1.1 MB"; attachAsset_.clear(); break;
        case 4: attachKind_ = "audio"; attachName_ = "Phase Beam.mp3";
                attachDetail_ = "3:34 · 3.1 MB"; attachAsset_.clear(); break;
        case 5: attachKind_ = "audio"; attachName_ = "Recording 004.amr";
                attachDetail_ = "0:08 · 14 KB"; attachAsset_.clear(); break;
        default: attachKind_ = "slideshow"; attachName_ = "Slideshow (3 slides)";
                 attachDetail_ = "3 pictures · 1.1 MB"; attachAsset_.clear(); break;
    }
    attachFocus_ = false;
}

void MessagingApp::showAttachChooser(UI& ui) {
    std::vector<ListDialogItem> items;
    auto add = [&](const char* asset, const char* label, int which) {
        ListDialogItem it;
        it.asset = asset;
        it.label = label;
        it.action = [this, which] { setAttachment(which); };
        items.push_back(it);
    };
    add("mms/ic_attach_picture_holo_light", "Pictures", 0);
    add("mms/ic_attach_capture_picture_holo_light", "Capture picture", 1);
    add("mms/ic_attach_video_holo_light", "Videos", 2);
    add("mms/ic_attach_capture_video_holo_light", "Capture video", 3);
    add("mms/ic_attach_audio_holo_light", "Audio", 4);
    add("mms/ic_attach_capture_audio_holo_light", "Record audio", 5);
    add("mms/ic_attach_slideshow_holo_light", "Slideshow", 6);
    ui.showListDialog("Attach", "mms/ic_dialog_attach", std::move(items));
}

void MessagingApp::drawAttachmentEditor(UI& ui, float y) {
    Canvas& c = ui.c;
    float h = attachmentEditorHeight();
    if (h <= 0) return;
    // AOSP image_attachment_view: a strip above the bottom panel with the
    // picture preview and View / Replace / Remove small buttons.
    c.fillRect(Rect(0, y, 720, h - 2), Color::hex(0xffffff));
    c.fillRect(Rect(0, y + h - 2, 720, 2), Color::hex(0xb0b0b0));
    float btnH = (h - 28) / 3.f;
    auto smallBtn = [&](int idv, float bx, float by, float bw, float bh, const char* label) {
        Rect r(bx, by, bw, bh);
        bool down = ui.pointer.down && r.contains(ui.pointer.x, ui.pointer.y);
        c.gradientV(r, down ? ui.theme.buttonPressedTop : ui.theme.buttonTop,
                    down ? ui.theme.buttonPressedBottom : ui.theme.buttonBottom);
        c.strokeRoundRect(r, 4, down ? ui.theme.buttonPressedBorder : ui.theme.buttonBorder, 2);
        ui.medium(26)->drawCenter(c, label, r, ui.theme.buttonText);
        return ui.tap(idv, r);
    };
    if (attachKind_ == "picture") {
        Rect preview(16, y + 12, 440, h - 26);
        c.fillRect(preview, Color::hex(0x111111));
        holo::Image* ip = nullptr;
        auto it = imageCache_.find(attachAsset_);
        if (it == imageCache_.end()) {
            holo::Image im;
            if (!attachAsset_.empty() && holo::loadImage(shell().assetPath(attachAsset_), im) && im.ok()) {
                auto res = imageCache_.emplace(attachAsset_, std::move(im));
                ip = &res.first->second;
            } else {
                imageCache_.emplace(attachAsset_, holo::Image{});
            }
        } else if (it->second.ok()) {
            ip = &it->second;
        }
        if (ip) {
            float sc = std::min(preview.w / ip->width, preview.h / ip->height);
            float iw = ip->width * sc, ih = ip->height * sc;
            c.blitScaled(ip->pixels.data(), ip->width, ip->height,
                         Rect(preview.x + (preview.w - iw) / 2, preview.y + (preview.h - ih) / 2, iw, ih));
        } else {
            drawImageAsset(c, attachmentIconAsset(attachKind_), Rect(preview.cx() - 48, preview.cy() - 48, 96, 96));
        }
    } else {
        drawImageAsset(c, attachmentIconAsset(attachKind_), Rect(28, y + (h - 80) / 2, 80, 80));
        ui.medium(34)->draw(c, attachName_, 132, y + h / 2 - 2, ui.theme.textPrimary);
        ui.font(26)->draw(c, attachmentKindLabel(attachKind_) + " · " + attachDetail_, 132,
                          y + h / 2 + 34, ui.theme.textSecondary);
    }
    float bx = 484, bw = 216;
    if (smallBtn(UI::id("msg.attach.view"), bx, y + 12, bw, btnH, "View")) {
        if (attachKind_ == "picture") shell().openGallery("flowOS");
        else shell().toast("Playing simulated " + lower(attachmentKindLabel(attachKind_)) + " · " + attachName_);
    }
    if (smallBtn(UI::id("msg.attach.replace"), bx, y + 14 + btnH, bw, btnH, "Replace")) {
        showAttachChooser(ui);
    }
    if (smallBtn(UI::id("msg.attach.remove"), bx, y + 16 + btnH * 2, bw, btnH, "Remove")) {
        attachKind_.clear();
        attachName_.clear();
        attachDetail_.clear();
        attachAsset_.clear();
    }
}

void MessagingApp::composePanel(UI& ui, float viewBottom, bool inThread) {
    Canvas& c = ui.c;
    float editorH = attachmentEditorHeight();
    float panelH = 104;
    float panelTop = viewBottom - panelH;
    float editorTop = panelTop - editorH;
    if (editorH > 0) drawAttachmentEditor(ui, editorTop);
    // AOSP compose_message_activity bottom_panel: white panel, 16sp embedded
    // EditText with black text, 1px horizontal divider and send icon at right.
    c.fillRect(Rect(0, panelTop, 720, 2), Color::hex(0xb0b0b0));
    c.fillRect(Rect(0, panelTop + 2, 720, panelH - 2), Color::hex(0xffffff));
    Rect field(16, panelTop + 10, 720 - 16 - 100, 84);
    bool submit = ui.textFieldPlain(UI::id(inThread ? "msg.compose" : "msg.compose.new"),
                                    field, compose_, "Type message", InputType::Text,
                                    Color(0, 0, 0, 0), Color::hex(0x000000));
    bool hasContent = !trim(compose_).empty() || !attachKind_.empty();
    Rect sendHit(612, panelTop + 4, 104, 96);
    Rect sendIcon(632, panelTop + 20, 64, 64);
    if (!drawImageAsset(c, "mms/ic_send_holo_light", sendIcon)) {
        drawIcon(c, Icon::Send, sendIcon, hasContent ? ui.theme.accent : ui.theme.textDisabled, 2.2f);
    }
    if (!hasContent) {
        // Dim the AOSP grey send icon while there is nothing to send.
        c.fillRect(Rect(sendIcon.x, sendIcon.y, sendIcon.w, sendIcon.h), Color(255, 255, 255, 120));
    }
    bool tapped = ui.tap(UI::id(inThread ? "msg.send" : "msg.send.new"), sendHit);
    if (inThread && (tapped || submit) && threadId_ > 0) {
        if (sendCurrent(threadId_)) {
            if (ui.keyboardOpen()) {
                // Keep focus in the compose field, as ComposeMessageActivity does.
            } else {
                ui.clearFocus();
            }
        }
    }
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
    std::string subtitle = ct ? prettyNumber(t->number) : "";
    if ((int64_t)t->messages.size() != lastMessageCount_) {
        if ((int64_t)t->messages.size() > lastMessageCount_) scrollBottom_ = true;
        lastMessageCount_ = (int64_t)t->messages.size();
    }
    c.fillRect(Rect(0, 144, 720, 1040), Color::hex(0xf1f1f1));  // @color/list_background

    std::vector<ActionItem> actions;
    ActionItem call;
    call.label = "Call";
    call.asset = "mms/ic_menu_call";
    call.action = [this, t] { shell().callNumber(t->number); };
    actions.push_back(call);
    ActionItem attach;
    attach.label = "Attach";
    attach.asset = "mms/ic_menu_attachment";
    attach.action = [this, &ui] { showAttachChooser(ui); };
    actions.push_back(attach);
    ActionItem more;
    more.icon = Icon::Overflow;
    more.label = "More";
    more.action = [this, &ui, name] {
        ui.showMenu(620, 144, {
            {Icon::Delete, "Delete thread", [this, &ui] {
                int id = threadId_;
                ui.confirm("Delete?", "The entire thread will be deleted.", "Delete", [this, id] {
                    shell().system().messaging.deleteThread(id);
                    shell().system().notifications.removeByThread(id);
                    threadId_ = -1;
                    screen_ = 0;
                    shell().system().setActiveThread(-1);
                });
            }, true, false}
        });
    };
    actions.push_back(more);
    ui.actionBar(Rect(0, 48, 720, 96), name, true, actions, [this] {
        screen_ = 0;
        threadId_ = -1;
        shell().system().setActiveThread(-1);
        shell().ui().clearFocus();
        shell().ui().hideKeyboard();
    }, subtitle);

    float viewBottom = ui.keyboardOpen() ? (float)ui.keyboardTop() : 1184.f;
    float editorH = attachmentEditorHeight();
    float panelTop = viewBottom - 104 - editorH;
    float viewportTop = 144;
    Rect viewport(0, viewportTop, 720, std::max(80.f, panelTop - viewportTop + 2));
    Font* mf = ui.font(32);  // 16sp message body
    float lineH = 40;
    float maxBlockW = 592;   // screen width minus the 64dp avatar

    struct Layout {
        const SmsMessage* m;
        float y, rowH, blockW, blockH;
        std::vector<std::string> lines;
        bool hasAttach = false;
        bool picture = false;
        float attachH = 0;
    };
    std::vector<Layout> lays;
    float cy = 8;
    for (auto& m : t->messages) {
        Layout L;
        L.m = &m;
        bool hasText = !trim(m.body).empty();
        L.lines = hasText ? wrapLines(mf, m.body, maxBlockW - 48)
                          : std::vector<std::string>{};
        float textW = 0;
        for (auto& ln : L.lines) textW = std::max(textW, mf->measure(ln));
        float textH = (float)L.lines.size() * lineH;
        L.hasAttach = !m.attachmentKind.empty();
        L.picture = L.hasAttach && m.attachmentKind == "picture";
        if (L.hasAttach) {
            L.attachH = L.picture ? 0.f : 112.f;  // picture height set after image load
            if (L.picture) {
                std::string asset = pictureAssetFor(m.attachmentName);
                auto it = imageCache_.find(asset);
                if (it == imageCache_.end() && !asset.empty()) {
                    holo::Image im;
                    if (holo::loadImage(shell().assetPath(asset), im) && im.ok()) {
                        auto res = imageCache_.emplace(asset, std::move(im));
                        it = res.first;
                    } else {
                        it = imageCache_.emplace(asset, holo::Image{}).first;
                    }
                }
                if (it != imageCache_.end() && it->second.ok()) {
                    float sc = std::min(356.f / it->second.width, 356.f / it->second.height);
                    L.attachH = it->second.height * sc;
                } else {
                    L.attachH = 240.f;
                }
            }
        }
        float dateW = ui.font(28)->measure(m.status == SmsStatus::Sent ? "Sending..." :
                                           aospStamp(m.time, false));
        float indicatorW = (m.direction == SmsDirection::Outgoing && m.status != SmsStatus::Sent) ? 40.f : 0.f;
        float bodyW = hasText ? std::min(maxBlockW, textW + 48) : 0.f;
        float dateRowW = dateW + indicatorW + 48;
        float attachW = L.hasAttach ? std::min(356.f, maxBlockW) : 0.f;
        L.blockW = std::clamp(std::max({bodyW, dateRowW, attachW, 150.f}), 150.f, maxBlockW);
        float yTextOffset = 10.f;
        float dateRowH = 38.f;
        float yBottom = yTextOffset + (hasText ? textH : 0.f) + dateRowH + 16.f +
                        (L.hasAttach ? 14.f + L.attachH + 14.f : 0.f);
        L.blockH = std::max(128.f, yBottom);
        L.rowH = std::max(L.blockH, 128.f) + 2.f;
        L.y = cy;
        lays.push_back(std::move(L));
        cy += lays.back().rowH;
    }
    float contentH = cy + 24;
    int scrollId = UI::id("msg.thread.scroll.") + threadId_ * 97;
    if (scrollBottom_) {
        ui.setScrollOffset(scrollId, std::max(0.f, contentH - viewport.h));
        scrollBottom_ = false;
    }
    float contentY = ui.beginScroll(scrollId, viewport, contentH, 0);
    for (auto& L : lays) {
        const SmsMessage& m = *L.m;
        bool out = m.direction == SmsDirection::Outgoing;
        float y = contentY + L.y;
        float blockH = L.blockH;
        float blockW = L.blockW;
        float blockX = out ? (592.f - blockW) : 128.f;
        Rect block(blockX, y, blockW, blockH);
        Rect avatar = out ? Rect(592, y, 128, 128) : Rect(0, y, 128, 128);
        bool downRow = false;
        // Press highlight on the message block for long-press feedback.
        if (ui.pointer.down && block.contains(ui.pointer.x, ui.pointer.y)) {
            c.fillRect(block, ui.theme.rowPressed);
            downRow = true;
        }
        (void)downRow;
        // Default QuickContactBadge avatar (64dp), then white message block.
        drawImageAsset(c, "mms/ic_contact_picture", avatar);
        c.fillRect(block, Color::hex(0xffffff));
        // 1px #cccccc message-block border, omitting the divot notch on the
        // avatar-facing edge (12dp corner offset, 16dp divot height).
        const Color border = Color::hex(0xcccccc);
        float closeOff = 24, divotH = 32, divotW = 12;
        c.fillRect(Rect(block.x, block.y, block.w, 1), border);
        c.fillRect(Rect(block.x, block.bottom() - 1, block.w, 1), border);
        if (!out) {
            c.fillRect(Rect(block.right() - 1, block.y, 1, block.h), border);
            c.fillRect(Rect(block.x, block.y, 1, closeOff), border);
            c.fillRect(Rect(block.x, block.y + closeOff + divotH, 1,
                            std::max(0.f, block.h - closeOff - divotH)), border);
            drawImageAsset(c, "mms/msg_bubble_left",
                           Rect(block.x - divotW, block.y + closeOff, divotW, divotH));
        } else {
            c.fillRect(Rect(block.x, block.y, 1, block.h), border);
            c.fillRect(Rect(block.right() - 1, block.y, 1, closeOff), border);
            c.fillRect(Rect(block.right() - 1, block.y + closeOff + divotH, 1,
                            std::max(0.f, block.h - closeOff - divotH)), border);
            drawImageAsset(c, "mms/msg_bubble_right",
                           Rect(block.right(), block.y + closeOff, divotW, divotH));
        }
        // Body text: 16sp black, 12dp side padding, 5dp top padding.
        float textTop = block.y + 10;
        float lineY = textTop;
        for (auto& ln : L.lines) {
            float lw = mf->measure(ln);
            float lx = out ? (block.right() - 24 - lw) : (block.x + 24);
            mf->draw(c, ln, lx, lineY + 26, Color::hex(0x000000));
            lineY += lineH;
        }
        float dateRowY = textTop + (float)L.lines.size() * lineH + 2;
        bool sending = out && m.status == SmsStatus::Sent;
        std::string dateStr = sending ? "Sending..." :
                              (m.status == SmsStatus::Failed ? "Failed" : aospStamp(m.time, false));
        Font* df = ui.font(28);
        float dateW = df->measure(dateStr);
        float dateBaseline = dateRowY + 28;
        float dateX = out ? (block.right() - 24 - dateW) : (block.x + 24);
        df->draw(c, dateStr, dateX, dateBaseline, Color::hex(0xcccccc));
        if (out && !sending) {
            const char* iconAsset = nullptr;
            if (m.status == SmsStatus::Failed) iconAsset = "mms/ic_list_alert_sms_failed";
            else if (!m.attachmentKind.empty()) iconAsset = "mms/ic_sms_mms_details";
            else iconAsset = "mms/ic_sms_mms_delivered";
            drawImageAsset(c, iconAsset, Rect(dateX - 6 - 32, dateRowY + 2, 32, 32));
        }
        // MMS attachment preview (image below the body/date row, max 178dp).
        if (L.hasAttach) {
            float ay = dateRowY + 38 + 14;
            if (L.picture) {
                std::string asset = pictureAssetFor(m.attachmentName);
                auto it = imageCache_.find(asset);
                float ah = L.attachH;
                if (it != imageCache_.end() && it->second.ok()) {
                    const auto& im = it->second;
                    float sc = std::min(356.f / im.width, 356.f / im.height);
                    float iw = im.width * sc, ih = im.height * sc;
                    Rect ir(block.x + (blockW - iw) / 2, ay, iw, ih);
                    c.blitScaled(im.pixels.data(), im.width, im.height, ir);
                    c.strokeRect(ir, Color(0, 0, 0, 40), 1);
                } else {
                    Rect ir(block.x + (blockW - 300) / 2, ay, 300, ah);
                    c.fillRect(ir, Color::hex(0xeeeeee));
                    drawImageAsset(c, "mms/ic_attach_picture_holo_light",
                                   Rect(ir.cx() - 32, ir.cy() - 32, 64, 64));
                    ui.font(24)->drawCenter(c, m.attachmentName, ir, ui.theme.textSecondary);
                }
            } else {
                Rect card(block.x + 12, ay, std::min(356.f, blockW - 24), 112);
                c.fillRect(card, Color::hex(0xf4f4f4));
                c.strokeRect(card, Color(0, 0, 0, 32), 1);
                drawImageAsset(c, attachmentIconAsset(m.attachmentKind),
                               Rect(card.x + 16, card.cy() - 32, 64, 64));
                ui.medium(32)->draw(c, m.attachmentName, card.x + 96, card.y + 48, Color::hex(0x000000));
                ui.font(26)->draw(c, attachmentKindLabel(m.attachmentKind) + " · " + m.attachmentDetail,
                                  card.x + 96, card.y + 84, Color::hex(0x323232));
            }
        }
        int msgId = m.id;
        Rect hit = block;
        if (ui.longPress(UI::id("msg.bubble.") + msgId * 101, hit)) {
            // Copy the message: an incoming auto-reply can reallocate the
            // thread's message vector while the popup menu is open.
            SmsMessage copy = m;
            int tid = threadId_;
            ui.showMenu(ui.pointer.x, ui.pointer.y, {
                {Icon::Info, "View details", [this, copy, tid] {
                    auto* th = shell().system().messaging.thread(tid);
                    if (th) drawMessageDetails(copy, *th);
                }, false, false},
                {Icon::Delete, "Delete", [this, &ui, msgId] {
                    ui.confirm("Delete?", "The message will be deleted.", "Delete", [this, msgId] {
                        shell().system().messaging.deleteMessage(threadId_, msgId);
                        scrollBottom_ = true;
                    });
                }, true, false}
            });
        }
    }
    ui.endScroll();
    composePanel(ui, viewBottom, true);
}

void MessagingApp::drawNewMessage(UI& ui) {
    Canvas& c = ui.c;
    auto& sys = shell().system();
    c.fillRect(Rect(0, 144, 720, 1040), Color::hex(0xf1f1f1));
    ui.actionBar(Rect(0, 48, 720, 96), "New message", true, {}, [this] {
        screen_ = 0;
        newNumber_.clear();
        shell().ui().clearFocus();
        shell().ui().hideKeyboard();
    });
    // AOSP recipients_editor: a single "To" EditText above the compose body.
    c.fillRect(Rect(0, 144, 720, 106), Color::hex(0xffffff));
    c.fillRect(Rect(0, 249, 720, 1), Color::hex(0xb0b0b0));
    Rect field(20, 152, 680, 88);
    bool submit = ui.textField(UI::id("msg.new.number"), field, newNumber_, "To", InputType::Phone);
    auto contacts = sys.contacts.sorted();
    std::string q = trim(newNumber_);
    std::string qDigits = normalizeNumber(q);
    std::vector<const Contact*> filtered;
    for (auto* ct : contacts) {
        if (q.empty()) { filtered.push_back(ct); continue; }
        if (lower(ct->name).find(lower(q)) != std::string::npos ||
            (!qDigits.empty() && normalizeNumber(ct->number).find(qDigits) != std::string::npos))
            filtered.push_back(ct);
    }
    if (submit && !q.empty()) {
        int id = sys.messaging.openThread(q);
        newNumber_.clear();
        openConversation(id);
        return;
    }
    bool exact = false;
    for (auto* ct : filtered) if (sameNumber(ct->number, q) || lower(ct->name) == lower(q)) exact = true;
    struct Row { std::string title, sub, number; };
    std::vector<Row> rows;
    if (!q.empty() && !exact && !qDigits.empty())
        rows.push_back({prettyNumber(q), "Send to this number", q});
    for (auto* ct : filtered) rows.push_back({ct->name, prettyNumber(ct->number), ct->number});
    if (rows.empty()) {
        ui.font(36)->drawCenter(c, "No contacts", Rect(0, 380, 720, 48), ui.theme.textSecondary);
        return;
    }
    float contentH = std::max(930.f, (float)rows.size() * 120.f);
    float y = ui.beginScroll(UI::id("msg.new.contacts"), Rect(0, 250, 720, 934), contentH, 0);
    std::string chosenNumber;
    for (size_t i = 0; i < rows.size(); i++) {
        Rect row(0, y, 720, 120);
        c.fillRect(row, Color::hex(0xffffff));
        bool down = ui.pointer.down && row.contains(ui.pointer.x, ui.pointer.y);
        if (down) c.fillRect(row, ui.theme.rowPressed);
        drawImageAsset(c, "mms/ic_contact_picture", Rect(12, y + 8, 104, 104));
        ui.font(36)->draw(c, ui.font(36)->ellipsize(rows[i].title, 540), 136, y + 52,
                          Color::hex(0x000000));
        ui.font(28)->draw(c, rows[i].sub, 136, y + 88, Color::hex(0x323232));
        c.fillRect(Rect(0, y + 119, 720, 1), Color(0, 0, 0, 32));
        if (ui.tap(UI::id("msg.new.contact.") + (int)i * 61, row)) {
            chosenNumber = rows[i].number;
            break;
        }
        y += 120;
    }
    ui.endScroll();
    if (!chosenNumber.empty()) {
        int id = sys.messaging.openThread(chosenNumber);
        newNumber_.clear();
        openConversation(id);
    }
}

}  // namespace flowos
