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
                   const std::vector<ActionItem>& actions, std::function<void()> onUp) {
    c.gradientV(bar, theme.actionBarTop, theme.actionBarBottom);
    float titleX = 28;
    if (showUp) {
        Rect up(12, bar.y + 12, 72, bar.h - 24);
        drawIcon(c, Icon::Back, Rect(up.x + 18, up.cy() - 19, 40, 38), theme.actionBarText, 2.8f);
        if (tap(id("actionbar.up"), up) && onUp) onUp();
        titleX = 78;
    }
    Font* f = font(32);
    if (f) f->draw(c, f->ellipsize(title, bar.w - titleX - 24 - actions.size() * 76),
                   titleX, bar.y + bar.h * 0.5f + 11, theme.actionBarText);
    float rx = bar.right() - 16;
    for (auto it = actions.rbegin(); it != actions.rend(); ++it) {
        Rect box(rx - 64, bar.y + 12, 64, bar.h - 24);
        if (it->icon != Icon::None) {
            Color col = it->enabled ? theme.actionBarText : theme.actionBarTextSecondary;
            iconButton(id("actionbar.action") + (int)(rx * 31 + (int)it->icon), box, it->icon, col, 2.2f);
        } else if (!it->label.empty()) {
            Rect lab(rx - 160, bar.y, 150, bar.h);
            font(26)->drawRightCenter(c, it->label, lab.right(), lab, theme.actionBarText);
        }
        rx -= 76;
    }
    c.fillRect(Rect(bar.x, bar.bottom() - 2, bar.w, 2), theme.actionBarBorder);
    c.shadowDown(Rect(bar.x, bar.bottom(), bar.w, 1), 6, 100);
}

bool UI::tabBar(const Rect& bar, const std::vector<std::string>& labels, int& selected) {
    c.fillRect(bar, Color::hex(0x111111));
    bool changed = false;
    float slot = bar.w / std::max<size_t>(1, labels.size());
    for (size_t i = 0; i < labels.size(); i++) {
        Rect r(bar.x + i * slot, bar.y, slot, bar.h);
        bool sel = (int)i == selected;
        font(22)->drawCenter(c, upperAscii(labels[i]), r, sel ? theme.accent : Color::hex(0x8d8d8d));
        if (tap(id("tab.") + (int)i * 977, r) && selected != (int)i) { selected = (int)i; changed = true; }
        if (sel) c.fillRect(Rect(r.cx() - 98, bar.bottom() - 4, 196, 4), theme.accent);
    }
    c.fillRect(Rect(bar.x, bar.y, bar.w, 1), Color::hex(0x262626));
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
    bool down = enabled && pointer.down && box.contains(pointer.x, pointer.y) && appInputEnabled;
    Color top = theme.buttonTop, bottom = theme.buttonBottom, border = theme.buttonBorder;
    Color text = theme.buttonText;
    if (style == ButtonStyle::Primary) {
        top = Color::hex(0x42c4ee); bottom = Color::hex(0x0c93bd); border = Color::hex(0x9fe4fa);
        text = Color::hex(0x062937);
    } else if (style == ButtonStyle::Danger) {
        top = Color::hex(0xe06055); bottom = Color::hex(0xa83128); border = Color::hex(0xf2a39c);
        text = Color::hex(0xffffff);
    } else if (style == ButtonStyle::Flat) {
        top = bottom = Color(0, 0, 0, 0); border = Color(0, 0, 0, 0);
        text = enabled ? theme.accent : theme.textDisabled;
    }
    if (down) {
        top = Color::lerp(top, theme.accent, 0.25f);
        bottom = Color::lerp(bottom, theme.accent, 0.20f);
    }
    if (!enabled) { top = theme.buttonDisabled; bottom = theme.buttonDisabled; text = theme.textDisabled; }
    if (style != ButtonStyle::Flat) {
        c.gradientV(box, top, bottom);
        c.strokeRoundRect(box, 4, border, 2);
        c.fillRect(Rect(box.x + 2, box.y + 2, box.w - 4, 1), Color(255, 255, 255, 26));
    } else if (down) {
        c.fillRect(box, theme.rowPressed);
    }
    Font* f = medium(26);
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
        font(29)->draw(c, font(29)->ellipsize(title, row.w - tx - rightSpace),
                       tx, row.cy() + 10, theme.textPrimary);
    } else {
        font(28)->draw(c, font(28)->ellipsize(title, row.w - tx - rightSpace),
                       tx, row.y + 48, theme.textPrimary);
        font(23)->draw(c, font(23)->ellipsize(subtitle, row.w - tx - rightSpace),
                       tx, row.y + 80, theme.textSecondary);
    }
    if (chevron)
        drawIcon(c, Icon::ChevronRight, Rect(row.right() - 58, row.cy() - 16, 32, 32),
                 theme.textSecondary, 2);
    if (tap(idv, row)) return true;
    if (longPress(idv, row)) return true;
    return false;
}

