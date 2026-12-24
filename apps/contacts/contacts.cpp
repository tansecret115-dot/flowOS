#include "apps.h"

#include <algorithm>
#include <cctype>

#include "shell.h"
#include "ui.h"

using namespace holo;

namespace flowos {
namespace {
std::string initialOf(const std::string& name) {
    for (char c : name) {
        if (c != ' ') {
            char b[2] = {(char)toupper((unsigned char)c), 0};
            return b;
        }
    }
    return "?";
}
bool startsWithNoCase(const std::string& s, const std::string& prefix) {
    return lower(s).rfind(lower(prefix), 0) == 0;
}
}  // namespace

void ContactsApp::onResume() {
    int id = shell().requestedContact();
    if (id > 0) {
        if (auto* c = shell().system().contacts.byId(id)) {
            selectedId_ = id;
            screen_ = Screen::Detail;
            searchMode_ = false;
        }
    }
}

bool ContactsApp::onBack() {
    if (screen_ == Screen::Edit) {
        screen_ = editingNew_ ? Screen::List : Screen::Detail;
        shell().ui().clearFocus();
        shell().ui().hideKeyboard();
        return true;
    }
    if (screen_ == Screen::Detail) {
        screen_ = Screen::List;
        return true;
    }
    if (searchMode_) {
        searchMode_ = false;
        search_.clear();
        shell().ui().clearFocus();
        shell().ui().hideKeyboard();
        return true;
    }
    return false;
}

void ContactsApp::startNewContact() {
    editingNew_ = true;
    editName_.clear();
    editNumber_.clear();
    editEmail_.clear();
    selectedId_ = -1;
    screen_ = Screen::Edit;
    shell().ui().clearFocus();
}

void ContactsApp::draw(UI& ui) {
    Canvas& c = ui.c;
    c.clear(ui.theme.window);
    switch (screen_) {
        case Screen::List: drawList(ui); break;
        case Screen::Detail: drawDetail(ui); break;
        default: drawEdit(ui); break;
    }
}

void ContactsApp::drawList(UI& ui) {
    Canvas& c = ui.c;
    auto& sys = shell().system();
    std::vector<ActionItem> actions;
    actions.push_back({Icon::Search, "Search", [this] {
        searchMode_ = true;
        focusSearch_ = true;
        shell().ui().clearFocus();
    }});
    actions.push_back({Icon::Add, "Add contact", [this] { startNewContact(); }});
    ui.actionBar(Rect(0, 48, 720, 96), "People", false, actions);
    float top = 144;
    if (searchMode_) {
        Rect field(32, 158, 656, 64);
        if (focusSearch_) {
            ui.focusText(UI::id("contacts.search"), &search_, InputType::Search, field, true);
            focusSearch_ = false;
        }
        ui.textField(UI::id("contacts.search"), field, search_, "Search people", InputType::Search);
        top = 240;
    }
    auto contacts = sys.contacts.search(searchMode_ ? search_ : "");
    float contentH = 20;
    char lastLetter = 0;
    for (auto* ct : contacts) {
        char letter = ct->name.empty() ? '#' : (char)toupper((unsigned char)ct->name[0]);
        if (!searchMode_ && letter != lastLetter) { contentH += 46; lastLetter = letter; }
        contentH += 112;
    }
    contentH += 40;
    float y = ui.beginScroll(UI::id("contacts.list"), Rect(0, top, 720, 1184 - top),
                             std::max(1184.f - top, contentH), 0);
    lastLetter = 0;
    if (contacts.empty()) {
        ui.font(24)->drawCenter(c, searchMode_ ? "No matching contacts" : "No contacts",
                                Rect(0, y + 60, 720, 40), ui.theme.textSecondary);
        ui.font(19)->drawCenter(c, "Tap + to add a contact", Rect(0, y + 110, 720, 30),
                                ui.theme.textSecondary);
    }
    for (auto* ct : contacts) {
        char letter = ct->name.empty() ? '#' : (char)toupper((unsigned char)ct->name[0]);
        if (!searchMode_ && letter != lastLetter) {
            ui.bold(24)->draw(c, std::string(1, letter), 28, y + 32, ui.theme.accent, 1.0f);
            y += 46;
            lastLetter = letter;
        }
        Rect row(0, y, 720, 112);
        bool down = ui.pointer.down && row.contains(ui.pointer.x, ui.pointer.y);
        if (down) c.fillRect(row, ui.theme.rowPressed);
        c.fillCircle(64, y + 56, 32, palette::avatarColor(ct->colorIndex));
        ui.medium(26)->drawCenter(c, initialOf(ct->name), Rect(32, y + 24, 64, 64), Color::hex(0xffffff));
        ui.font(32)->draw(c, ct->name, 118, y + 50, ui.theme.textPrimary);
        ui.font(26)->draw(c, prettyNumber(ct->number), 118, y + 84, ui.theme.textSecondary);
        drawIcon(c, Icon::ChevronRight, Rect(672, y + 44, 26, 26), ui.theme.textSecondary.withAlpha(160), 2);
        c.fillRect(Rect(32, y + 111, 656, 1), ui.theme.divider);
        if (ui.tap(UI::id("contacts.row.") + ct->id * 43, row)) {
            selectedId_ = ct->id;
            screen_ = Screen::Detail;
            ui.clearFocus();
            ui.hideKeyboard();
        }
        y += 112;
    }
    ui.endScroll();
}

void ContactsApp::drawDetail(UI& ui) {
    Canvas& c = ui.c;
    auto& contacts = shell().system().contacts;
    Contact* ct = contacts.byId(selectedId_);
    if (!ct) { screen_ = Screen::List; return; }
    std::vector<ActionItem> actions;
    actions.push_back({Icon::Edit, "Edit contact", [this] {
        auto* c2 = shell().system().contacts.byId(selectedId_);
        if (!c2) return;
        editingNew_ = false;
        editName_ = c2->name;
        editNumber_ = c2->number;
        editEmail_ = c2->email;
        screen_ = Screen::Edit;
        shell().ui().clearFocus();
    }});
    actions.push_back({Icon::Delete, "Delete contact", [this, &ui] {
        ui.confirm("Delete contact", "Remove this contact from flowOS?", "Delete", [this] {
            shell().system().contacts.remove(selectedId_);
            selectedId_ = -1;
            screen_ = Screen::List;
        });
    }});
    ui.actionBar(Rect(0, 48, 720, 96), "People", true, actions, [this] { screen_ = Screen::List; });

    float y = 180;
    c.fillCircle(360, y + 100, 105, palette::avatarColor(ct->colorIndex));
    ui.light(96)->drawCenter(c, initialOf(ct->name), Rect(255, y + 10, 210, 190),
                             Color::hex(0xffffff));
    ui.light(42)->drawCenter(c, ct->name, Rect(0, y + 230, 720, 56), ui.theme.textPrimary);
    ui.font(24)->drawCenter(c, prettyNumber(ct->number), Rect(0, y + 292, 720, 34),
                            ui.theme.textSecondary);
    // Favorite toggle.
    Rect star(558, y + 30, 58, 58);
    bool favorite = ct->favorite;
    drawIcon(c, favorite ? Icon::Star : Icon::Favorite, star.inset(10),
             favorite ? Color::hex(0xffc24b) : ui.theme.textSecondary, 2.4f);
    if (ui.tap(UI::id("contacts.favorite"), star)) {
        ct->favorite = !ct->favorite;
        contacts.update(*ct);
    }
    Rect call(90, y + 360, 250, 84), msg(380, y + 360, 250, 84);
    if (ui.button(UI::id("contacts.call"), call, "Call", UI::ButtonStyle::Primary))
        shell().callNumber(ct->number);
    if (ui.button(UI::id("contacts.msg"), msg, "Message", UI::ButtonStyle::Normal))
        shell().composeTo(ct->number);

    float ly = y + 500;
    ui.sectionHeader("Contact details", 32, ly);
    ly += 50;
    c.fillRect(Rect(32, ly, 656, 104), ui.theme.textPrimary.withAlpha(8));
    drawIcon(c, Icon::Phone, Rect(52, ly + 28, 48, 48), ui.theme.accent, 2.2f);
    ui.font(20)->draw(c, "MOBILE", 124, ly + 40, ui.theme.textSecondary);
    ui.font(28)->draw(c, prettyNumber(ct->number), 124, ly + 76, ui.theme.textPrimary);
    ly += 116;
    if (!ct->email.empty()) {
        c.fillRect(Rect(32, ly, 656, 104), ui.theme.textPrimary.withAlpha(8));
        drawIcon(c, Icon::Message, Rect(52, ly + 28, 48, 48), ui.theme.accent, 2.2f);
        ui.font(20)->draw(c, "EMAIL", 124, ly + 40, ui.theme.textSecondary);
        ui.font(25)->draw(c, ct->email, 124, ly + 76, ui.theme.textPrimary);
        ly += 116;
    }
    ui.font(17)->draw(c, "Stored in persistent flowOS storage", 32, ly + 40,
                      ui.theme.textSecondary);
}

void ContactsApp::drawEdit(UI& ui) {
    Canvas& c = ui.c;
    auto& contacts = shell().system().contacts;
    ActionItem save{Icon::Check, "Save", [this, &contacts] {
        std::string name = trim(editName_);
        std::string num = trim(editNumber_);
        if (num.empty()) { shell().toast("A phone number is required"); return; }
        if (name.empty()) name = prettyNumber(num);
        if (editingNew_) {
            int id = contacts.add(name, num, trim(editEmail_));
            selectedId_ = id;
        } else {
            Contact* ct = contacts.byId(selectedId_);
            if (!ct) return;
            ct->name = name;
            ct->number = num;
            ct->email = trim(editEmail_);
            contacts.update(*ct);
        }
        shell().ui().clearFocus();
        shell().ui().hideKeyboard();
        screen_ = Screen::Detail;
    }, true};
    ui.actionBar(Rect(0, 48, 720, 96), editingNew_ ? "New contact" : "Edit contact", true,
                 {save}, [this] {
                     screen_ = editingNew_ ? Screen::List : Screen::Detail;
                     shell().ui().clearFocus();
                     shell().ui().hideKeyboard();
                 });
    float y = 190;
    ui.sectionHeader("Name", 32, y);
    y += 50;
    ui.textField(UI::id("contacts.edit.name"), Rect(32, y, 656, 66), editName_, "Full name");
    y += 120;
    ui.sectionHeader("Phone", 32, y);
    y += 50;
    ui.textField(UI::id("contacts.edit.number"), Rect(32, y, 656, 66), editNumber_,
                 "Phone number", InputType::Phone);
    y += 120;
    ui.sectionHeader("Email", 32, y);
    y += 50;
    ui.textField(UI::id("contacts.edit.email"), Rect(32, y, 656, 66), editEmail_,
                 "Email address", InputType::Email);
    y += 150;
    ui.font(18)->draw(c, "Contacts and call/SMS history are stored inside the VM.",
                      32, y, ui.theme.textSecondary);
    if (!editingNew_) {
        y += 56;
        Rect del(32, y, 260, 76);
        if (ui.button(UI::id("contacts.edit.delete"), del, "Delete contact", UI::ButtonStyle::Danger)) {
            std::string name = editName_;
            ui.confirm("Delete contact", "Remove " + name + " from flowOS?", "Delete", [this] {
                shell().system().contacts.remove(selectedId_);
                selectedId_ = -1;
                screen_ = Screen::List;
            });
        }
    }
}

}  // namespace flowos
