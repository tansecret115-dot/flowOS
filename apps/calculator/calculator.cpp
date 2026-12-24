#include "apps.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>

#include "shell.h"
#include "ui.h"

using namespace holo;

namespace flowos {
namespace {
// Small expression evaluator supporting the AOSP 4.0.4 Calculator simple and
// advanced pads: + - × ÷ ^ ! parentheses, sin/cos/tan/ln/log, π and e.
class ExprParser {
public:
    explicit ExprParser(const std::string& s) : s_(s) {}
    double parse(bool& ok) {
        ok = true;
        pos_ = 0;
        double v = expr(ok);
        skip();
        if (!ok || pos_ != s_.size()) ok = false;
        if (!std::isfinite(v)) ok = false;
        return ok ? v : 0;
    }
private:
    void skip() { while (pos_ < s_.size() && (s_[pos_] == ' ' || s_[pos_] == ',')) pos_++; }
    char peek() { skip(); return pos_ < s_.size() ? s_[pos_] : 0; }
    bool starts(const char* lit) {
        skip();
        size_t n = std::char_traits<char>::length(lit);
        if (s_.compare(pos_, n, lit) == 0) { pos_ += n; return true; }
        return false;
    }
    double number(bool& ok) {
        skip();
        size_t start = pos_;
        bool dot = false;
        while (pos_ < s_.size()) {
            char c = s_[pos_];
            if (c >= '0' && c <= '9') { pos_++; continue; }
            if (c == '.' && !dot) { dot = true; pos_++; continue; }
            break;
        }
        if (pos_ == start) { ok = false; return 0; }
        try {
            return std::stod(s_.substr(start, pos_ - start));
        } catch (...) { ok = false; return 0; }
    }
    double factorial(double v, bool& ok) {
        if (v < 0 || v > 170 || std::fabs(v - std::round(v)) > 1e-9) { ok = false; return 0; }
        double r = 1;
        for (int i = 2; i <= (int)std::round(v); i++) r *= i;
        return r;
    }
    double primary(bool& ok) {
        char c = peek();
        if (c == '(') {
            pos_++;
            double v = expr(ok);
            skip();
            if (peek() == ')') pos_++; else ok = false;
            return v;
        }
        if (c == 0) { ok = false; return 0; }
        // UTF-8 π = CF 80, √ = E2 88 9A.
        if ((unsigned char)s_[pos_] == 0xCF && pos_ + 1 < s_.size() && (unsigned char)s_[pos_ + 1] == 0x80) {
            pos_ += 2; return 3.14159265358979323846;
        }
        if ((unsigned char)s_[pos_] == 0xE2 && pos_ + 2 < s_.size() &&
            (unsigned char)s_[pos_ + 1] == 0x88 && (unsigned char)s_[pos_ + 2] == 0x9A) {
            pos_ += 3;
            double v = primary(ok);
            if (!ok || v < 0) { ok = false; return 0; }
            return std::sqrt(v);
        }
        if ((c >= '0' && c <= '9') || c == '.') return number(ok);
        if (s_.compare(pos_, 2, "π") == 0) { pos_ += 2; return 3.14159265358979323846; }
        if (s_.compare(pos_, 3, "√(") == 0) {
            pos_ += 3; double v = expr(ok); skip();
            if (peek() == ')') pos_++; else ok = false;
            if (!ok || v < 0) { ok = false; return 0; }
            return std::sqrt(v);
        }
        if (std::isalpha((unsigned char)c)) {
            size_t st = pos_;
            while (pos_ < s_.size() && std::isalpha((unsigned char)s_[pos_])) pos_++;
            std::string fn = s_.substr(st, pos_ - st);
            if (fn == "e") return 2.71828182845904523536;
            skip();
            if (peek() != '(') { ok = false; return 0; }
            pos_++;
            double v = expr(ok);
            skip();
            if (peek() == ')') pos_++; else ok = false;
            if (!ok) return 0;
            if (fn == "sin") return std::sin(v);
            if (fn == "cos") return std::cos(v);
            if (fn == "tan") return std::tan(v);
            if (fn == "ln") { if (v <= 0) { ok = false; return 0; } return std::log(v); }
            if (fn == "log") { if (v <= 0) { ok = false; return 0; } return std::log10(v); }
            ok = false;
            return 0;
        }
        ok = false;
        return 0;
    }
    double postfix(bool& ok) {
        double v = primary(ok);
        while (ok) {
            skip();
            if (peek() == '!') { pos_++; v = factorial(v, ok); }
            else break;
        }
        return v;
    }
    double power(bool& ok) {
        double base = postfix(ok);
        skip();
        if (ok && peek() == '^') {
            pos_++;
            double ex = unary(ok);
            if (!ok) return 0;
            return std::pow(base, ex);
        }
        return base;
    }
    double unary(bool& ok) {
        skip();
        char c = peek();
        if (c == '-') { pos_++; return -unary(ok); }
        if (c == '+') { pos_++; return unary(ok); }
        return power(ok);
    }
    double term(bool& ok) {
        double v = unary(ok);
        while (ok) {
            skip();
            bool mul = false, div = false;
            if (s_.compare(pos_, 2, "×") == 0) { pos_ += 2; mul = true; }
            else if (s_.compare(pos_, 2, "÷") == 0) { pos_ += 2; div = true; }
            else if (peek() == '*') { pos_++; mul = true; }
            else if (peek() == '/') { pos_++; div = true; }
            if (!mul && !div) break;
            double r = unary(ok);
            if (!ok || (div && r == 0)) { ok = false; return 0; }
            if (div) v /= r; else v *= r;
        }
        return v;
    }
    double expr(bool& ok) {
        double v = term(ok);
        while (ok) {
            skip();
            bool add = false, sub = false;
            if (s_.compare(pos_, 2, "−") == 0) { pos_ += 2; sub = true; }
            else if (peek() == '+') { pos_++; add = true; }
            else if (peek() == '-') { pos_++; sub = true; }
            if (!add && !sub) break;
            double r = term(ok);
            if (!ok) return 0;
            if (add) v += r; else v -= r;
        }
        return v;
    }
    const std::string& s_;
    size_t pos_ = 0;
};

std::string formatNumber(double v) {
    if (!std::isfinite(v)) return "Error";
    char buf[64];
    if (std::fabs(v - std::round(v)) < 1e-9 && std::fabs(v) < 1e15)
        std::snprintf(buf, sizeof(buf), "%.0f", v);
    else
        std::snprintf(buf, sizeof(buf), "%.10g", v);
    return buf;
}

bool isOperatorToken(const std::string& t) {
    return t == "+" || t == "−" || t == "-" || t == "×" || t == "÷" || t == "*" || t == "/" ||
           t == "^" || t == "!";
}
}  // namespace

std::string CalculatorApp::evaluate(const std::string& expr, bool& ok) const {
    ExprParser p(expr);
    double v = p.parse(ok);
    return ok ? formatNumber(v) : "Error";
}

void CalculatorApp::token(const std::string& t) {
    if (t == "CLR") {
        expr_.clear(); result_ = "0"; evaluated_ = false; error_ = false;
        return;
    }
    if (error_) {
        if (t == "DELETE") return;
        expr_.clear(); error_ = false; evaluated_ = false;
    }
    if (t == "DELETE") {
        if (!expr_.empty()) expr_.pop_back();
        if (expr_.empty()) result_ = "0";
        return;
    }
    if (t == "=") { calculate(); return; }
    if (evaluated_) {
        // Digits / constants / functions / '(' start a new calculation; an
        // operator continues from the displayed result (AOSP Logic.acceptInsert).
        bool cont = isOperatorToken(t) || t == ")";
        if (!cont) { expr_.clear(); result_ = "0"; }
        evaluated_ = false;
        error_ = false;
    }
    if (t == "sin") expr_ += "sin(";
    else if (t == "cos") expr_ += "cos(";
    else if (t == "tan") expr_ += "tan(";
    else if (t == "ln") expr_ += "ln(";
    else if (t == "log") expr_ += "log(";
    else if (t == "√") expr_ += "√(";
    else if (t == "±") {
        if (!expr_.empty() && expr_[0] == '-') expr_.erase(expr_.begin());
        else if (!expr_.empty()) expr_ = "-" + expr_;
        return;
    } else {
        expr_ += t;
    }
}

void CalculatorApp::calculate() {
    if (expr_.empty() || error_) return;
    bool ok = true;
    std::string value = evaluate(expr_, ok);
    if (!ok) {
        error_ = true;
        result_ = "Error";
        evaluated_ = false;
        expr_ = "Error";
        return;
    }
    // AOSP History.enter(base) stores the expression for up/down recall.
    historyItems_.push_back({expr_, value});
    if (historyItems_.size() > 100) historyItems_.erase(historyItems_.begin());
    expr_ = value;
    result_ = value;
    evaluated_ = true;
    error_ = false;
}

bool CalculatorApp::onBack() {
    if (advanced_) { advanced_ = false; return true; }
    if (!expr_.empty()) { expr_.clear(); result_ = "0"; evaluated_ = false; error_ = false; return true; }
    return false;
}

void CalculatorApp::draw(UI& ui) {
    // AOSP 4.0.4 Calculator: Theme.Holo.NoActionBar; #ff000000 background,
    // display row (weight 3), function row (weight 1.5), keypad (weight 10).
    ui.theme = Theme::holoDark();
    Canvas& c = ui.c;
    c.clear(Color::hex(0x000000));
    const float top = 48.f, bottom = 1184.f;
    const float totalH = bottom - top;                  // 1136 px
    const float displayH = totalH * 3.f / 14.5f;
    const float funcH = totalH * 1.5f / 14.5f;
    const float padH = totalH * 10.f / 14.5f;
    const float displayY = top;
    const float funcY = displayY + displayH;
    const float padY = funcY + funcH;

    // Display: right-aligned white 30sp text, 8dp padding (left/right/top).
    std::string shown = expr_;
    if (shown.empty()) shown = "";
    Font* df = ui.font(60);
    const float overflowW = 96.f, overflowMargin = 16.f;
    Rect dispRect(0, displayY, 720 - overflowW - overflowMargin, displayH);
    c.pushClip(dispRect);
    float dw = df->measure(shown);
    float dx = dispRect.right() - 16 - dw;
    if (dx < 16) dx = 16;
    df->draw(c, shown, dx, dispRect.cy() + 21, Color::hex(0xffffff));
    c.popClip();

    // Fake overflow button (Galaxy Nexus has no hardware menu key): 48dp wide
    // ImageButton at the right edge of the display row.
    Rect overflow(720 - overflowW, displayY, overflowW, displayH);
    {
        bool down = ui.pointer.down && overflow.contains(ui.pointer.x, ui.pointer.y) && ui.appInputEnabled;
        if (down) c.fillRect(overflow, ui.theme.rowPressed);
        drawImageAsset(c, "calc/ic_menu_overflow",
                       Rect(overflow.cx() - 32, overflow.cy() - 32, 64, 64));
        if (ui.tap(UI::id("calc.overflow"), overflow)) {
            std::vector<MenuItem> items;
            items.push_back({Icon::Delete, "Clear history", [this] { historyItems_.clear(); },
                             false, false});
            if (advanced_)
                items.push_back({Icon::None, "Basic", [this] { advanced_ = false; }, false, false});
            else
                items.push_back({Icon::None, "Advanced", [this] { advanced_ = true; }, false, false});
            ui.showMenu(400, (int)(displayY + displayH * 0.5f), std::move(items));
        }
    }

    // Function row: wide blank btn_function strip (weight 3) + CLR/DELETE
    // button (weight 1, 1dp left margin), btn_function 9-patch keyboard keys.
    Rect blank(0, funcY, 540, funcH);
    if (!drawNinePatchAsset(c, "calc/btn_keyboard_key_dark_normal_holo", blank))
        c.fillRect(blank, Color::hex(0x222222));
    Rect clearKey(542, funcY, 178, funcH);
    bool showClear = evaluated_ || error_;
    bool clearDown = ui.pointer.down && clearKey.contains(ui.pointer.x, ui.pointer.y) && ui.appInputEnabled;
    if (!drawNinePatchAsset(c, clearDown ? "calc/btn_keyboard_key_dark_pressed_holo"
                                         : "calc/btn_keyboard_key_dark_normal_holo", clearKey))
        c.fillRect(clearKey, clearDown ? Color::hex(0x076798) : Color::hex(0x222222));
    // android:textSize="15dp" (30px) on the clear/del ColorButton.
    ui.font(30)->drawCenter(c, showClear ? "CLR" : "DELETE", clearKey, Color::hex(0xffffff));
    if (ui.tap(UI::id("calc.clear"), clearKey)) token(showClear ? "CLR" : "DELETE");

    if (!advanced_) {
        const char* keys[4][4] = {
            {"7", "8", "9", "÷"},
            {"4", "5", "6", "×"},
            {"1", "2", "3", "−"},
            {".", "0", "=", "+"}
        };
        float rowH = padH / 4.f;
        for (int r = 0; r < 4; r++) {
            for (int col = 0; col < 4; col++) {
                float cellW = 720.f / 4.f;
                Rect key(col * cellW + 2, padY + r * rowH, cellW - 2, rowH);
                const std::string label = keys[r][col];
                bool digit = (label.size() == 1 && std::isdigit((unsigned char)label[0])) || label == ".";
                bool down = ui.pointer.down && key.contains(ui.pointer.x, ui.pointer.y) && ui.appInputEnabled;
                const char* asset = digit
                    ? (down ? "calc/btn_keyboard_key_light_pressed_holo"
                            : "calc/btn_keyboard_key_light_normal_holo")
                    : (down ? "calc/btn_keyboard_key_dark_pressed_holo"
                            : "calc/btn_keyboard_key_dark_normal_holo");
                if (!drawNinePatchAsset(c, asset, key)) {
                    c.fillRect(key, down ? Color::hex(0x076798)
                                         : (digit ? Color::hex(0x474747) : Color::hex(0x222222)));
                }
                // btn_digit / btn_function ColorButtons use 40dp (80px) white text.
                ui.font(76)->drawCenter(c, label, key, Color::hex(0xffffff));
                if (ui.tap(UI::id("calc.key") + r * 17 + col, key)) token(label);
            }
        }
    } else {
        // AOSP advanced_pad.xml: 4 rows x 3 columns of btn_function keys.
        static const char* keys[4][3] = {
            {"sin", "cos", "tan"},
            {"ln", "log", "!"},
            {"π", "e", "^"},
            {"(", ")", "√"}
        };
        float rowH = padH / 4.f;
        for (int r = 0; r < 4; r++) {
            for (int col = 0; col < 3; col++) {
                float cellW = 720.f / 3.f;
                Rect key(col * cellW + 2, padY + r * rowH, cellW - 2, rowH);
                const std::string label = keys[r][col];
                bool down = ui.pointer.down && key.contains(ui.pointer.x, ui.pointer.y) && ui.appInputEnabled;
                const char* asset = down ? "calc/btn_keyboard_key_dark_pressed_holo"
                                         : "calc/btn_keyboard_key_dark_normal_holo";
                if (!drawNinePatchAsset(c, asset, key)) c.fillRect(key, Color::hex(0x222222));
                bool small = (r == 0 || (r == 1 && col < 2));
                ui.font(small ? 60 : 76)->drawCenter(c, label, key, Color::hex(0xffffff));
                if (ui.tap(UI::id("calc.adv.") + r * 13 + col, key)) token(label);
            }
        }
    }
}

}  // namespace flowos