bool UI::switchControl(int idv, const Rect& box, bool& value, bool enabled) {
    Color track = value ? theme.accent : Color::hex(0x4a4a4a);
    if (!enabled) track = Color::hex(0x333333);
    c.fillRoundRect(box, box.h * 0.5f, track);
    c.strokeRoundRect(box, box.h * 0.5f, value ? theme.accentDark : Color::hex(0x696969), 1);
    Font* f = bold(17);
    if (f) {
        if (value) f->draw(c, "ON", box.x + 15, box.cy() + 6, Color(255, 255, 255, 210));
        else f->draw(c, "OFF", box.right() - 15 - f->measure("OFF"), box.cy() + 6, Color(255, 255, 255, 130));
    }
    float knobX = value ? box.right() - box.h * 0.5f : box.x + box.h * 0.5f;
    c.fillCircle(knobX, box.cy(), box.h * 0.42f, enabled ? Color(245, 245, 245) : Color(150, 150, 150));
    c.strokeCircle(knobX, box.cy(), box.h * 0.42f, Color(0, 0, 0, 50), 1);
    if (enabled && tap(idv, box)) { value = !value; return true; }
    return false;
}

bool UI::checkbox(int idv, const Rect& boxv, bool& value, bool enabled) {
    Rect box = Rect(boxv.x, boxv.y, std::min(boxv.w, boxv.h), std::min(boxv.w, boxv.h));
    c.fillRect(box, Color::hex(0x171717));
    c.strokeRect(box, value ? theme.accent : Color::hex(0x8a8a8a), 2);
    if (value) drawIcon(c, Icon::Check, box.inset(5), enabled ? theme.accent : theme.textDisabled, 3.4f);
    if (enabled && tap(idv, box)) { value = !value; return true; }
    return false;
}

bool UI::radio(int idv, const Rect& boxv, bool& value, bool enabled) {
    Rect box = Rect(boxv.x, boxv.y, std::min(boxv.w, boxv.h), std::min(boxv.w, boxv.h));
    float r = box.w * 0.5f;
    c.strokeCircle(box.cx(), box.cy(), r - 2, Color::hex(0x8a8a8a), 2);
    if (value) {
        c.strokeCircle(box.cx(), box.cy(), r - 2, theme.accent, 2);
        c.fillCircle(box.cx(), box.cy(), r * 0.48f, theme.accent);
    }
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
    c.fillRect(Rect(box.x, box.cy() - 3, box.w, 6), Color::hex(0x3d3d3d));
    c.fillRect(Rect(box.x, box.cy() - 3, box.w * t, 6), theme.accent);
    float knob = box.x + box.w * t;
    c.fillCircle(knob, box.cy(), 17, theme.accent);
    c.strokeCircle(knob, box.cy(), 17, Color(0, 0, 0, 90), 2);
    c.fillCircle(knob, box.cy(), 6, Color::hex(0xffffff));
    return changed;
}

