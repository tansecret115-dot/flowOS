#include "flowos/services.h"

#include <algorithm>

namespace flowos {

void NotificationService::clear() { items_.clear(); }

void NotificationService::add(const Notification& n) {
    Notification copy = n;
    if (copy.id <= 0) copy.id = nextId_++;
    items_.push_back(copy);
    std::sort(items_.begin(), items_.end(), [](const Notification& a, const Notification& b) {
        return a.time > b.time;
    });
    if (items_.size() > 30) items_.resize(30);
}

void NotificationService::remove(int id) {
    items_.erase(std::remove_if(items_.begin(), items_.end(), [id](const Notification& n) { return n.id == id; }),
                 items_.end());
}

void NotificationService::removeByThread(int threadId) {
    items_.erase(std::remove_if(items_.begin(), items_.end(),
                                [threadId](const Notification& n) { return n.threadId == threadId; }),
                 items_.end());
}

void NotificationService::removeByApp(const std::string& appId) {
    items_.erase(std::remove_if(items_.begin(), items_.end(),
                                [&appId](const Notification& n) { return n.appId == appId; }),
                 items_.end());
}

}  // namespace flowos
