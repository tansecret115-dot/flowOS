#include "apps.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>

#include "shell.h"
#include "ui.h"

using namespace holo;

namespace flowos {
namespace {
class ExprParser {
public:
    explicit ExprParser(const std::string& s) : s_(s) {}
    double parse(bool& ok) {
        ok = true;
        pos_ = 0;
        double v = expr(ok);
        skip();
        if (!ok || pos_ != s_.size()) ok = false;
        return v;
    }
private:
    void skip() { while (pos_ < s_.size() && (s_[pos_] == ' ' || s_[pos_] == ',')) pos_++; }
    char peek() { skip(); return pos_ < s_.size() ? s_[pos_] : 0; }
    double number(bool& ok) {
        skip();
        bool neg = false;
        if (peek() == '-') { neg = true; pos_++; }
        else if (peek() == '+') pos_++;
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
            double v = std::stod(s_.substr(start, pos_ - start));
            return neg ? -v : v;
        } catch (...) { ok = false; return 0; }
    }
    double factor(bool& ok) {
        if (peek() == '(') {
            pos_++;
            double v = expr(ok);
            skip();
            if (peek() == ')') pos_++;
            else ok = false;
            return v;
        }
        return number(ok);
    }
    double term(bool& ok) {
        double v = factor(ok);
        while (ok) {
            char c = peek();
            if (c == '*' || c == '×' || c == '/') {
                pos_++;
                double r = factor(ok);
                if (!ok || (c == '/' && r == 0)) { ok = false; return 0; }
                if (c == '/') v /= r; else v *= r;
            } else break;
        }
        return v;
    }
    double expr(bool& ok) {
        double v = term(ok);
        while (ok) {
            char c = peek();
            if (c == '+' || c == '-' || c == '−') {
                pos_++;
                double r = term(ok);
                if (!ok) return 0;
                if (c == '+') v += r; else v -= r;
            } else break;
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
}  // namespace

std::string CalculatorApp::evaluate(const std::string& expr, bool& ok) const {
    ExprParser p(expr);
    double v = p.parse(ok);
    return ok ? formatNumber(v) : "Error";
}

void CalculatorApp::token(const std::string& t) {
    if (evaluated_) {
        bool digit = !t.empty() && (std::isdigit((unsigned char)t[0]) || t == ".");
        if (digit) expr_.clear();
        evaluated_ = false;
        error_ = false;
    }
    if (t == "AC") { expr_.clear(); result_ = "0"; error_ = false; return; }
    if (t == "DEL") { if (!expr_.empty()) expr_.pop_back(); return; }
    if (t == "=") { calculate(); return; }
    if (t == "±") {
        if (!expr_.empty() && expr_[0] == '-') expr_.erase(expr_.begin());
        else if (!expr_.empty()) expr_ = "-" + expr_;
        bool ok = true;
        std::string preview = evaluate(expr_, ok);
        if (ok) result_ = preview;
        return;
    }
    expr_ += t;
    bool ok = true;
    std::string preview = evaluate(expr_, ok);
    if (ok) result_ = preview;
}

void CalculatorApp::calculate() {
    if (expr_.empty()) return;
    bool ok = true;
    std::string value = evaluate(expr_, ok);
    if (!ok) { error_ = true; result_ = "Error"; return; }
    error_ = false;
    result_ = value;
    evaluated_ = true;
    historyItems_.push_back({expr_, value});
    if (historyItems_.size() > 30) historyItems_.erase(historyItems_.begin());
    expr_ = value;
}

bool CalculatorApp::onBack() {
    if (history_) { history_ = false; return true; }
    if (!expr_.empty()) { expr_.clear(); result_ = "0"; error_ = false; return true; }
    return false;
}

void CalculatorApp::draw(UI& ui) {
    // Holo Calculator keeps the dark keypad/display palette in both themes.
    if (!ui.theme.dark) ui.theme = holo::Theme::holoDark();
    Canvas& c = ui.c;
    c.clear(ui.theme.window);
    if (history_) {
        ui.actionBar(Rect(0, 48, 720, 96), "History", true,
                     {{Icon::Delete, "Clear", [this] { historyItems_.clear(); }, !historyItems_.empty()}},
                     [this] { history_ = false; });
        float contentH = std::max(1040.f, (float)historyItems_.size() * 122.f);
        float y = ui.beginScroll(UI::id("calc.history"), Rect(0, 144, 720, 1040), contentH, 0);
        if (historyItems_.empty()) {
            ui.font(24)->drawCenter(c, "No calculations yet", Rect(0, 380, 720, 40),
                                    ui.theme.textSecondary);
        }
        for (auto it = historyItems_.rbegin(); it != historyItems_.rend(); ++it) {
            Rect row(0, y, 720, 121);
            if (ui.pointer.down && row.contains(ui.pointer.x, ui.pointer.y))
                c.fillRect(row, ui.theme.rowPressed);
            ui.font(22)->draw(c, ui.font(22)->ellipsize(it->first, 620), 28, y + 46,
                              ui.theme.textSecondary);
            ui.medium(32)->drawRightCenter(c, it->second, 692, Rect(0, y + 54, 720, 50),
                                           ui.theme.textPrimary);
            c.fillRect(Rect(28, y + 120, 664, 1), ui.theme.divider);
            if (ui.pointer.released && row.contains(ui.pointer.x, ui.pointer.y) &&
                !ui.pointer.dragging) {
                expr_ = it->second;
                result_ = it->second;
                evaluated_ = true;
                history_ = false;
            }
            y += 122;
        }
        ui.endScroll();
        return;
    }

    ui.actionBar(Rect(0, 48, 720, 96), "Calculator", false,
                 {{Icon::History, "History", [this] { history_ = !history_; }, !historyItems_.empty()}});
    float top = 144;
    c.gradientV(Rect(0, top, 720, 250), Color::hex(0x131313), Color::hex(0x050505));
    c.fillRect(Rect(0, top + 248, 720, 2), ui.theme.accent.withAlpha(100));
    ui.font(25)->drawRightCenter(c, ui.font(25)->ellipsize(expr_, 650), 690,
                                Rect(0, top + 45, 720, 40), ui.theme.textSecondary);
    ui.light(64)->drawRightCenter(c, ui.font(60)->ellipsize(result_, 650), 690,
                                 Rect(0, top + 100, 720, 100),
                                 error_ ? Color::hex(0xff6666) : ui.theme.textPrimary);
    ui.font(16)->drawRightCenter(c, error_ ? "INVALID EXPRESSION" : "HOLO CALCULATOR",
                                690, Rect(0, top + 200, 720, 24), Color(255, 255, 255, 70));

    const char* keys[5][4] = {
        {"AC", "±", "%", "÷"},
        {"7", "8", "9", "×"},
        {"4", "5", "6", "−"},
        {"1", "2", "3", "+"},
        {"0", ".", "DEL", "="}
    };
    float margin = 20, gap = 12;
    float kw = (720 - margin * 2 - gap * 3) / 4;
    float kh = 124;
    float startY = 430;
    for (int r = 0; r < 5; r++) {
        for (int col = 0; col < 4; col++) {
            Rect key(margin + col * (kw + gap), startY + r * (kh + gap), kw, kh);
            const std::string label = keys[r][col];
            bool op = label == "÷" || label == "×" || label == "−" || label == "+" || label == "%";
            bool down = ui.pointer.down && key.contains(ui.pointer.x, ui.pointer.y) && ui.appInputEnabled;
            if (label == "=") {
                c.gradientV(key, Color::hex(0x33b5e5), Color::hex(0x0099cc));
                c.strokeRoundRect(key, 4, Color::hex(0x6bd0f0), 2);
            } else {
                c.gradientV(key, down ? Color::hex(0x444444) : Color::hex(0x323232),
                            down ? Color::hex(0x242424) : Color::hex(0x1b1b1b));
                c.strokeRoundRect(key, 4, label == "AC" ? Color::hex(0x7a3a36) : Color::hex(0x3e3e3e), 1);
            }
            Color tc = (label == "=") ? Color::hex(0xf3f3f3) :
                       (label == "AC" ? Color::hex(0xff8c82) :
                        (op ? ui.theme.accent : ui.theme.textPrimary));
            if (label == "DEL") drawIcon(c, Icon::Backspace, Rect(key.cx() - 24, key.cy() - 24, 48, 48), tc, 2.2f);
            else ui.medium(label == "=" ? 34 : 30)->drawCenter(c, label, key, tc);
            if (ui.tap(UI::id("calc.key") + r * 11 + col, key)) token(label);
        }
    }
}

}  // namespace flowos
