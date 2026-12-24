#include "apps.h"

#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>

#include "shell.h"
#include "ui.h"

using namespace holo;

namespace flowos {
namespace {
std::string baseName(const std::string& path) {
    if (path == "/") return "/";
    size_t p = path.find_last_of('/');
    return p == std::string::npos ? path : path.substr(p + 1);
}
std::string parentPath(const std::string& path) {
    if (path == "/" || path.empty()) return "/";
    size_t p = path.find_last_of('/');
    if (p == std::string::npos || p == 0) return "/";
    return path.substr(0, p);
}
std::string ext(const std::string& name) {
    size_t p = name.find_last_of('.');
    if (p == std::string::npos) return "";
    return lower(name.substr(p + 1));
}
Icon iconForEntry(bool dir, const std::string& name) {
    if (dir) return Icon::Folder;
    std::string x = ext(name);
    if (x == "png" || x == "jpg" || x == "jpeg" || x == "bmp") return Icon::Image;
    if (x == "apk") return Icon::Download;
    return Icon::File;
}
bool isImageName(const std::string& n) {
    std::string x = ext(n);
    return x == "png" || x == "jpg" || x == "jpeg" || x == "bmp";
}
}  // namespace

void FilesApp::onResume() {
    std::string req = shell().requestedPath();
    if (!req.empty()) {
        struct stat st {};
        if (stat(req.c_str(), &st) == 0) {
            if (S_ISDIR(st.st_mode)) {
                path_ = req;
                screen_ = Screen::Browse;
                entries_.clear();
            } else {
                openEntry(req);
            }
        }
    }
}

bool FilesApp::onBack() {
    if (screen_ != Screen::Browse) {
        if (screen_ == Screen::Viewer) shell().ui().clearFocus();
        screen_ = Screen::Browse;
        return true;
    }
    if (path_ != "/data" && path_.size() > 5 && path_.rfind("/data/", 0) == 0) {
        path_ = parentPath(path_);
        if (path_.size() < 5) path_ = "/data";
        entries_.clear();
        return true;
    }
    return false;
}

void FilesApp::refresh() {
    entries_.clear();
    if (path_.rfind("/data", 0) != 0) path_ = "/data";
    DIR* d = opendir(path_.c_str());
    if (!d) return;
    struct dirent* de;
    while ((de = readdir(d))) {
        if (!strcmp(de->d_name, ".") || !strcmp(de->d_name, "..")) continue;
        if (path_ == "/data" && !strcmp(de->d_name, "lost+found")) continue;
        std::string full = path_ + "/" + de->d_name;
        struct stat st {};
        if (lstat(full.c_str(), &st) != 0) continue;
        if (S_ISLNK(st.st_mode)) continue;
        Entry e;
        e.name = de->d_name;
        e.dir = S_ISDIR(st.st_mode);
        e.size = st.st_size;
        e.mtime = (int64_t)st.st_mtime;
        entries_.push_back(e);
    }
    closedir(d);
    std::sort(entries_.begin(), entries_.end(), [](const Entry& a, const Entry& b) {
        if (a.dir != b.dir) return a.dir > b.dir;
        return lower(a.name) < lower(b.name);
    });
}

void FilesApp::openEntry(const std::string& full) {
    struct stat st {};
    if (stat(full.c_str(), &st) != 0) return;
    if (S_ISDIR(st.st_mode)) {
        path_ = full;
        entries_.clear();
        screen_ = Screen::Browse;
        return;
    }
    std::string x = ext(full);
    if (x == "apk") {
        shell().openApkInstaller(full);
        return;
    }
    if (isImageName(full)) {
        viewerIsImage_ = true;
        viewerPath_ = full;
        viewerImage_ = holo::Image{};
        if (!holo::loadImage(full, viewerImage_))
            viewerImage_ = holo::makePlaceholderImage(720, 960, 0xff111111);
        screen_ = Screen::Viewer;
        return;
    }
    viewerIsImage_ = false;
    viewerPath_ = full;
    viewerText_.clear();
    std::ifstream f(full, std::ios::binary);
    if (f) {
        std::ostringstream ss;
        char buf[4096];
        size_t total = 0;
        while (f && total < 131072) {
            f.read(buf, sizeof(buf));
            std::streamsize n = f.gcount();
            if (n <= 0) break;
            ss.write(buf, n);
            total += (size_t)n;
        }
        viewerText_ = ss.str();
    }
    screen_ = Screen::Viewer;
}

void FilesApp::draw(UI& ui) {
    Canvas& c = ui.c;
    auto& sys = shell().system();
    c.clear(ui.theme.window);
    if (screen_ == Screen::Browse && entries_.empty()) refresh();
    if (screen_ == Screen::Browse) drawBrowse(ui);
    else if (screen_ == Screen::Viewer) drawViewer(ui);
    else if (screen_ == Screen::Rename || screen_ == Screen::NewFolder) drawRename(ui);
    else {
        // Info screen.
        std::string full = path_ + "/" + (selected_ >= 0 && selected_ < (int)entries_.size()
                                          ? entries_[selected_].name : "");
        ui.actionBar(Rect(0, 48, 720, 96), "Properties", true, {},
                     [this] { screen_ = Screen::Browse; });
        struct stat st {};
        stat(full.c_str(), &st);
        ui.font(36)->draw(c, baseName(full), 32, 204, ui.theme.textPrimary);
        ui.font(24)->draw(c, full, 32, 244, ui.theme.textSecondary);
        ui.font(26)->draw(c, "Size", 32, 324, ui.theme.textSecondary);
        ui.font(26)->drawRightCenter(c, std::to_string((long long)st.st_size) + " bytes", 688,
                                     Rect(0, 286, 720, 44), ui.theme.textPrimary);
        c.fillRect(Rect(32, 346, 656, 1), ui.theme.divider);
        ui.font(26)->draw(c, "Modified", 32, 392, ui.theme.textSecondary);
        ui.font(26)->drawRightCenter(c, formatDateTime(st.st_mtime), 688,
                                     Rect(0, 354, 720, 44), ui.theme.textPrimary);
        c.fillRect(Rect(32, 414, 656, 1), ui.theme.divider);
        ui.font(22)->draw(c, "Stored in the VM's persistent /data disk.", 32, 478,
                          ui.theme.textSecondary);
    }
    (void)sys;
}

void FilesApp::drawBrowse(UI& ui) {
    Canvas& c = ui.c;
    auto& sys = shell().system();
    bool atRoot = (path_ == "/data");
    std::vector<ActionItem> actions;
    actions.push_back({Icon::Add, "New folder", [this] {
        newFolder_ = true;
        renameTo_.clear();
        fieldsLoaded_ = false;
        screen_ = Screen::NewFolder;
    }});
    ui.actionBar(Rect(0, 48, 720, 96), atRoot ? "Internal storage" : baseName(path_), !atRoot,
                 actions, [this] { path_ = parentPath(path_); if (path_.size() < 5) path_ = "/data"; entries_.clear(); });
    ui.font(22)->draw(c, path_, 32, 174, ui.theme.textSecondary);
    float top = 200;
    if (entries_.empty()) {
        ui.font(28)->drawCenter(c, "This folder is empty", Rect(0, 380, 720, 40),
                                ui.theme.textSecondary);
    }
    float y = ui.beginScroll(UI::id("files.browse") + UI::id(path_), Rect(0, top, 720, 960),
                             std::max(960.f, (float)entries_.size() * 100.f), 0);
    for (int i = 0; i < (int)entries_.size(); i++) {
        auto& e = entries_[i];
        Rect row(0, y, 720, 100);
        bool down = ui.pointer.down && row.contains(ui.pointer.x, ui.pointer.y);
        if (down) c.fillRect(row, ui.theme.rowPressed);
        drawIcon(c, iconForEntry(e.dir, e.name), Rect(28, y + 22, 50, 50),
                 e.dir ? ui.theme.accent : ui.theme.textSecondary, 2.2f);
        ui.font(34)->draw(c, e.name, 96, y + 48, ui.theme.textPrimary);
        std::string sub = e.dir ? "Folder" :
            (e.size > 1024 ? std::to_string(e.size / 1024) + " KB" : std::to_string(e.size) + " B");
        sub += " · " + formatRelative(e.mtime * 1000, sys.epochMs());
        ui.font(26)->draw(c, sub, 96, y + 83, ui.theme.textSecondary);
        drawIcon(c, e.dir ? Icon::ChevronRight : Icon::File, Rect(672, y + 38, 24, 24),
                 ui.theme.textSecondary.withAlpha(160), 2);
        c.fillRect(Rect(28, y + 99, 664, 1), ui.theme.divider);
        std::string full = path_ + "/" + e.name;
        if (ui.tap(UI::id("files.entry.") + i * 61 + UI::id(path_), row)) {
            selected_ = i;
            openEntry(full);
        }
        if (ui.longPress(UI::id("files.entry.") + i * 61 + UI::id(path_), row)) {
            std::string name = e.name;
            bool isdir = e.dir;
            std::string p = path_;
            ui.showMenu(ui.pointer.x, ui.pointer.y, {
                {Icon::Edit, "Rename", [this, name, p] {
                    selected_ = 0;
                    for (int k = 0; k < (int)entries_.size(); k++) if (entries_[k].name == name) selected_ = k;
                    renameTo_ = name;
                    fieldsLoaded_ = true;
                    newFolder_ = false;
                    screen_ = Screen::Rename;
                }, false, false},
                {Icon::Delete, "Delete", [this, &ui, name, isdir, p] {
                    ui.confirm("Delete " + name, isdir ? "Delete this empty folder?" : "Delete this file?",
                               "Delete", [this, name, isdir, p] {
                                   std::string target = p + "/" + name;
                                   if (isdir) rmdir(target.c_str());
                                   else unlink(target.c_str());
                                   entries_.clear();
                                   shell().toast("Deleted " + name);
                               });
                }, true, false},
                {Icon::Info, "Properties", [this, name, p] {
                    int idx = 0;
                    for (int k = 0; k < (int)entries_.size(); k++) if (entries_[k].name == name) idx = k;
                    selected_ = idx;
                    screen_ = Screen::Info;
                }, false, false}
            });
        }
        y += 100;
    }
    ui.endScroll();
    int64_t total = sys.store.diskTotal();
    int64_t free = sys.store.diskFree();
    ui.font(20)->drawRightCenter(c, std::to_string((total - free) / (1024 * 1024)) + " MB used · " +
                                 std::to_string(free / (1024 * 1024)) + " MB free",
                                 692, Rect(0, 1138, 720, 28), ui.theme.textSecondary.withAlpha(170));
}

void FilesApp::drawViewer(UI& ui) {
    Canvas& c = ui.c;
    ui.actionBar(Rect(0, 48, 720, 96), baseName(viewerPath_), true, {},
                 [this] { screen_ = Screen::Browse; });
    if (viewerIsImage_) {
        c.fillRect(Rect(0, 144, 720, 1040), Color::hex(0x000000));
        if (viewerImage_.ok()) {
            float scale = std::min(700.f / viewerImage_.width, 1000.f / viewerImage_.height);
            float w = viewerImage_.width * scale, h = viewerImage_.height * scale;
            c.blitScaled(viewerImage_.pixels.data(), viewerImage_.width, viewerImage_.height,
                         Rect((720 - w) / 2, 144 + (1040 - h) / 2, w, h));
        }
        ui.font(20)->draw(c, viewerPath_, 32, 1150, ui.theme.textSecondary);
        return;
    }
    ui.font(22)->draw(c, viewerPath_, 32, 170, ui.theme.textSecondary);
    Font* f = ui.font(23);
    float contentH = ui.wrappedHeight(f, viewerText_.empty() ? "(empty file)" : viewerText_, 656, 32) + 80;
    float y = ui.beginScroll(UI::id("files.viewer"), Rect(0, 190, 720, 970),
                             std::max(970.f, contentH), 0);
    ui.drawWrapped(f, viewerText_.empty() ? "(empty file)" : viewerText_, 32, y + 20, 656,
                   ui.theme.textPrimary, 32);
    ui.endScroll();
}

void FilesApp::drawRename(UI& ui) {
    Canvas& c = ui.c;
    bool renaming = screen_ == Screen::Rename;
    auto& sys = shell().system();
    if (!fieldsLoaded_) {
        if (newFolder_) renameTo_.clear();
        fieldsLoaded_ = true;
    }
    ui.actionBar(Rect(0, 48, 720, 96), renaming ? "Rename" : "New folder", true,
                 {{Icon::Check, "Save", [this, &sys, renaming] {
                     if (trim(renameTo_).empty()) { shell().toast("Name required"); return; }
                     std::string target = path_ + "/" + trim(renameTo_);
                     if (newFolder_) {
                         mkdir(target.c_str(), 0755);
                     } else if (selected_ >= 0 && selected_ < (int)entries_.size()) {
                         std::rename((path_ + "/" + entries_[selected_].name).c_str(), target.c_str());
                     }
                     entries_.clear();
                     screen_ = Screen::Browse;
                 }, true}},
                 [this] { screen_ = Screen::Browse; });
    ui.sectionHeader(renaming ? "NEW NAME" : "FOLDER NAME", 32, 190);
    if (!fieldsLoaded_) fieldsLoaded_ = true;
    ui.textField(UI::id("files.rename.field"), Rect(32, 240, 656, 70), renameTo_,
                 renaming ? "File name" : "Folder name");
    ui.font(24)->draw(c, "Folder: " + path_, 32, 354, ui.theme.textSecondary);
}

}  // namespace flowos
