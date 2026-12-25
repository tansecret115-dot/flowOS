#pragma once
#include <cstdint>
#include <functional>
#include <map>
#include <string>
#include <vector>

#include "holo/canvas.h"
#include "holo/font.h"
#include "holo/icons.h"
#include "holo/theme.h"
#include "flowos/services.h"
#include "platform.h"

namespace flowos {

using holo::Rect;
using holo::Color;
using holo::Icon;

enum class InputType { Text, Number, Phone, Email, Search, Password };

struct ActionItem {
    holo::Icon icon = holo::Icon::None;
    std::string label;
    std::function<void()> action;
    bool enabled = true;
    // Optional unmodified AOSP drawable (relative to assets/icons, without
    // .png), e.g. "mms/ic_menu_msg_compose_holo_dark".
    std::string asset;
};

struct ListDialogItem {
    std::string asset;
    std::string label;
    std::function<void()> action;
    bool checked = false;
};

struct DialogButton {
    std::string label;
    std::function<void()> action;
    bool primary = false;
    bool enabled = true;
};

struct MenuItem {
    holo::Icon icon = holo::Icon::None;
    std::string label;
    std::function<void()> action;
    bool destructive = false;
    bool checked = false;
};

class UI {
public:
    explicit UI(holo::Canvas& canvas) : c(canvas) {}
    void begin(holo::Canvas& canvas, holo::Fonts& fonts, holo::Theme theme, System& system,
               const PlatformInput& input, int64_t steadyMs, int64_t epochMs);
    void endFrame();

    holo::Canvas& c;
    holo::Fonts* fonts = nullptr;
    holo::Theme theme;
    System* sys = nullptr;
    int64_t now = 0;
    int64_t epoch = 0;
    int64_t frameTimeMs = 16;
    uint64_t frame = 0;
    int screenW = 720, screenH = 1280;
    Rect screen() const { return Rect(0, 0, (float)screenW, (float)screenH); }

    holo::Font* font(int size) const;
    holo::Font* medium(int size) const;
    holo::Font* bold(int size) const;
    holo::Font* light(int size) const;
    holo::Font* thin(int size) const;

    static int id(const char* tag);
    static int id(const std::string& tag);

    struct Pointer {
        float x = 0, y = 0, dx = 0, dy = 0;
        float downX = 0, downY = 0, releaseX = 0, releaseY = 0;
        bool down = false, pressed = false, released = false;
        bool dragging = false;
        int64_t downAt = 0;
    } pointer;

    bool appInputEnabled = true;
    bool systemInteractive = true;
    void setSoftKeyboard(bool open, InputType type = InputType::Text);
    void hideKeyboard();
    bool keyboardOpen() const { return keyboardOpen_; }
    InputType keyboardType() const { return keyboardType_; }
    int keyboardTop() const;
    void drawSoftKeyboard();

    // Focus / text editing.
    void focusText(int id, std::string* text, InputType type, const Rect& fieldRect, bool openKeyboard = true);
    void setFocusRect(const Rect& r) { if (focusText_) focusRect_ = r; }
    bool takeTextSubmit(int idv) {
        if (softSubmitId_ == idv) { softSubmitId_ = -1; return true; }
        return false;
    }
    void clearFocus();
    bool hasFocus() const { return focusText_ != nullptr; }
    std::string* focusedText() const { return focusText_; }

    // Core immediate-mode interaction.
    bool tap(int id, const Rect& r);
    // Tap handling for modal overlays (menus/dialogs) that must work even
    // though appInputEnabled is false while an overlay is open.
    bool overlayTap(int id, const Rect& r);
    bool longPress(int id, const Rect& r);
    bool pressedIn(const Rect& r) const;
    bool releasedIn(const Rect& r) const;
    bool hover(const Rect& r) const;
    void consumeTap() { tapConsumed_ = true; }
    bool tapConsumed() const { return tapConsumed_; }

