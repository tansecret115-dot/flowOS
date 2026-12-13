#include "flowos/services.h"

#include <algorithm>
#include <ctime>
#include <sstream>

namespace flowos {

void ContactsService::load() {
    contacts_.clear();
    nextId_ = 1;
    if (!store_ || !store_->exists("contacts/contacts.tsv")) return;
    std::string data;
    store_->read("contacts/contacts.tsv", data);
    std::istringstream in(data);
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#') continue;
        auto f = splitEscaped(line);
        if (f.size() < 6) continue;
        Contact c;
        try {
            c.id = std::stoi(f[0]);
            c.favorite = f[4] == "1";
            c.colorIndex = std::stoi(f[5]);
            c.created = f.size() > 6 ? std::stoll(f[6]) : 0;
        } catch (...) { continue; }
        c.name = f[1];
        c.number = f[2];
        c.email = f[3];
        contacts_.push_back(c);
        nextId_ = std::max(nextId_, c.id + 1);
    }
}

void ContactsService::save() {
    if (!store_) return;
    std::string data = "# flowOS contacts v1\n# id,name,number,email,favorite,color,created\n";
    for (auto& c : contacts_) {
        data += joinEscaped({std::to_string(c.id), c.name, c.number, c.email,
                             c.favorite ? "1" : "0", std::to_string(c.colorIndex),
                             std::to_string(c.created)}) + "\n";
    }
    store_->write("contacts/contacts.tsv", data);
}

void ContactsService::init(Store& store) {
    store_ = &store;
    store.mkdirs("contacts");
    load();
}

std::vector<const Contact*> ContactsService::sorted() const {
    std::vector<const Contact*> out;
    for (auto& c : contacts_) out.push_back(&c);
    std::sort(out.begin(), out.end(), [](const Contact* a, const Contact* b) {
        return lower(a->name) < lower(b->name);
    });
    return out;
}

Contact* ContactsService::byId(int id) {
    for (auto& c : contacts_) if (c.id == id) return &c;
    return nullptr;
}

const Contact* ContactsService::byId(int id) const {
    for (auto& c : contacts_) if (c.id == id) return &c;
    return nullptr;
}

Contact* ContactsService::byNumber(const std::string& number) {
    for (auto& c : contacts_) if (sameNumber(c.number, number)) return &c;
    return nullptr;
}

const Contact* ContactsService::byNumber(const std::string& number) const {
    for (auto& c : contacts_) if (sameNumber(c.number, number)) return &c;
    return nullptr;
}

std::vector<const Contact*> ContactsService::search(const std::string& query) const {
    std::string q = lower(trim(query));
    if (q.empty()) return sorted();
    std::string qd = normalizeNumber(q);
    std::vector<const Contact*> out;
    for (auto& c : contacts_) {
        if (lower(c.name).find(q) != std::string::npos ||
            lower(c.email).find(q) != std::string::npos ||
            (!qd.empty() && normalizeNumber(c.number).find(qd) != std::string::npos))
            out.push_back(&c);
    }
    std::sort(out.begin(), out.end(), [](const Contact* a, const Contact* b) {
        return lower(a->name) < lower(b->name);
    });
    return out;
}

int ContactsService::add(const std::string& name, const std::string& number, const std::string& email) {
    Contact c;
    c.id = nextId_++;
    c.name = trim(name);
    c.number = number;
    c.email = email;
    c.created = (int64_t)time(nullptr);
    c.colorIndex = c.id % 8;
    if (c.name.empty()) c.name = prettyNumber(number);
    contacts_.push_back(c);
    save();
    return c.id;
}

bool ContactsService::update(const Contact& c) {
    for (auto& existing : contacts_) {
        if (existing.id == c.id) { existing = c; save(); return true; }
    }
    return false;
}

bool ContactsService::remove(int id) {
    auto it = std::remove_if(contacts_.begin(), contacts_.end(), [id](const Contact& c) { return c.id == id; });
    if (it == contacts_.end()) return false;
    contacts_.erase(it, contacts_.end());
    save();
    return true;
}

std::string ContactsService::displayName(const std::string& number) const {
    if (const Contact* c = byNumber(number)) return c->name;
    return prettyNumber(number);
}

}  // namespace flowos
