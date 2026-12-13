#include "app.h"
#include "apps.h"

#include <algorithm>
#include <memory>
#include <string>
#include <vector>

namespace flowos {

const std::vector<AppMeta>& appCatalog() {
    static const std::vector<AppMeta> kApps = {
        {"phone", "Phone", true},
        {"messaging", "Messaging", true},
        {"contacts", "People", true},
        {"browser", "Browser", true},
        {"settings", "Settings", false},
        {"clock", "Clock", false},
        {"calculator", "Calculator", false},
        {"gallery", "Gallery", false},
        {"music", "Music", false},
        {"files", "File Manager", false},
        {"apk", "APK Installer", false},
        {"about", "About flowOS", false},
    };
    return kApps;
}

std::string appTitleFor(const std::string& id) {
    for (auto& a : appCatalog()) if (id == a.id) return a.title;
    return id;
}

std::unique_ptr<App> createApp(const std::string& id) {
    if (id == "phone") return std::make_unique<PhoneApp>();
    if (id == "messaging") return std::make_unique<MessagingApp>();
    if (id == "contacts") return std::make_unique<ContactsApp>();
    if (id == "browser") return std::make_unique<BrowserApp>();
    if (id == "settings") return std::make_unique<SettingsApp>();
    if (id == "clock") return std::make_unique<ClockApp>();
    if (id == "calculator") return std::make_unique<CalculatorApp>();
    if (id == "gallery") return std::make_unique<GalleryApp>();
    if (id == "music") return std::make_unique<MusicApp>();
    if (id == "files") return std::make_unique<FilesApp>();
    if (id == "apk") return std::make_unique<ApkInstallerApp>();
    if (id == "about") return std::make_unique<AboutApp>();
    return nullptr;
}

}  // namespace flowos