    // Widgets.
    void actionBar(const Rect& bar, const std::string& title, bool showUp,
                   const std::vector<ActionItem>& actions,
                   std::function<void()> onUp = nullptr,
                   const std::string& subtitle = "");
    bool tabBar(const Rect& bar, const std::vector<std::string>& labels, int& selected);
    bool iconButton(int id, const Rect& box, holo::Icon icon, holo::Color color,
                    float stroke = 0.f, bool circularPress = true);
    enum class ButtonStyle { Normal, Primary, Danger, Flat };
    bool button(int id, const Rect& box, const std::string& label,
                ButtonStyle style = ButtonStyle::Normal, bool enabled = true);
    bool listItem(int id, const Rect& row, holo::Icon icon, const std::string& title,
                  const std::string& subtitle, bool chevron, bool selected = false);
    bool switchControl(int id, const Rect& box, bool& value, bool enabled = true);
    bool checkbox(int id, const Rect& box, bool& value, bool enabled = true);
    bool radio(int id, const Rect& box, bool& value, bool enabled = true);
    bool slider(int id, const Rect& box, int& value, int min, int max);
    void dropdown(int id, const Rect& box, const std::vector<std::string>& options, int selected,
                  std::function<void(int)> onSelect);
    void progressBar(const Rect& box, float fraction, bool indeterminate = false);
    void spinner(const Rect& box, holo::Color color);
    void divider(float x, float y, float w);
    void sectionHeader(const std::string& text, float x, float y);
    bool textField(int id, const Rect& bounds, std::string& text, const std::string& hint,
                   InputType type = InputType::Text, bool autofocus = false);
    // Bare EditText (no underline), matching AOSP Mms compose/recipient fields.
    bool textFieldPlain(int id, const Rect& bounds, std::string& text, const std::string& hint,
                        InputType type = InputType::Text, holo::Color hintColor = holo::Color(0,0,0,0),
                        holo::Color textColor = holo::Color(0,0,0,0));
    bool textFieldMultiline(int id, const Rect& bounds, std::string& text, const std::string& hint);
    float drawWrapped(holo::Font* font, const std::string& text, float x, float y, float maxWidth,
                      holo::Color color, float lineHeight = 0, int maxLines = 0);
    float wrappedHeight(holo::Font* font, const std::string& text, float maxWidth, float lineHeight = 0);

    // Scrolling container.
    float beginScroll(int id, const Rect& viewport, float contentHeight, float initial = 0);
    void endScroll();
    void setScrollOffset(int id, float offset);
    float scrollOffset(int id) const;
    float scrollViewportHeight(int id) const;

    // Dialogs and menus.
    bool dialogOpen() const { return dialog_.open || listDialog_.open; }
    void alert(const std::string& title, const std::string& message,
               std::function<void()> onClose = nullptr);
    void showDialog(const std::string& title, const std::string& message,
                    std::vector<DialogButton> buttons, bool cancelable = true,
                    std::function<void()> onDismiss = nullptr);
    void confirm(const std::string& title, const std::string& message,
                 const std::string& confirmLabel, std::function<void()> onConfirm,
                 std::function<void()> onCancel = nullptr);
    void showListDialog(const std::string& title, const std::string& iconAsset,
                        std::vector<ListDialogItem> items, bool cancelable = true,
                        std::function<void()> onDismiss = nullptr);
    void closeDialog();
    void drawDialog();

    bool menuOpen() const { return menu_.open; }
    void showMenu(float x, float y, std::vector<MenuItem> items);
    void closeMenu();
    void drawMenu();
    bool anyOverlay() const { return dialogOpen() || menuOpen(); }

    // Toast is drawn by the shell; the UI queues messages.
    void toast(const std::string& text, int64_t durationMs = 2500);
    struct Toast { std::string text; int64_t until; };
    std::vector<Toast> toasts;

    std::string clockText(bool includeAmPm = true) const;
    std::string dateText() const;

private:
    void applyTypedText(char c);
    void applyBackspace();
    void applyEnter();
    void ensureFocusVisible();
    void drawDialogButton(const Rect& r, const DialogButton& b, int index);
    void drawKey(float x, float y, float w, float h, const std::string& label,
                 int keyId, bool special = false, bool accent = false, holo::Icon icon = holo::Icon::None);

    struct DialogState {
        bool open = false;
        std::string title, message;
        std::vector<DialogButton> buttons;
        bool cancelable = true;
        std::function<void()> onDismiss;
    } dialog_;
    void drawListDialog();
    struct MenuState {
        bool open = false;
        float x = 0, y = 0;
        std::vector<MenuItem> items;
    } menu_;
    struct ListDialogState {
        bool open = false;
        std::string title, iconAsset;
        std::vector<ListDialogItem> items;
        bool cancelable = true;
        std::function<void()> onDismiss;
    } listDialog_;

    bool keyboardOpen_ = false;
    InputType keyboardType_ = InputType::Text;
    bool keyboardShift_ = false;
    bool keyboardSymbols_ = false;
    std::string softQueue_;
    bool softBackspace_ = false;
    bool softEnter_ = false;
    int softSubmitId_ = -1;

    std::string* focusText_ = nullptr;
    int focusId_ = -1;
    int focusCursor_ = 0;
    Rect focusRect_;
    bool focusJustSet_ = false;

    int activeId_ = 0;
    bool longPressFired_ = false;
    bool tapConsumed_ = false;
    bool tapSuppressed_ = false;

    float prevX_ = 0, prevY_ = 0;
    bool hadPointer_ = false;

    struct ScrollState { float offset = 0; bool dragging = false; int64_t lastTouch = 0; };
    std::map<int, ScrollState> scrolls_;
    int scrollId_ = -1;
    Rect scrollViewport_;
    float scrollContent_ = 0, scrollStartY_ = 0, scrollStartOffset_ = 0;
    float scrollGlowTop_ = 0.f, scrollGlowBottom_ = 0.f;
    bool scrollPushed_ = false;
    bool scrollMoved_ = false;
    int64_t kbdHideAt_ = 0;
};

}  // namespace flowos