void UI::dropdown(int idv, const Rect& box, const std::vector<std::string>& options, int selected,
                  std::function<void(int)> onSelect) {
    c.gradientV(box, theme.buttonTop, theme.buttonBottom);
    c.strokeRoundRect(box, 4, theme.buttonBorder, 2);
    std::string label = (selected >= 0 && selected < (int)options.size()) ? options[selected] : "";
    font(26)->drawLeftCenter(c, label, box.x + 20, box, theme.textPrimary);
    drawIcon(c, Icon::ChevronDown, Rect(box.right() - 44, box.cy() - 12, 24, 24),
             theme.textPrimary, 2);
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
    c.fillRect(box, Color::hex(0x3c3c3c));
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
    Font* f = font(21);
    if (f) f->draw(c, upperAscii(text), x, y + 30, theme.accent, 1.3f);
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
    float underline = bounds.bottom() - 2;
    if (focused && keyboardOpen_) c.fillRect(Rect(bounds.x, underline, bounds.w, 2), theme.inputLineFocused);
    else if (focused) c.fillRect(Rect(bounds.x, underline, bounds.w, 2), theme.accentDark);
    else c.fillRect(Rect(bounds.x, underline, bounds.w, 2), theme.inputLine);
    Font* f = font(29);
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
    st.lastTouch = now;
    if (pointer.pressed && viewport.contains(pointer.x, pointer.y) && appInputEnabled &&
        (!keyboardOpen_ || pointer.y < keyboardTop())) {
        scrollId_ = idv;
        scrollStartY_ = pointer.y;
        scrollStartOffset_ = st.offset;
        st.dragging = true;
    }
    if (st.dragging && pointer.down) {
        float dy = pointer.y - scrollStartY_;
        if (std::abs(dy) > 8) {
            scrollMoved_ = true;
            tapSuppressed_ = true;
            st.offset = scrollStartOffset_ - dy;
        }
    }
    if (st.dragging && pointer.released) st.dragging = false;
    float maxOff = std::max(0.f, contentHeight - viewport.h);
    st.offset = std::clamp(st.offset, 0.f, maxOff);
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
            float frac = scrollViewport_.h / std::max(1.f, scrollContent_);
            float thumbH = std::max(48.f, scrollViewport_.h * frac);
            float thumbY = scrollViewport_.y + (scrollViewport_.h - thumbH) * (st.offset / maxOff);
            c.fillRect(Rect(scrollViewport_.right() - 5, thumbY, 4, thumbH),
                       theme.accent.withAlpha(150));
        }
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

void UI::closeDialog() {
    dialog_.open = false;
    dialog_.title.clear();
    dialog_.message.clear();
    dialog_.buttons.clear();
}

