#include "ui.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <ctime>

using namespace holo;

namespace flowos {
namespace {
constexpr float kKeyboardHeight = 392;
constexpr int64_t kLongPressMs = 560;

std::string upperAscii(std::string s) {
    for (char& c : s) if (c >= 'a' && c <= 'z') c = (char)(c - 'a' + 'A');
    return s;
}

std::vector<std::string> wrapText(Font* font, const std::string& text, float maxWidth,
                                  std::vector<float>* widths = nullptr) {
    std::vector<std::string> lines;
    if (!font) { lines.push_back(text); return lines; }
    std::string line;
    auto flush = [&]() {
        lines.push_back(line);
        if (widths) widths->push_back(font->measure(line));
        line.clear();
    };
    size_t i = 0;
    while (i < text.size()) {
        if (text[i] == '\n') { flush(); i++; continue; }
        size_t j = i;
        while (j < text.size() && text[j] != ' ' && text[j] != '\n') j++;
        std::string word = text.substr(i, j - i);
        std::string candidate = line.empty() ? word : line + " " + word;
        if (font->measure(candidate) > maxWidth && !line.empty()) {
            flush();
            line = word;
        } else {
            line = candidate;
        }
        if (j < text.size() && text[j] == '\n') { flush(); }
        i = j;
        while (i < text.size() && text[i] == ' ') i++;
        if (i < text.size() && text[i] == '\n') { flush(); i++; }
    }
    if (!line.empty() || lines.empty()) flush();
    return lines;
}
}  // namespace

void UI::begin(Canvas& canvas, Fonts& f, Theme th, System& system, const PlatformInput& input,
               int64_t steadyMs, int64_t epochMs) {
    frameTimeMs = now == 0 ? 16 : std::max<int64_t>(1, steadyMs - now);
    now = steadyMs;
    epoch = epochMs;
    frame++;
    fonts = &f;
    theme = th;
    sys = &system;
    screenW = canvas.width();
    screenH = canvas.height();

    float px = (float)input.x, py = (float)input.y;
    // Per-frame click consumption. It is set when a widget claims a press or
    // release, and must be reset every frame so the matching widget can
    // activate on the release event.
    tapConsumed_ = false;
    if (!hadPointer_) { prevX_ = px; prevY_ = py; hadPointer_ = true; }
    pointer.dx = px - prevX_;
    pointer.dy = py - prevY_;
    pointer.x = px;
    pointer.y = py;
    pointer.pressed = input.pressed;
    pointer.released = input.released;
    pointer.down = input.down;
    if (input.pressed) {
        pointer.downX = px;
        pointer.downY = py;
        pointer.downAt = now;
        pointer.dragging = false;
        activeId_ = 0;
        longPressFired_ = false;
        tapConsumed_ = false;
        tapSuppressed_ = false;
        scrollMoved_ = false;
    }
    if (pointer.down && (std::abs(pointer.x - pointer.downX) > 10 ||
                         std::abs(pointer.y - pointer.downY) > 10)) {
        pointer.dragging = true;
    }
    if (input.released) {
        pointer.releaseX = px;
        pointer.releaseY = py;
        if (scrollMoved_) tapSuppressed_ = true;
    }
    prevX_ = px;
    prevY_ = py;

    // Clicking outside the focused field dismisses the keyboard.
    if (pointer.pressed && focusText_ && keyboardOpen_ &&
        !focusRect_.contains(pointer.x, pointer.y) && pointer.y < keyboardTop()) {
        clearFocus();
    }

    // Apply soft-keyboard keys queued last frame, then physical keys.
    if (focusText_) {
        if (softBackspace_) applyBackspace();
        softBackspace_ = false;
        if (!softQueue_.empty()) {
            for (char c : softQueue_) applyTypedText(c);
            softQueue_.clear();
        }
        if (softEnter_) { applyEnter(); softEnter_ = false; }
        if (input.text == '\b') applyBackspace();
        else if (input.text == '\n') applyEnter();
        else if (input.text && input.text != '\t') applyTypedText(input.text);
    } else {
        softQueue_.clear();
        softBackspace_ = false;
        softEnter_ = false;
    }
    if (!focusText_) keyboardOpen_ = false;
}

void UI::endFrame() {
    focusJustSet_ = false;
}

Font* UI::font(int size) const { return fonts ? fonts->get(Face::Regular, size) : nullptr; }
Font* UI::medium(int size) const { return fonts ? fonts->get(Face::Medium, size) : nullptr; }
Font* UI::bold(int size) const { return fonts ? fonts->get(Face::Bold, size) : nullptr; }
Font* UI::light(int size) const { return fonts ? fonts->get(Face::Light, size) : nullptr; }
Font* UI::thin(int size) const { return fonts ? fonts->get(Face::Thin, size) : nullptr; }

int UI::id(const char* tag) {
    uint32_t h = 2166136261u;
    while (*tag) { h ^= (uint8_t)*tag++; h *= 16777619u; }
    return (int)(h & 0x7fffffff);
}
int UI::id(const std::string& tag) { return id(tag.c_str()); }

void UI::focusText(int id, std::string* text, InputType type, const Rect& fieldRect, bool openKb) {
    focusId_ = id;
    focusText_ = text;
    focusCursor_ = text ? (int)text->size() : 0;
    focusRect_ = fieldRect;
    keyboardType_ = type;
    keyboardOpen_ = openKb;
    focusJustSet_ = true;
    tapConsumed_ = true;
}

void UI::clearFocus() {
    focusText_ = nullptr;
    focusId_ = -1;
    focusCursor_ = 0;
    keyboardOpen_ = false;
    softQueue_.clear();
    softBackspace_ = false;
    softEnter_ = false;
    softSubmitId_ = -1;
}

void UI::setSoftKeyboard(bool open, InputType type) {
    keyboardOpen_ = open;
    keyboardType_ = type;
    if (!open) softQueue_.clear();
}

void UI::hideKeyboard() {
    keyboardOpen_ = false;
    softQueue_.clear();
}

int UI::keyboardTop() const { return (int)(screenH - Metrics::navBar - kKeyboardHeight); }

void UI::applyTypedText(char ch) {
    if (!focusText_) return;
    focusCursor_ = std::clamp(focusCursor_, 0, (int)focusText_->size());
    focusText_->insert(focusText_->begin() + focusCursor_, ch);
    focusCursor_++;
}

void UI::applyBackspace() {
    if (!focusText_ || focusCursor_ <= 0) return;
    focusCursor_ = std::min(focusCursor_, (int)focusText_->size());
    int pos = focusCursor_ - 1;
    while (pos > 0 && (((unsigned char)(*focusText_)[pos]) & 0xc0) == 0x80) pos--;
    focusText_->erase(focusText_->begin() + pos, focusText_->begin() + focusCursor_);
    focusCursor_ = pos;
}

void UI::applyEnter() {
    if (!focusText_) return;
    softSubmitId_ = focusId_;
}

void UI::ensureFocusVisible() {}

bool UI::pressedIn(const Rect& r) const {
    return appInputEnabled && pointer.pressed && r.contains(pointer.x, pointer.y) &&
           (!keyboardOpen_ || pointer.y < keyboardTop());
}
bool UI::releasedIn(const Rect& r) const {
    return appInputEnabled && pointer.released && r.contains(pointer.x, pointer.y) &&
           (!keyboardOpen_ || pointer.y < keyboardTop());
}
bool UI::hover(const Rect& r) const {
    return appInputEnabled && r.contains(pointer.x, pointer.y) &&
           (!keyboardOpen_ || pointer.y < keyboardTop());
}

bool UI::tap(int id, const Rect& r) {
    if (!appInputEnabled || tapSuppressed_ || tapConsumed_) return false;
    if (keyboardOpen_ && pointer.y >= keyboardTop()) return false;
    bool inside = r.contains(pointer.x, pointer.y);
    if (pointer.pressed) {
        if (inside) {
            activeId_ = id;
            tapConsumed_ = true;
            if (pointer.released && !pointer.dragging) return true;
        }
        return false;
    }
    if (pointer.released) {
        if (activeId_ == id && inside && !pointer.dragging && !longPressFired_ && !tapSuppressed_) {
            activeId_ = 0;
            tapConsumed_ = true;
            return true;
        }
        if (activeId_ == id) activeId_ = 0;
    }
    return false;
}

bool UI::overlayTap(int id, const Rect& r) {
    if (tapSuppressed_ || tapConsumed_) return false;
    bool inside = r.contains(pointer.x, pointer.y);
    if (pointer.pressed) {
        if (inside) {
            activeId_ = id;
            tapConsumed_ = true;
            if (pointer.released && !pointer.dragging) return true;
        }
        return false;
    }
    if (pointer.released) {
        if (activeId_ == id && inside && !pointer.dragging && !tapSuppressed_) {
            activeId_ = 0;
            tapConsumed_ = true;
            return true;
        }
        if (activeId_ == id) activeId_ = 0;
    }
    return false;
}

bool UI::longPress(int id, const Rect& r) {
    if (!appInputEnabled) return false;
    if (keyboardOpen_ && pointer.y >= keyboardTop()) return false;
    if (pointer.pressed && r.contains(pointer.x, pointer.y) && activeId_ == 0) {
        activeId_ = id;
        tapConsumed_ = true;
    }
    if (pointer.down && activeId_ == id && !pointer.dragging && !longPressFired_ &&
        now - pointer.downAt >= kLongPressMs) {
        longPressFired_ = true;
        return true;
    }
    return false;
}

void UI::actionBar(const Rect& bar, const std::string& title, bool showUp,
                   const std::vector<ActionItem>& actions, std::function<void()> onUp,
                   const std::string& subtitle) {
    // Holo action bars: dark uses #222222 with the 1dp #2d2d2d top highlight
    // and 1.5dp holo_blue_light divider (Widget.Holo.ActionBar); Holo Light
    // uses ab_solid_light_holo #dddddd -> #d2d2d2 with a soft drop shadow.
    // Theme.Holo.Light.DarkActionBar keeps the dark bar over light content.
    const bool darkBar = theme.dark || theme.darkActionBar;
    const Color actionIcon = darkBar ? Color(255, 255, 255, 128) : Color(0, 0, 0, 96);
    // AOSP xhdpi action icons are pre-authored white at ~60% alpha (or grey/black
    // for light bars); tinted reproductions use the same effective alpha.
    const Color assetTint = darkBar ? Color(255, 255, 255, 255)
                                    : Color(0, 0, 0, 170);
    if (darkBar) {
        c.fillRect(bar, theme.actionBar);
        c.fillRect(Rect(bar.x, bar.y, bar.w, 2), Color::hex(0x2d2d2d));
    } else {
        c.fillRect(bar, theme.actionBar);
        c.fillRect(Rect(bar.x, bar.y, bar.w, 2), theme.actionBarTop);
        c.fillRect(Rect(bar.x, bar.bottom() - 6, bar.w, 6), theme.actionBarBottom);
        for (int i = 0; i < 6; i++) {
            float t = 1.f - i / 6.f;
            c.fillRect(Rect(bar.x, bar.bottom() + i, bar.w, 1),
                       Color(0, 0, 0, (uint8_t)(55 * t * t)));
        }
    }
    float titleX = 28;
    if (showUp) {
        Rect up(8, bar.y + 12, 76, bar.h - 24);
        Rect ib(up.x + 22, up.cy() - 16, 32, 32);
        if (!drawImageAsset(c, darkBar ? "action/back_dark" : "action/back_light", ib))
            drawIcon(c, Icon::Back, Rect(up.x + 22, up.cy() - 17, 34, 34), actionIcon, 3.2f);
        if (tap(id("actionbar.up"), up) && onUp) onUp();
        titleX = 70;
    }
    const float actionW = 84;
    const float titleW = bar.w - titleX - 24 - actions.size() * actionW;
    if (!subtitle.empty()) {
        // ActionBar title (18sp) + subtitle (14sp) stacked, as in ComposeMessageActivity.
        Font* tf = medium(36);
        Font* sf = font(28);
        if (tf) tf->drawLeftCenter(c, tf->ellipsize(title, titleW), titleX,
                                   Rect(bar.x, bar.y - 4, bar.w, bar.h), theme.actionBarText);
        if (sf) sf->drawLeftCenter(c, sf->ellipsize(subtitle, titleW), titleX,
                                   Rect(bar.x, bar.y + 32, bar.w, bar.h - 4),
                                   theme.actionBarTextSecondary);
    } else {
        Font* f = medium(36);
        if (f) {
            f->drawLeftCenter(c, f->ellipsize(title, titleW), titleX, bar, theme.actionBarText);
        }
    }
    float rx = bar.right() - 8;
    std::function<void()> triggered;
    int actionIdx = 0;
    for (auto it = actions.rbegin(); it != actions.rend(); ++it, ++actionIdx) {
        Rect box(rx - actionW, bar.y + 10, actionW, bar.h - 20);
        bool hit = false;
        int hitId = id("actionbar.action") + (int)(rx * 31 + 7 + actionIdx * 17);
        if (!it->asset.empty()) {
            bool isDown = pointer.down && box.contains(pointer.x, pointer.y) && appInputEnabled;
            if (isDown) {
                float rad = std::min(box.w, box.h) * 0.5f;
                c.fillCircle(box.cx(), box.cy(), rad * 0.92f, theme.accent.withAlpha(38));
            }
            Rect ib(box.cx() - 32, box.cy() - 32, 64, 64);
            if (!drawImageAsset(c, it->asset, ib)) {
                if (it->icon != Icon::None) drawIcon(c, it->icon, box.inset(17), actionIcon, 2.6f);
            }
            hit = tap(hitId, box);
        } else if (it->icon == Icon::Overflow) {
            Rect ib(box.cx() - 32, box.cy() - 32, 64, 64);
            if (!drawImageAsset(c, darkBar ? "action/overflow_dark" : "action/overflow_light", ib))
                drawIcon(c, Icon::Overflow, box.inset(17), actionIcon, 2.6f);
            hit = tap(hitId, box);
        } else if (it->icon != Icon::None) {
            Color col = it->enabled ? actionIcon : actionIcon.withAlpha(55);
            const char* asset = nullptr;
            switch (it->icon) {
                case Icon::Search: asset = "search"; break;
                case Icon::Add: asset = "add"; break;
                case Icon::Delete: asset = "delete"; break;
                case Icon::Edit: asset = "edit"; break;
                case Icon::Refresh: asset = "refresh"; break;
                case Icon::History: asset = "history"; break;
                case Icon::Info: asset = "info"; break;
                case Icon::Phone: asset = "call"; break;
                case Icon::Close: asset = "close"; break;
                default: break;
            }
            if (asset) {
                bool isDown = pointer.down && box.contains(pointer.x, pointer.y) && appInputEnabled;
                if (isDown) {
                    float rad = std::min(box.w, box.h) * 0.5f;
                    c.fillCircle(box.cx(), box.cy(), rad * 0.92f, theme.accent.withAlpha(38));
                }
                Rect ib(box.cx() - 32, box.cy() - 32, 64, 64);
                if (!drawImageAssetTinted(c, std::string("action/") + asset, ib,
                                          it->enabled ? assetTint
                                                      : (darkBar ? Color(255, 255, 255, 80)
                                                                 : Color(0, 0, 0, 60)))) {
                    drawIcon(c, it->icon, box.inset(17), col, 2.6f);
                }
                hit = tap(hitId, box);
            } else {
                hit = iconButton(hitId, box, it->icon, col, 2.6f);
            }
        } else if (!it->label.empty()) {
            Rect lab(rx - 170, bar.y, 160, bar.h);
            medium(28)->drawRightCenter(c, it->label, lab.right(), lab,
                                        it->enabled ? theme.actionBarText
                                                    : theme.actionBarTextSecondary);
            hit = tap(hitId, lab);
        }
        if (hit && it->enabled && it->action) triggered = it->action;
        rx -= actionW;
    }
    if (darkBar)
        c.fillRect(Rect(bar.x, bar.bottom() - 3, bar.w, 3), theme.actionBarBorder);
    if (triggered) triggered();
}

bool UI::tabBar(const Rect& bar, const std::vector<std::string>& labels, int& selected) {
    // AOSP stacked action-bar tabs (48dp = 96px row, ab_stacked_solid_dark_holo
    // #111111 with #1d1d1d top highlight), tab_indicator_text #ffffff selected /
    // #808080 unselected, full-width 3dp holo_blue_light selected indicator and
    // 1dp vertical dividers between tabs.
    c.fillRect(bar, Color::hex(0x111111));
    c.fillRect(Rect(bar.x, bar.y, bar.w, 2), Color::hex(0x1d1d1d));
    bool changed = false;
    float slot = bar.w / std::max<size_t>(1, labels.size());
    for (size_t i = 0; i < labels.size(); i++) {
        Rect r(bar.x + i * slot, bar.y, slot, bar.h);
        bool sel = (int)i == selected;
        if (i > 0)
            c.fillRect(Rect(r.x, r.y + 20, 1, r.h - 40), theme.divider);
        bold(24)->drawCenter(c, upperAscii(labels[i]), r,
                             sel ? Color::hex(0xffffff) : Color::hex(0x808080));
        if (tap(id("tab.") + (int)i * 977, r) && selected != (int)i) { selected = (int)i; changed = true; }
        if (sel) c.fillRect(Rect(r.x, bar.bottom() - 6, r.w, 6), theme.accent);
    }
    return changed;
}

bool UI::iconButton(int idv, const Rect& box, Icon icon, Color color, float stroke, bool circularPress) {
    bool isDown = pointer.down && box.contains(pointer.x, pointer.y) && appInputEnabled;
    if (isDown && circularPress) {
        float rad = std::min(box.w, box.h) * 0.5f;
        c.fillCircle(box.cx(), box.cy(), rad * 0.92f, theme.accent.withAlpha(38));
    }
    float inset = std::min(box.w, box.h) * 0.22f;
    drawIcon(c, icon, Rect(box.x + inset, box.y + inset, box.w - inset * 2, box.h - inset * 2),
             color, stroke);
    return tap(idv, box);
}

bool UI::button(int idv, const Rect& box, const std::string& label, ButtonStyle style, bool enabled) {
    // AOSP Widget.Holo.Button: 2dp rounded grey gradient normally, Holo blue
    // fill while pressed (btn_default_pressed_holo_dark/light). Primary and
    // Normal share the Holo default appearance; Flat is a borderless text button.
    bool down = enabled && pointer.down && box.contains(pointer.x, pointer.y) && appInputEnabled;
    Color top = theme.buttonTop, bottom = theme.buttonBottom, border = theme.buttonBorder;
    Color text = theme.buttonText;
    if (style == ButtonStyle::Danger) {
        top = Color::hex(0xff5a5a); bottom = Color::hex(0xcc0000); border = Color::hex(0xff9a9a);
        text = Color::hex(0xffffff);
    } else if (style == ButtonStyle::Flat) {
        top = bottom = Color(0, 0, 0, 0); border = Color(0, 0, 0, 0);
        text = enabled ? theme.accent : theme.textDisabled;
    }
    if (down) {
        top = theme.buttonPressedTop;
        bottom = theme.buttonPressedBottom;
        border = theme.buttonPressedBorder;
    }
    if (!enabled) { top = theme.buttonDisabled; bottom = theme.buttonDisabled; border = theme.divider; text = theme.textDisabled; }
    if (style == ButtonStyle::Flat) {
        if (down) c.fillRect(box, theme.rowPressed);
    } else {
        c.gradientV(box, top, bottom);
        c.strokeRoundRect(box, 4, border, 2);
        c.fillRect(Rect(box.x + 3, box.y + 2, box.w - 6, 1),
                   Color(255, 255, 255, theme.dark ? 38 : 95));
    }
    Font* f = medium(28);
    if (f) f->drawCenter(c, label, box, text);
    return enabled && tap(idv, box);
}

bool UI::listItem(int idv, const Rect& row, Icon icon, const std::string& title,
                  const std::string& subtitle, bool chevron, bool selected) {
    bool down = pointer.down && row.contains(pointer.x, pointer.y) && appInputEnabled;
    if (selected) c.fillRect(row, theme.rowSelected);
    else if (down) c.fillRect(row, theme.rowPressed);
    float tx = row.x + Metrics::gutter;
    if (icon != Icon::None) {
        drawIcon(c, icon, Rect(row.x + 30, row.cy() - 26, 52, 52), theme.textSecondary);
        tx = row.x + 108;
    }
    float rightSpace = chevron ? 74 : 24;
    if (subtitle.empty()) {
        font(34)->draw(c, font(34)->ellipsize(title, row.w - tx - rightSpace),
                       tx, row.cy() + 11, theme.textPrimary);
    } else {
        font(34)->draw(c, font(34)->ellipsize(title, row.w - tx - rightSpace),
                       tx, row.y + 46, theme.textPrimary);
        font(27)->draw(c, font(27)->ellipsize(subtitle, row.w - tx - rightSpace),
                       tx, row.y + 79, theme.textSecondary);
    }
    if (chevron)
        drawIcon(c, Icon::ChevronRight, Rect(row.right() - 58, row.cy() - 16, 32, 32),
                 theme.textSecondary, 2);
    if (tap(idv, row)) return true;
    if (longPress(idv, row)) return true;
    return false;
}

bool UI::switchControl(int idv, const Rect& box, bool& value, bool enabled) {
    // AOSP 4.0 Holo switch_holo_dark/light: a 2dp-radius track with the
    // slanted parallelogram thumb (switch_thumb_holo, 0099cc when activated).
    Color track = theme.dark ? Color(0x33, 0x33, 0x33, enabled ? 153 : 80)
                             : Color(0x99, 0x99, 0x99, enabled ? 77 : 45);
    Rect tr(box.x, box.y + 5, box.w, box.h - 10);
    c.fillRoundRect(tr, 3, track);
    c.strokeRoundRect(tr, 3, Color(0, 0, 0, theme.dark ? 150 : 55), 1);
    Font* f = bold(18);
    if (f) {
        const Color textCol = theme.textSecondary;
        if (value) f->draw(c, "ON", box.x + 18, box.cy() + 6, textCol);
        else f->draw(c, "OFF", box.right() - 18 - f->measure("OFF"), box.cy() + 6, textCol);
    }
    const float thumbW = box.w * 0.56f;
    const float skew = (box.h - 6) * 0.27f;
    const float x = value ? box.right() - thumbW : box.x;
    const float top = box.y + 5, bot = box.bottom() - 1;
    const Color thumb = !enabled ? Color(0x55, 0x55, 0x55, 90)
                       : value ? Color(0x00, 0x99, 0xcc, 204)
                               : (theme.dark ? Color(0x55, 0x55, 0x55, 179)
                                             : Color(0x55, 0x55, 0x55, 77));
    auto quad = [&](float ax, float ay, float bx, float by, float cx, float cy,
                    float dx, float dy, Color col) {
        c.fillTriangle(ax, ay, bx, by, cx, cy, col);
        c.fillTriangle(ax, ay, cx, cy, dx, dy, col);
    };
    const float bottomW = thumbW - skew;
    quad(x + skew - 1, top, x + thumbW + 1, top, x + bottomW + 1, bot, x - 1, bot,
         Color(0, 0, 0, 130));
    quad(x + skew, top + 1, x + thumbW, top + 1, x + bottomW, bot - 1, x, bot - 1, thumb);
    c.fillRect(Rect(x + skew + 3, top + 2, bottomW - 4, 2),
               Color(255, 255, 255, theme.dark ? 22 : 65));
    if (enabled && tap(idv, box)) { value = !value; return true; }
    return false;
}

bool UI::checkbox(int idv, const Rect& boxv, bool& value, bool enabled) {
    // btn_check_holo_dark/light: grey square outline off, Holo blue tick on.
    const float side = std::min(boxv.w, boxv.h);
    Rect box(boxv.x + (boxv.w - side) * 0.5f, boxv.y + (boxv.h - side) * 0.5f, side, side);
    Rect frame = box.inset(side * 0.14f);
    if (value) {
        c.strokeRect(frame, theme.accent.withAlpha(enabled ? 34 : 18), 2);
        drawIcon(c, Icon::Check, box.inset(side * 0.04f),
                 enabled ? theme.accent : theme.textDisabled, side * 0.12f);
    } else {
        Color outline = theme.dark ? Color(0xcc, 0xcc, 0xcc, enabled ? 150 : 60)
                                   : Color(0x33, 0x33, 0x33, enabled ? 140 : 55);
        c.strokeRect(frame, outline, std::max(2.f, side * 0.065f));
    }
    if (enabled && tap(idv, box)) { value = !value; return true; }
    return false;
}

bool UI::radio(int idv, const Rect& boxv, bool& value, bool enabled) {
    // btn_radio_holo_dark/light: 32dp ring; selected ring and centre in accent.
    const float side = std::min(boxv.w, boxv.h);
    Rect box(boxv.x + (boxv.w - side) * 0.5f, boxv.y + (boxv.h - side) * 0.5f, side, side);
    const float r = side * 0.42f;
    const Color ring = value ? (enabled ? theme.accent : theme.textDisabled)
                             : (theme.dark ? Color(0xcc, 0xcc, 0xcc, enabled ? 160 : 60)
                                           : Color(0x33, 0x33, 0x33, enabled ? 150 : 55));
    c.strokeCircle(box.cx(), box.cy(), r, ring, std::max(2.f, side * 0.065f));
    if (value) c.fillCircle(box.cx(), box.cy(), side * 0.22f,
                            enabled ? theme.accent : theme.textDisabled);
    if (enabled && tap(idv, box)) { value = true; return true; }
    return false;
}

bool UI::slider(int idv, const Rect& box, int& value, int min, int max) {
    Rect hit(box.x - 18, box.y - 20, box.w + 36, box.h + 40);
    if (pointer.pressed && hit.contains(pointer.x, pointer.y) && appInputEnabled) activeId_ = idv;
    bool changed = false;
    if (pointer.down && activeId_ == idv) {
        float t = std::clamp((pointer.x - box.x) / std::max(1.f, box.w), 0.f, 1.f);
        value = min + (int)std::round(t * (max - min));
        changed = true;
    }
    if (pointer.released && activeId_ == idv) activeId_ = 0;
    float t = (max == min) ? 0.f : (value - min) / (float)(max - min);
    // AOSP scrubber_track_holo_* (2px translucent line) and
    // scrubber_progress_horizontal_holo_* (3dp holo_blue_light line).
    c.fillRect(Rect(box.x, box.cy() - 1, box.w, 2),
               theme.dark ? Color(102, 102, 102, 128) : Color(0, 0, 0, 64));
    c.fillRect(Rect(box.x, box.cy() - 2, box.w * t, 4), theme.accent);
    float knob = box.x + box.w * t;
    const bool active = pointer.down && activeId_ == idv;
    if (active) {
        // scrubber_control_pressed_holo: solid cyan rim, 40% inner fill.
        c.fillCircle(knob, box.cy(), 28, theme.accent.withAlpha(102));
        c.strokeCircle(knob, box.cy(), 26.5f, theme.accent, 3.0f);
        c.fillCircle(knob, box.cy(), 9, theme.accent);
    } else {
        // scrubber_control_normal_holo: 60% halo + solid cyan centre.
        c.fillCircle(knob, box.cy(), 30, theme.accent.withAlpha(153));
        c.fillCircle(knob, box.cy(), 10, theme.accent);
    }
    return changed;
}

void UI::dropdown(int idv, const Rect& box, const std::vector<std::string>& options, int selected,
                  std::function<void(int)> onSelect) {
    // AOSP Holo spinner (spinner_ab_default/focused/pressed): label + wedge
    // indicator with a bottom rule; no bordered button chrome.
    const bool down = appInputEnabled && pointer.down && box.contains(pointer.x, pointer.y);
    if (down) c.fillRoundRect(box, 2, theme.accent.withAlpha(150));
    std::string label = (selected >= 0 && selected < (int)options.size()) ? options[selected] : "";
    font(30)->drawLeftCenter(c, label, box.x + 8, box, down ? Color::hex(0xffffff) : theme.textPrimary);
    // Lower-right wedge indicator (as in the ICS spinner_ab asset).
    float tx1 = box.right() - 16, ty = box.bottom() - 18;
    c.fillTriangle(tx1 - 30, ty, tx1, ty, tx1, ty - 24,
                   down ? Color::hex(0xf3f3f3) : theme.textSecondary);
    c.fillRect(Rect(box.x, box.bottom() - 2, box.w, 2),
               down ? theme.accent : theme.inputLine);
    if (tap(idv, box)) {
        std::vector<MenuItem> items;
        for (int i = 0; i < (int)options.size(); i++) {
            items.push_back({Icon::None, options[i], [onSelect, i] { if (onSelect) onSelect(i); },
                             false, i == selected});
        }
        showMenu(box.x, box.bottom() + 4, std::move(items));
    }
}

void UI::progressBar(const Rect& box, float fraction, bool indeterminate) {
    c.fillRect(box, theme.dark ? Color::hex(0x3c3c3c) : Color::hex(0xb8b8b8));
    if (indeterminate) {
        float t = fmodf((float)(now % 1600) / 1600.f, 1.f);
        float w = box.w * 0.28f;
        float x = box.x - w + (box.w + w) * t;
        Rect q(std::max(box.x, x), box.y, std::min(w, box.right() - x), box.h);
        c.fillRect(q, theme.accent);
    } else {
        c.fillRect(Rect(box.x, box.y, box.w * std::clamp(fraction, 0.f, 1.f), box.h), theme.accent);
    }
    c.fillRect(Rect(box.x, box.y, box.w, 1), Color(255, 255, 255, 23));
}

void UI::spinner(const Rect& box, Color color) {
    float cx = box.cx(), cy = box.cy();
    float r = std::min(box.w, box.h) * 0.34f;
    float rot = (float)(now % 1000) / 1000.f * 6.2831853f;
    for (int i = 0; i < 12; i++) {
        float a = rot + i * 0.5235988f;
        uint8_t alpha = (uint8_t)(25 + i * 20);
        c.line(cx + std::cos(a) * r, cy + std::sin(a) * r,
               cx + std::cos(a) * (r + std::min(box.w, box.h) * 0.16f),
               cy + std::sin(a) * (r + std::min(box.w, box.h) * 0.16f),
               color.withAlpha(alpha), 5.0f);
    }
}

void UI::divider(float x, float y, float w) { c.fillRect(Rect(x, y, w, 1), theme.divider); }

void UI::sectionHeader(const std::string& text, float x, float y) {
    // AOSP list section title: 14sp bold, all caps, holo_blue_light.
    Font* f = bold(24);
    if (f) f->draw(c, upperAscii(text), x, y + 30, theme.accent, 1.0f);
}

bool UI::textField(int idv, const Rect& bounds, std::string& text, const std::string& hint,
                   InputType type, bool autofocus) {
    if (autofocus && focusText_ == nullptr) {
        // Caller must only ask for autofocus on screen entry.
        focusText(idv, &text, type, bounds, true);
    }
    if (pointer.pressed && bounds.contains(pointer.x, pointer.y) && appInputEnabled &&
        (!keyboardOpen_ || pointer.y < keyboardTop())) {
        focusText(idv, &text, type, bounds, true);
    }
    bool focused = focusText_ == &text;
    c.pushClip(bounds);
    // AOSP textfield_default/activated_holo: bottom rule with short end ticks.
    const Color ruleColor = focused ? theme.inputLineFocused : theme.inputLine;
    const float underline = bounds.bottom() - 3;
    c.fillRect(Rect(bounds.x, underline, bounds.w, 3), ruleColor);
    c.fillRect(Rect(bounds.x, underline - 12, 3, 12), ruleColor);
    c.fillRect(Rect(bounds.right() - 3, underline - 12, 3, 12), ruleColor);
    Font* f = font(32);
    Color col = text.empty() ? theme.inputHint : theme.textPrimary;
    std::string shown = text.empty() ? hint : text;
    float cursorX = bounds.x;
    float scrollOff = 0;
    if (focused) {
        std::string pre = text.substr(0, std::min<size_t>(focusCursor_, text.size()));
        cursorX = bounds.x + f->measure(pre);
        if (cursorX > bounds.right() - 4) scrollOff = cursorX - (bounds.right() - 8);
    }
    f->draw(c, shown, bounds.x - scrollOff, bounds.cy() + 10, col);
    if (focused && ((now / 520) % 2 == 0)) {
        c.fillRect(Rect(cursorX - scrollOff, bounds.cy() - 20, 2, 40), theme.accent);
    }
    c.popClip();
    bool submit = false;
    if (focused && softSubmitId_ == idv) { softSubmitId_ = -1; submit = true; }
    return submit;
}

bool UI::textFieldPlain(int idv, const Rect& bounds, std::string& text, const std::string& hint,
                        InputType type, Color hintColor, Color textColor) {
    if (pointer.pressed && bounds.contains(pointer.x, pointer.y) && appInputEnabled &&
        (!keyboardOpen_ || pointer.y < keyboardTop())) {
        focusText(idv, &text, type, bounds, true);
    }
    bool focused = focusText_ == &text;
    c.pushClip(bounds);
    Font* f = font(32);
    Color hcol = hintColor.a > 0 ? hintColor : theme.inputHint;
    Color tcol = textColor.a > 0 ? textColor : theme.textPrimary;
    Color col = text.empty() ? hcol : tcol;
    std::string shown = text.empty() ? hint : text;
    float cursorX = bounds.x;
    float scrollOff = 0;
    if (focused) {
        std::string pre = text.substr(0, std::min<size_t>(focusCursor_, text.size()));
        cursorX = bounds.x + f->measure(pre);
        if (cursorX > bounds.right() - 4) scrollOff = cursorX - (bounds.right() - 8);
    }
    f->draw(c, shown, bounds.x - scrollOff, bounds.cy() + 10, col);
    if (focused && ((now / 520) % 2 == 0)) {
        c.fillRect(Rect(cursorX - scrollOff, bounds.cy() - 20, 2, 40), theme.accent);
    }
    c.popClip();
    bool submit = false;
    if (focused && softSubmitId_ == idv) { softSubmitId_ = -1; submit = true; }
    return submit;
}

bool UI::textFieldMultiline(int idv, const Rect& bounds, std::string& text, const std::string& hint) {
    return textField(idv, bounds, text, hint);
}

float UI::wrappedHeight(Font* f, const std::string& text, float maxWidth, float lineHeight) {
    if (!f) return 0;
    float lh = lineHeight > 0 ? lineHeight : f->lineHeight() * 1.05f;
    auto lines = wrapText(f, text, maxWidth, nullptr);
    return lines.size() * lh;
}

float UI::drawWrapped(Font* f, const std::string& text, float x, float y, float maxWidth,
                      Color color, float lineHeight, int maxLines) {
    if (!f) return y;
    float lh = lineHeight > 0 ? lineHeight : f->lineHeight() * 1.05f;
    auto lines = wrapText(f, text, maxWidth, nullptr);
    int n = (int)lines.size();
    if (maxLines > 0 && n > maxLines) n = maxLines;
    float cy = y;
    for (int i = 0; i < n; i++) {
        std::string line = lines[i];
        if (maxLines > 0 && i == n - 1 && (int)lines.size() > maxLines)
            line = f->ellipsize(line, maxWidth - f->measure("..."));
        f->draw(c, line, x, cy + f->ascent(), color);
        cy += lh;
    }
    return cy;
}

float UI::beginScroll(int idv, const Rect& viewport, float contentHeight, float initial) {
    auto& st = scrolls_[idv];
    if (st.lastTouch == 0 && initial > 0) st.offset = initial;
    if (pointer.pressed && viewport.contains(pointer.x, pointer.y) && appInputEnabled &&
        (!keyboardOpen_ || pointer.y < keyboardTop())) {
        scrollId_ = idv;
        scrollStartY_ = pointer.y;
        scrollStartOffset_ = st.offset;
        st.dragging = true;
        st.lastTouch = now;
    }
    if (st.dragging && pointer.down) {
        float dy = pointer.y - scrollStartY_;
        if (std::abs(dy) > 8) {
            scrollMoved_ = true;
            tapSuppressed_ = true;
            st.offset = scrollStartOffset_ - dy;
            st.lastTouch = now;
        }
    }
    if (st.dragging && pointer.released) {
        st.dragging = false;
        st.lastTouch = now;
    }
    float maxOff = std::max(0.f, contentHeight - viewport.h);
    float rawOffset = st.offset;
    st.offset = std::clamp(st.offset, 0.f, maxOff);
    // Android 4.0 Holo edge glow when dragging past the top/bottom edge.
    float glowDt = std::clamp((float)frameTimeMs / 16.67f, 0.25f, 4.f);
    if (st.dragging && pointer.down && rawOffset < 0.f) {
        scrollGlowTop_ = std::min(1.f, -rawOffset / 72.f);
        scrollGlowBottom_ = 0.f;
    } else if (st.dragging && pointer.down && rawOffset > maxOff) {
        scrollGlowBottom_ = std::min(1.f, (rawOffset - maxOff) / 72.f);
        scrollGlowTop_ = 0.f;
    } else {
        scrollGlowTop_ *= std::pow(0.82f, glowDt);
        scrollGlowBottom_ *= std::pow(0.82f, glowDt);
        if (scrollGlowTop_ < 0.02f) scrollGlowTop_ = 0.f;
        if (scrollGlowBottom_ < 0.02f) scrollGlowBottom_ = 0.f;
    }
    c.pushClip(viewport);
    scrollId_ = idv;
    scrollViewport_ = viewport;
    scrollContent_ = contentHeight;
    scrollPushed_ = true;
    return viewport.y - st.offset;
}

void UI::setScrollOffset(int idv, float offset) {
    auto& st = scrolls_[idv];
    st.offset = std::max(0.f, offset);
    st.lastTouch = now;
}

float UI::scrollOffset(int idv) const {
    auto it = scrolls_.find(idv);
    return it == scrolls_.end() ? 0.f : it->second.offset;
}

float UI::scrollViewportHeight(int) const { return 0.f; }

void UI::endScroll() {
    if (!scrollPushed_) return;
    auto it = scrolls_.find(scrollId_);
    if (it != scrolls_.end()) {
        const auto& st = it->second;
        float maxOff = std::max(0.f, scrollContent_ - scrollViewport_.h);
        if (maxOff > 0) {
            // Android 4.0 Holo scrollbar: visible while scrolling/touching and
            // fades out after ~1 second.
            int64_t age = now - st.lastTouch;
            if (st.lastTouch != 0 && age >= 0 && age < 1000) {
                float fade = 1.f - (float)age / 1000.f;
                float frac = scrollViewport_.h / std::max(1.f, scrollContent_);
                float thumbH = std::max(48.f, scrollViewport_.h * frac);
                float thumbY = scrollViewport_.y + (scrollViewport_.h - thumbH) * (st.offset / maxOff);
                c.fillRect(Rect(scrollViewport_.right() - 5, thumbY, 4, thumbH),
                           theme.accent.withAlpha((uint8_t)(150 * fade)));
            }
        }
    }
    const float glowH = 44.f;
    if (scrollGlowTop_ > 0.01f) {
        c.gradientV(Rect(scrollViewport_.x, scrollViewport_.y, scrollViewport_.w, glowH),
                    theme.accent.withAlpha((uint8_t)(190 * scrollGlowTop_)),
                    theme.accent.withAlpha(0));
    }
    if (scrollGlowBottom_ > 0.01f) {
        c.gradientV(Rect(scrollViewport_.x, scrollViewport_.bottom() - glowH,
                         scrollViewport_.w, glowH),
                    theme.accent.withAlpha(0),
                    theme.accent.withAlpha((uint8_t)(190 * scrollGlowBottom_)));
    }
    c.popClip();
    scrollPushed_ = false;
}

void UI::alert(const std::string& title, const std::string& message, std::function<void()> onClose) {
    showDialog(title, message, {{"OK", std::move(onClose), true}}, true, nullptr);
}

void UI::confirm(const std::string& title, const std::string& message,
                 const std::string& confirmLabel, std::function<void()> onConfirm,
                 std::function<void()> onCancel) {
    showDialog(title, message, {{"Cancel", std::move(onCancel), false, true},
                                {confirmLabel, std::move(onConfirm), true, true}}, true, nullptr);
}

void UI::showDialog(const std::string& title, const std::string& message,
                    std::vector<DialogButton> buttons, bool cancelable,
                    std::function<void()> onDismiss) {
    dialog_ = {};
    dialog_.open = true;
    dialog_.title = title;
    dialog_.message = message;
    dialog_.buttons = std::move(buttons);
    dialog_.cancelable = cancelable;
    dialog_.onDismiss = std::move(onDismiss);
    hideKeyboard();
}

void UI::showListDialog(const std::string& title, const std::string& iconAsset,
                        std::vector<ListDialogItem> items, bool cancelable,
                        std::function<void()> onDismiss) {
    listDialog_ = {};
    listDialog_.open = true;
    listDialog_.title = title;
    listDialog_.iconAsset = iconAsset;
    listDialog_.items = std::move(items);
    listDialog_.cancelable = cancelable;
    listDialog_.onDismiss = std::move(onDismiss);
    hideKeyboard();
}

void UI::closeDialog() {
    dialog_.open = false;
    dialog_.title.clear();
    dialog_.message.clear();
    dialog_.buttons.clear();
    listDialog_.open = false;
    listDialog_.title.clear();
    listDialog_.iconAsset.clear();
    listDialog_.items.clear();
}

void UI::drawListDialog() {
    if (!listDialog_.open) return;
    // AOSP alert_dialog_holo.xml + icon_list_item.xml: 64dp title row with
    // optional 32dp icon, 2dp blue titleDivider, 64dp list rows with a 32dp
    // icon (9dp padding), 22sp textAppearanceLarge label, 1px row dividers.
    c.dim(Color(0, 0, 0, 160));
    const float maxW = 656;
    const float pad = 32;
    const float titleH = 128;
    const float dividerH = 4;
    const float rowH = 128;
    const int n = (int)listDialog_.items.size();
    float panelH = titleH + dividerH + n * rowH;
    if (panelH > screenH - 280.f) panelH = screenH - 280.f;
    Rect panel((screenW - maxW) * 0.5f, (screenH - panelH) * 0.5f - 20, maxW, panelH);
    c.shadowAround(panel, 12, 210);
    c.fillRoundRect(panel, 4, theme.dialogBackground);
    c.strokeRect(panel, theme.dialogBorder, 1);
    float tx = panel.x + pad;
    if (!listDialog_.iconAsset.empty()) {
        Rect ib(panel.x + pad, panel.y + (titleH - 64) * 0.5f, 64, 64);
        if (drawImageAsset(c, listDialog_.iconAsset, ib)) tx = ib.right() + 16;
    }
    Font* tf = medium(44);
    if (tf) tf->drawLeftCenter(c, tf->ellipsize(listDialog_.title, panel.right() - pad - tx),
                               tx, Rect(panel.x, panel.y, panel.w, titleH), theme.accent);
    c.fillRect(Rect(panel.x, panel.y + titleH, panel.w, dividerH), theme.accent);
    float y = panel.y + titleH + dividerH;
    c.pushClip(Rect(panel.x + 1, y, panel.w - 2, panelH - titleH - dividerH));
    for (int i = 0; i < n; i++) {
        const auto& it = listDialog_.items[i];
        Rect row(panel.x, y + i * rowH, panel.w, rowH);
        bool down = pointer.down && row.contains(pointer.x, pointer.y);
        if (down) c.fillRect(row, theme.rowPressed);
        float lx = row.x + 18;
        if (!it.asset.empty()) {
            Rect ib(row.x + 18, row.cy() - 32, 64, 64);
            if (drawImageAsset(c, it.asset, ib)) lx = ib.right() + 18;
        }
        Font* lf = font(44);
        float textRight = row.right() - 18 - (it.checked ? 72 : 0);
        if (lf) lf->drawLeftCenter(c, lf->ellipsize(it.label, textRight - lx), lx, row,
                                   theme.textPrimary);
        if (it.checked)
            drawIcon(c, Icon::Check, Rect(row.right() - 70, row.cy() - 18, 36, 36),
                     theme.accent, 3.2f);
        if (i + 1 < n) c.fillRect(Rect(row.x, row.bottom() - 1, row.w, 1), theme.divider);
        if (overlayTap(id("listdialog.item") + i, row)) {
            auto action = it.action;
            closeDialog();
            c.popClip();
            if (action) action();
            return;
        }
    }
    c.popClip();
    if (listDialog_.cancelable && pointer.pressed && !panel.contains(pointer.x, pointer.y)) {
        auto dismiss = listDialog_.onDismiss;
        closeDialog();
        if (dismiss) dismiss();
    }
}

void UI::drawDialog() {
    if (listDialog_.open) { drawListDialog(); return; }
    if (!dialog_.open) return;
    // AOSP alert_dialog_holo.xml: dialog_full_holo_* panel, 64dp (128px)
    // title area with 22sp holo_blue_light title, 2dp titleDivider, 18sp
    // message with 16dp side / 8dp vertical padding, 48dp button bar divided
    // by the theme list divider with equally weighted 14sp flat buttons.
    c.dim(Color(0, 0, 0, 160));
    const float maxW = 656;
    const float pad = 32;
    const float titleH = 128;
    const float dividerH = 4;
    const float lineH = 46;
    const float buttonsH = 96;
    Font* tf = medium(44);
    Font* mf = font(36);
    const float innerW = maxW - pad * 2;
    auto lines = wrapText(mf, dialog_.message, innerW, nullptr);
    const bool hasMsg = !dialog_.message.empty();
    const float msgH = hasMsg ? (32.f + std::max(1, (int)lines.size()) * lineH) : 0.f;
    const float msgDividerH = hasMsg ? 1.f : 0.f;
    float panelH = titleH + msgH + msgDividerH + buttonsH;
    panelH = std::min(panelH, screenH - 260.f);
    Rect panel((screenW - maxW) * 0.5f, (screenH - panelH) * 0.5f - 20, maxW, panelH);
    c.shadowAround(panel, 12, 210);
    c.fillRoundRect(panel, 4, theme.dialogBackground);
    c.strokeRect(panel, theme.dialogBorder, 1);
    tf->drawLeftCenter(c, tf->ellipsize(dialog_.title, innerW), panel.x + pad,
                       Rect(panel.x, panel.y, panel.w, titleH), theme.accent);
    if (hasMsg) {
        c.fillRect(Rect(panel.x, panel.y + titleH, panel.w, dividerH), theme.accent);
        float y = panel.y + titleH + dividerH + 16.f;
        for (auto& line : lines) {
            mf->draw(c, line, panel.x + pad, y + mf->ascent(), theme.textPrimary);
            y += lineH;
        }
    }
    const float by = panel.y + titleH + (hasMsg ? dividerH + msgH : 0.f);
    if (hasMsg) c.fillRect(Rect(panel.x, by, panel.w, msgDividerH), theme.divider);
    const int n = std::max<size_t>(1, dialog_.buttons.size());
    const float bw = panel.w / n;
    for (int i = 0; i < (int)dialog_.buttons.size(); i++) {
        Rect br(panel.x + i * bw, by + msgDividerH, bw, buttonsH);
        bool down = pointer.down && br.contains(pointer.x, pointer.y);
        if (down) c.fillRect(br, theme.rowPressed);
        Color col = dialog_.buttons[i].enabled ? theme.textPrimary : theme.textDisabled;
        font(28)->drawCenter(c, dialog_.buttons[i].label, br, col);
        if (dialog_.buttons[i].enabled && overlayTap(id("dialog.button") + i, br)) {
            auto action = dialog_.buttons[i].action;
            closeDialog();
            if (action) action();
            return;
        }
    }
    if (dialog_.cancelable && pointer.pressed && !panel.contains(pointer.x, pointer.y)) {
        auto dismiss = dialog_.onDismiss;
        closeDialog();
        if (dismiss) dismiss();
    }
}

void UI::showMenu(float x, float y, std::vector<MenuItem> items) {
    menu_.open = true;
    menu_.items = std::move(items);
    // AOSP Holo popup menu: menu_dropdown_panel_holo_* (#303030 / #ffffff),
    // 18sp items, 48dp (96px) rows, panel width ~250dp (500px).
    float width = 500;
    for (auto& it : menu_.items) {
        float w = font(36)->measure(it.label) + 150;
        width = std::max(width, w);
    }
    width = std::min(width, 620.f);
    float height = menu_.items.size() * 96 + 16;
    menu_.x = std::clamp(x, 12.f, screenW - width - 12.f);
    menu_.y = std::clamp(y, (float)Metrics::statusBar + 4, screenH - Metrics::navBar - height - 8);
    menu_.open = true;
}

void UI::closeMenu() { menu_.open = false; menu_.items.clear(); }

void UI::drawMenu() {
    if (!menu_.open) return;
    float width = 500;
    for (auto& it : menu_.items) width = std::max(width, font(36)->measure(it.label) + 150);
    width = std::min(width, 620.f);
    float height = menu_.items.size() * 96 + 16;
    Rect panel(menu_.x, menu_.y, width, height);
    c.shadowAround(panel, 10, 210);
    c.fillRoundRect(panel, 3, theme.windowElevated);
    c.strokeRect(panel, theme.dialogBorder, 1);
    float y = panel.y + 8;
    for (size_t i = 0; i < menu_.items.size(); i++) {
        auto& it = menu_.items[i];
        Rect row(panel.x, y, panel.w, 96);
        bool down = pointer.down && row.contains(pointer.x, pointer.y);
        if (down) c.fillRect(row, theme.rowPressed);
        float tx = row.x + 32;
        if (it.icon != Icon::None) {
            const char* asset = nullptr;
            switch (it.icon) {
                case Icon::Edit: asset = "edit"; break;
                case Icon::Delete: asset = "delete"; break;
                case Icon::Info: asset = "info"; break;
                case Icon::Phone: asset = "call"; break;
                case Icon::Add: asset = "add"; break;
                case Icon::Close: asset = "close"; break;
                case Icon::Refresh: asset = "refresh"; break;
                case Icon::Search: asset = "search"; break;
                case Icon::History: asset = "history"; break;
                default: break;
            }
            Rect ib(row.x + 24, row.cy() - 22, 44, 44);
            if (asset && drawImageAssetTinted(c, std::string("action/") + asset, ib,
                                              theme.textSecondary, true)) {
                // AOSP Holo popup drawable
            } else {
                drawIcon(c, it.icon, ib, theme.textSecondary, 2.2f);
            }
            tx = row.x + 88;
        }
        Color col = theme.textPrimary;
        Font* mf = font(36);
        mf->draw(c, mf->ellipsize(it.label, row.right() - tx - (it.checked ? 72 : 32)),
                 tx, row.cy() + 12, col);
        if (it.checked) drawIcon(c, Icon::Check, Rect(row.right() - 64, row.cy() - 18, 36, 36),
                                 theme.accent, 3.4f);
        if (overlayTap(id("menu.item") + (int)i, row)) {
            auto action = it.action;
            closeMenu();
            if (action) action();
            return;
        }
        y += 96;
    }
    if (pointer.pressed && !panel.contains(pointer.x, pointer.y)) closeMenu();
}

void UI::toast(const std::string& text, int64_t durationMs) {
    toasts.push_back({text, now + durationMs});
    if (toasts.size() > 4) toasts.erase(toasts.begin());
}

std::string UI::clockText(bool includeAmPm) const {
    (void)includeAmPm;
    time_t tv = (time_t)(epoch / 1000);
    struct tm t {};
    localtime_r(&tv, &t);
    char buf[32];
    bool h24 = sys && sys->settings.getBool("use_24h", false);
    strftime(buf, sizeof(buf), h24 ? "%H:%M" : "%-I:%M", &t);
    return buf;
}

std::string UI::dateText() const {
    time_t tv = (time_t)(epoch / 1000);
    struct tm t {};
    localtime_r(&tv, &t);
    char buf[64];
    strftime(buf, sizeof(buf), "%A, %B %d", &t);
    return buf;
}

void UI::drawKey(float x, float y, float w, float h, const std::string& label, int keyId,
                 bool special, bool accent, Icon icon) {
    Rect r(x, y, w, h);
    bool down = pointer.down && r.contains(pointer.x, pointer.y);
    Color top = accent ? Color::hex(0x33b5e5) : (special ? Color::hex(0x333333) : Color::hex(0x3a3a3a));
    Color bot = accent ? Color::hex(0x0099cc) : (special ? Color::hex(0x222222) : Color::hex(0x292929));
    if (down) { top = Color::lerp(top, Color(255, 255, 255), 0.22f); bot = Color::lerp(bot, theme.accent, 0.3f); }
    c.gradientV(r, top, bot);
    c.strokeRoundRect(r, 5, accent ? Color::hex(0x6bd0f0) : Color::hex(0x161616), 1.4f);
    if (icon != Icon::None) {
        drawIcon(c, icon, Rect(r.cx() - 17, r.cy() - 17, 34, 34),
                 accent ? Color::hex(0xf3f3f3) : theme.textPrimary, 2.2f);
    } else {
        Color txt = accent ? Color::hex(0xf3f3f3) : theme.textPrimary;
        Font* f = special ? bold(20) : medium(29);
        f->drawCenter(c, label, r, txt);
    }
    if (pointer.pressed && r.contains(pointer.x, pointer.y)) {
        const char* all = keyboardSymbols_ ? "1234567890@#$_-+()/*\"':;!?" : "qwertyuiopasdfghjklzxcvbnm";
        (void)all;
        if (keyId == -1) { softBackspace_ = true; }
        else if (keyId == -2) { softEnter_ = true; }
        else if (keyId == -3) { softQueue_ += " "; }
        else if (keyId == -4) { keyboardShift_ = !keyboardShift_; }
        else if (keyId == -5) { keyboardSymbols_ = !keyboardSymbols_; }
        else if (keyId == -6) { hideKeyboard(); }
        else if (keyId == -7) { softQueue_ += "."; }
        else if (keyId == -8) { softQueue_ += ","; }
        else if (!label.empty()) {
            std::string out = label;
            if (keyboardShift_) out = upperAscii(out);
            if (keyboardShift_ && keyboardSymbols_) {
                switch (label[0]) {
                    case '1': out = "!"; break; case '2': out = "@"; break; case '3': out = "#"; break;
                    case '4': out = "$"; break; case '5': out = "%"; break; case '6': out = "^"; break;
                    case '7': out = "&"; break; case '8': out = "*"; break; case '9': out = "("; break;
                    case '0': out = ")"; break; default: break;
                }
            }
            softQueue_ += out;
            if (keyboardShift_) keyboardShift_ = false;
        }
        keyboardOpen_ = true;
    }
}

void UI::drawSoftKeyboard() {
    if (!keyboardOpen_) return;
    float top = (float)keyboardTop();
    float bottom = screenH - Metrics::navBar;
    Rect area(0, top, (float)screenW, bottom - top);
    c.gradientV(area, Color::hex(0x202020), Color::hex(0x151515));
    c.fillRect(Rect(area.x, area.y, area.w, 1), Color::hex(0x3a3a3a));
    // Suggestion / dismiss strip.
    Rect strip(0, top, (float)screenW, 42);
    font(19)->draw(c, keyboardType_ == InputType::Phone ? "Phone keypad" :
                         keyboardType_ == InputType::Number ? "Number keypad" :
                         keyboardType_ == InputType::Email ? "Email" : "flowOS keyboard",
                   20, strip.cy() + 7, Color::hex(0x8a8a8a));
    c.fillRect(Rect(666, top, 54, 42), Color(0, 0, 0, 0));
    drawIcon(c, Icon::ChevronDown, Rect(676, top + 8, 30, 26), Color::hex(0xc8c8c8), 2);
    if (pointer.pressed && Rect(660, top, 60, 42).contains(pointer.x, pointer.y)) hideKeyboard();
    float y = top + 50;
    float m = 6, gap = 7;
    float rowH = 66;
    if (keyboardType_ == InputType::Number) {
        // AOSP 4.0.4 LatinIME kbd_number / kbd_rows_number: four-column
        // numeric keypad 1 2 3 - / 4 5 6 , / 7 8 9 delete / space 0 . enter.
        float kw = (screenW - 2 * m - 3 * gap) / 4;
        auto cx = [&](int col) { return m + col * (kw + gap); };
        const char* labels[3][4] = {
            {"1", "2", "3", "-"},
            {"4", "5", "6", ","},
            {"7", "8", "9", ""},
        };
        for (int r = 0; r < 3; r++) {
            for (int c = 0; c < 4; c++) {
                if (r == 2 && c == 3) {
                    drawKey(cx(c), y, kw, rowH, "", -1, true, false, Icon::Backspace);
                } else {
                    bool fn = (c == 3);
                    drawKey(cx(c), y, kw, rowH, labels[r][c], 200 + r * 4 + c, fn);
                }
            }
            y += rowH + gap;
        }
        drawKey(cx(0), y, kw, rowH, "space", -3, true);
        drawKey(cx(1), y, kw, rowH, "0", 220);
        drawKey(cx(2), y, kw, rowH, ".", -7, true);
        drawKey(cx(3), y, kw, rowH, "enter", -2, true, true);
        if (keyboardShift_) c.fillRect(Rect(m, y - 1, 96, 2), theme.accent);
        return;
    }
    if (!keyboardSymbols_) {
        const char* r1 = "qwertyuiop";
        float kw = (screenW - 2 * m - 9 * gap) / 10;
        for (int i = 0; i < 10; i++) drawKey(m + i * (kw + gap), y, kw, rowH, std::string(1, r1[i]), i);
        y += rowH + gap;
        const char* r2 = "asdfghjkl";
        float off = (screenW - (9 * kw + 8 * gap)) / 2;
        for (int i = 0; i < 9; i++) drawKey(off + i * (kw + gap), y, kw, rowH, std::string(1, r2[i]), 20 + i);
        y += rowH + gap;
        drawKey(m, y, 96, rowH, "", -4, true, false, Icon::Up);
        float off2 = m + 96 + gap;
        const char* r3 = "zxcvbnm";
        float lw = (screenW - off2 - 96 - gap - m - 6 * gap) / 7;
        for (int i = 0; i < 7; i++) drawKey(off2 + i * (lw + gap), y, lw, rowH, std::string(1, r3[i]), 40 + i);
        drawKey(screenW - m - 96, y, 96, rowH, "", -1, true, false, Icon::Backspace);
        y += rowH + gap;
        drawKey(m, y, 110, rowH, "?123", -5, true);
        drawKey(m + 110 + gap, y, 70, rowH, ",", -8, true);
        drawKey(m + 110 + gap + 70 + gap, y, 70, rowH, ".", -7, true);
        drawKey(m + 110 + gap + 70 + gap + 70 + gap, y,
                screenW - 2 * m - 110 - 70 - 70 - 110 - 4 * gap, rowH, "space", -3);
        drawKey(screenW - m - 110, y, 110, rowH, "enter", -2, true, true);
    } else {
        const char* r1 = "1234567890";
        float kw = (screenW - 2 * m - 9 * gap) / 10;
        for (int i = 0; i < 10; i++) drawKey(m + i * (kw + gap), y, kw, rowH, std::string(1, r1[i]), 100 + i);
        y += rowH + gap;
        const char* r2[] = {"@", "#", "$", "_", "&", "-", "+", "(", ")"};
        float off = (screenW - (9 * kw + 8 * gap)) / 2;
        for (int i = 0; i < 9; i++) drawKey(off + i * (kw + gap), y, kw, rowH, r2[i], 120 + i);
        y += rowH + gap;
        drawKey(m, y, 96, rowH, "*", 121, true);
        float off2 = m + 96 + gap;
        const char* r3[] = {"\"", "'", ":", ";", "!", "?", "/"};
        float lw = (screenW - off2 - 96 - gap - m - 6 * gap) / 7;
        for (int i = 0; i < 7; i++) drawKey(off2 + i * (lw + gap), y, lw, rowH, r3[i], 140 + i);
        drawKey(screenW - m - 96, y, 96, rowH, "", -1, true, false, Icon::Backspace);
        y += rowH + gap;
        drawKey(m, y, 110, rowH, "ABC", -5, true);
        drawKey(m + 110 + gap, y, 70, rowH, ",", -8, true);
        drawKey(m + 110 + gap + 70 + gap, y, 70, rowH, ".", -7, true);
        drawKey(m + 110 + gap + 70 + gap + 70 + gap, y,
                screenW - 2 * m - 110 - 70 - 70 - 110 - 4 * gap, rowH, "space", -3);
        drawKey(screenW - m - 110, y, 110, rowH, "enter", -2, true, true);
    }
    // Shift state glyph color is already handled; show small accent strip if active.
    if (keyboardShift_ && !keyboardSymbols_) c.fillRect(Rect(m, y - 1, 96, 2), theme.accent);
}

}  // namespace flowos
