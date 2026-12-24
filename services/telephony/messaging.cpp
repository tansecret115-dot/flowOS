#include "flowos/services.h"

#include <algorithm>
#include <chrono>
#include <sstream>

namespace flowos {
namespace {
int64_t nowMs() {
    using namespace std::chrono;
    return duration_cast<milliseconds>(system_clock::now().time_since_epoch()).count();
}
}  // namespace

void MessagingService::init(Store& store, Settings& settings, ContactsService& contacts) {
    store_ = &store;
    settings_ = &settings;
    contacts_ = &contacts;
    store.mkdirs("messages");
    threads_.clear();
    nextThreadId_ = 1;
    std::string index;
    if (store.read("messages/threads.tsv", index)) {
        std::istringstream in(index);
        std::string line;
        while (std::getline(in, line)) {
            if (line.empty() || line[0] == '#') continue;
            auto f = splitEscaped(line);
            if (f.size() < 6) continue;
            SmsThread t;
            try {
                t.id = std::stoi(f[0]);
                t.contactId = std::stoi(f[2]);
                t.updated = std::stoll(f[3]);
                t.unread = std::stoi(f[4]);
            } catch (...) { continue; }
            t.number = f[1];
            t.draft = f[5];
            if (const Contact* c = contacts.byNumber(t.number)) t.contactId = c->id;
            std::string mdata;
            if (store.read("messages/thread_" + std::to_string(t.id) + ".tsv", mdata)) {
                std::istringstream min(mdata);
                std::string ml;
                while (std::getline(min, ml)) {
                    if (ml.empty() || ml[0] == '#') continue;
                    auto mf = splitEscaped(ml);
                    if (mf.size() < 5) continue;
                    SmsMessage m;
                    try {
                        m.id = std::stoi(mf[0]);
                        m.time = std::stoll(mf[1]);
                        m.direction = (SmsDirection)std::stoi(mf[2]);
                        m.status = (SmsStatus)std::stoi(mf[4]);
                    } catch (...) { continue; }
                    m.body = mf[3];
                    if (mf.size() >= 8) {
                        m.attachmentKind = mf[5];
                        m.attachmentName = mf[6];
                        m.attachmentDetail = mf[7];
                    }
                    t.messages.push_back(m);
                    t.nextMessageId = std::max(t.nextMessageId, m.id + 1);
                }
            }
            threads_.push_back(t);
            nextThreadId_ = std::max(nextThreadId_, t.id + 1);
        }
    }
}

std::vector<SmsThread*> MessagingService::threadsSorted() {
    std::vector<SmsThread*> out;
    for (auto& t : threads_) out.push_back(&t);
    std::sort(out.begin(), out.end(), [](const SmsThread* a, const SmsThread* b) {
        return a->updated > b->updated;
    });
    return out;
}

SmsThread* MessagingService::thread(int id) {
    for (auto& t : threads_) if (t.id == id) return &t;
    return nullptr;
}

const SmsThread* MessagingService::thread(int id) const {
    for (auto& t : threads_) if (t.id == id) return &t;
    return nullptr;
}

SmsThread* MessagingService::threadForNumber(const std::string& number) {
    for (auto& t : threads_) if (sameNumber(t.number, number)) return &t;
    return nullptr;
}

int MessagingService::openThread(const std::string& number) {
    SmsThread* t = threadForNumber(number);
    if (t) return t->id;
    SmsThread nt;
    nt.id = nextThreadId_++;
    nt.number = number;
    nt.contactId = contacts_ ? (contacts_->byNumber(number) ? contacts_->byNumber(number)->id : -1) : -1;
    nt.updated = nowMs();
    threads_.push_back(nt);
    saveIndex();
    return nt.id;
}

void MessagingService::saveThread(SmsThread& t) {
    std::string data = "# flowOS messages v1\n# id,time,direction,body,status,attachKind,attachName,attachDetail\n";
    for (auto& m : t.messages) {
        data += joinEscaped({std::to_string(m.id), std::to_string(m.time),
                             std::to_string((int)m.direction), m.body,
                             std::to_string((int)m.status), m.attachmentKind,
                             m.attachmentName, m.attachmentDetail}) + "\n";
    }
    store_->write("messages/thread_" + std::to_string(t.id) + ".tsv", data);
    saveIndex();
}

void MessagingService::saveIndex() {
    std::string data = "# flowOS message threads v1\n# id,number,contactId,updated,unread,draft\n";
    for (auto& t : threads_) {
        data += joinEscaped({std::to_string(t.id), t.number, std::to_string(t.contactId),
                             std::to_string(t.updated), std::to_string(t.unread), t.draft}) + "\n";
    }
    store_->write("messages/threads.tsv", data);
}

void MessagingService::send(int threadId, const std::string& text,
                            const std::string& attachmentKind,
                            const std::string& attachmentName,
                            const std::string& attachmentDetail) {
    SmsThread* t = thread(threadId);
    if (!t) return;
    if (trim(text).empty() && attachmentKind.empty()) return;
    SmsMessage m;
    m.id = t->nextMessageId++;
    m.time = nowMs();
    m.direction = SmsDirection::Outgoing;
    m.status = SmsStatus::Sent;
    m.body = text;
    m.attachmentKind = attachmentKind;
    m.attachmentName = attachmentName;
    m.attachmentDetail = attachmentDetail;
    t->messages.push_back(m);
    t->updated = m.time;
    saveThread(*t);
    Pending p;
    p.threadId = t->id;
    p.messageId = m.id;
    p.due = m.time + 1400;
    p.autoReply = false;
    p.replyNumber = t->number;
    bool autoReply = settings_ && settings_->getBool("sim_autoreply", true) &&
                     contacts_ && contacts_->byNumber(t->number) != nullptr;
    p.replyText = autoReply ? autoReplyFor(text, contacts_->displayName(t->number)) : "";
    pending_.push_back(p);
    if (autoReply) {
        Pending r;
        r.threadId = t->id;
        r.messageId = -1;
        r.due = m.time + 3600 + (int64_t)(m.id * 173 % 2200);
        r.autoReply = true;
        r.replyNumber = t->number;
        r.replyText = autoReplyFor(text, contacts_->displayName(t->number));
        pending_.push_back(r);
    }
    if (onChanged_) onChanged_();
}

void MessagingService::receive(const std::string& number, const std::string& text) {
    int id = openThread(number);
    SmsThread* t = thread(id);
    if (!t) return;
    SmsMessage m;
    m.id = t->nextMessageId++;
    m.time = nowMs();
    m.direction = SmsDirection::Incoming;
    m.status = SmsStatus::Received;
    m.body = text;
    t->messages.push_back(m);
    t->updated = m.time;
    t->unread++;
    if (contacts_ && contacts_->byNumber(number)) t->contactId = contacts_->byNumber(number)->id;
    lastSimSender_ = contacts_ ? contacts_->displayName(number) : prettyNumber(number);
    saveThread(*t);
    if (onIncoming_) onIncoming_(id);
    if (onChanged_) onChanged_();
}

void MessagingService::markRead(int threadId) {
    SmsThread* t = thread(threadId);
    if (!t || t->unread == 0) return;
    t->unread = 0;
    saveIndex();
    if (onThreadRead_) onThreadRead_(threadId);
    if (onChanged_) onChanged_();
}

void MessagingService::markAllRead() {
    bool changed = false;
    for (auto& t : threads_) if (t.unread) { t.unread = 0; changed = true; }
    if (changed) saveIndex();
}

bool MessagingService::deleteMessage(int threadId, int messageId) {
    SmsThread* t = thread(threadId);
    if (!t) return false;
    auto it = std::remove_if(t->messages.begin(), t->messages.end(),
                             [messageId](const SmsMessage& m) { return m.id == messageId; });
    if (it == t->messages.end()) return false;
    t->messages.erase(it, t->messages.end());
    saveThread(*t);
    if (onChanged_) onChanged_();
    return true;
}

bool MessagingService::deleteThread(int threadId) {
    auto it = std::remove_if(threads_.begin(), threads_.end(),
                             [threadId](const SmsThread& t) { return t.id == threadId; });
    if (it == threads_.end()) return false;
    threads_.erase(it, threads_.end());
    store_->remove("messages/thread_" + std::to_string(threadId) + ".tsv");
    saveIndex();
    if (onThreadRead_) onThreadRead_(threadId);
    if (onChanged_) onChanged_();
    return true;
}

int MessagingService::unreadCount() const {
    int n = 0;
    for (auto& t : threads_) n += t.unread;
    return n;
}

void MessagingService::tick(int64_t nowEpochMs) {
    bool changed = false;
    std::vector<Pending> replies;
    auto it = pending_.begin();
    while (it != pending_.end()) {
        if (nowEpochMs < it->due) { ++it; continue; }
        if (it->autoReply) {
            replies.push_back(*it);
        } else {
            SmsThread* t = thread(it->threadId);
            if (t) {
                for (auto& m : t->messages) {
                    if (m.id == it->messageId && m.status == SmsStatus::Sent) {
                        m.status = SmsStatus::Delivered;
                        saveThread(*t);
                        changed = true;
                        break;
                    }
                }
            }
        }
        it = pending_.erase(it);
    }
    for (auto& r : replies) {
        receive(r.replyNumber, r.replyText);
        changed = true;
    }
    if (changed && onChanged_) onChanged_();
}

std::string MessagingService::autoReplyFor(const std::string& body, const std::string& name) {
    std::string b = lower(body);
    if (b.find("dinner") != std::string::npos || b.find("tonight") != std::string::npos)
        return "Sounds good. See you at 7?";
    if (b.find("call") != std::string::npos)
        return "Can't talk right now - text me in a bit?";
    if (b.find("lte") != std::string::npos || b.find("network") != std::string::npos)
        return "The simulated LTE is holding up surprisingly well.";
    if (b.find("demo") != std::string::npos || b.find("flowos") != std::string::npos)
        return "This Holo look takes me back to 2011. Nice work.";
    if (b.find("?") != std::string::npos)
        return "Yes - let's do it.";
    static const char* replies[] = {
        "Got it.", "Nice.", "Okay, talk soon.", "Haha, fair enough.",
        "I'll check and get back to you.", "Perfect."
    };
    size_t h = body.size() + (name.empty() ? 0 : name[0]);
    return replies[h % (sizeof(replies) / sizeof(replies[0]))];
}

}  // namespace flowos