void UI::drawDialog() {
    if (!dialog_.open) return;
    c.dim(Color(0, 0, 0, 168));
    float maxW = 620;
    float pad = 30;
    Font* tf = medium(32);
    Font* mf = font(26);
    float innerW = maxW - pad * 2;
    auto lines = wrapText(mf, dialog_.message, innerW, nullptr);
    float titleH = 52;
    float msgH = std::max(1, (int)lines.size()) * 38;
    float buttonsH = 92;
    float panelH = pad + titleH + 14 + msgH + 24 + buttonsH + 12;
    panelH = std::min(panelH, screenH - 300.f);
    Rect panel((screenW - maxW) * 0.5f, (screenH - panelH) * 0.5f - 20, maxW, panelH);
    c.shadowAround(panel, 12, 210);
    c.fillRoundRect(panel, 4, theme.dialogBackground);
    c.strokeRect(panel, theme.dialogBorder, 1);
    c.fillRect(Rect(panel.x, panel.y, panel.w, 4), theme.accent);
    float y = panel.y + pad;
    tf->draw(c, tf->ellipsize(dialog_.title, innerW), panel.x + pad, y + 38, theme.textPrimary);
    y += titleH + 8;
    for (auto& line : lines) {
        mf->draw(c, line, panel.x + pad, y + mf->ascent(), theme.textSecondary);
        y += 38;
    }
    // Buttons at the bottom.
    int n = std::max<size_t>(1, dialog_.buttons.size());
    float bw = std::min(220.f, (innerW - (n - 1) * 18) / n);
    float totalW = bw * n + (n - 1) * 18;
    float bx = panel.right() - pad - totalW;
    float by = panel.bottom() - 92;
    for (int i = 0; i < (int)dialog_.buttons.size(); i++) {
        Rect br(bx + i * (bw + 18), by, bw, 66);
        bool down = pointer.down && br.contains(pointer.x, pointer.y);
        if (down) c.fillRect(br, theme.accent.withAlpha(30));
        Color col = dialog_.buttons[i].enabled ? theme.accent : theme.textDisabled;
        Font* bf = dialog_.buttons[i].primary ? medium(26) : font(26);
        bf->drawCenter(c, dialog_.buttons[i].label, br, col);
        if (pointer.pressed && br.contains(pointer.x, pointer.y) && dialog_.buttons[i].enabled) {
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
    float width = 360;
    for (auto& it : menu_.items) {
        float w = font(25)->measure(it.label) + 130;
        width = std::max(width, w);
    }
    width = std::min(width, 430.f);
    float height = menu_.items.size() * 78 + 12;
    menu_.x = std::clamp(x, 12.f, screenW - width - 12.f);
    menu_.y = std::clamp(y, (float)Metrics::statusBar + 4, screenH - Metrics::navBar - height - 8);
    menu_.open = true;
}

void UI::closeMenu() { menu_.open = false; menu_.items.clear(); }

void UI::drawMenu() {
    if (!menu_.open) return;
    float width = 360;
    for (auto& it : menu_.items) width = std::max(width, font(25)->measure(it.label) + 130);
    width = std::min(width, 430.f);
    float height = menu_.items.size() * 78 + 12;
    Rect panel(menu_.x, menu_.y, width, height);
    c.shadowAround(panel, 8, 200);
    c.fillRoundRect(panel, 3, theme.windowElevated);
    c.strokeRect(panel, theme.dialogBorder, 1);
    float y = panel.y + 6;
    for (size_t i = 0; i < menu_.items.size(); i++) {
        auto& it = menu_.items[i];
        Rect row(panel.x, y, panel.w, 78);
        bool down = pointer.down && row.contains(pointer.x, pointer.y);
        if (down) c.fillRect(row, theme.rowPressed);
        float tx = row.x + 22;
        if (it.icon != Icon::None) {
            drawIcon(c, it.icon, Rect(row.x + 20, row.cy() - 20, 40, 40),
                     it.destructive ? Color::hex(0xff6b6b) : theme.textSecondary, 2);
            tx = row.x + 78;
        }
        Color col = it.destructive ? Color::hex(0xff6b6b) : theme.textPrimary;
        font(26)->draw(c, it.label, tx, row.cy() + 9, col);
        if (it.checked) drawIcon(c, Icon::Check, Rect(row.right() - 54, row.cy() - 16, 32, 32), theme.accent, 3);
        if (pointer.pressed && row.contains(pointer.x, pointer.y)) {
            auto action = it.action;
            closeMenu();
            if (action) action();
            return;
        }
        y += 78;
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
    Color top = accent ? Color::hex(0x43bde7) : (special ? Color::hex(0x333333) : Color::hex(0x3a3a3a));
    Color bot = accent ? Color::hex(0x0e8eb6) : (special ? Color::hex(0x222222) : Color::hex(0x292929));
    if (down) { top = Color::lerp(top, Color(255, 255, 255), 0.22f); bot = Color::lerp(bot, theme.accent, 0.3f); }
    c.gradientV(r, top, bot);
    c.strokeRoundRect(r, 5, accent ? Color::hex(0xa5e6f8) : Color::hex(0x161616), 1.4f);
    if (icon != Icon::None) {
        drawIcon(c, icon, Rect(r.cx() - 17, r.cy() - 17, 34, 34),
                 accent ? Color::hex(0x06222c) : theme.textPrimary, 2.2f);
    } else {
        Color txt = accent ? Color::hex(0x06222c) : theme.textPrimary;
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
                         keyboardType_ == InputType::Email ? "Email" : "flowOS keyboard",
                   20, strip.cy() + 7, Color::hex(0x8a8a8a));
    c.fillRect(Rect(666, top, 54, 42), Color(0, 0, 0, 0));
    drawIcon(c, Icon::ChevronDown, Rect(676, top + 8, 30, 26), Color::hex(0xc8c8c8), 2);
    if (pointer.pressed && Rect(660, top, 60, 42).contains(pointer.x, pointer.y)) hideKeyboard();
    float y = top + 50;
    float m = 6, gap = 7;
    float rowH = 66;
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
