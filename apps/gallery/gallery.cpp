#include "apps.h"

#include <dirent.h>
#include <sys/stat.h>

#include <algorithm>
#include <cmath>
#include <cstring>

#include "shell.h"
#include "ui.h"

using namespace holo;

namespace flowos {
namespace {
Rect fitInside(const Rect& box, int w, int h) {
    if (w <= 0 || h <= 0) return box;
    float scale = std::min(box.w / w, box.h / h);
    float nw = w * scale, nh = h * scale;
    return Rect(box.x + (box.w - nw) / 2, box.y + (box.h - nh) / 2, nw, nh);
}
std::string prettyAlbum(const std::string& s) {
    if (s == "phase-beam") return "Phase Beam";
    if (s == "holo-dusk") return "Holo Dusk";
    if (s == "holo-grid") return "Holo Grid";
    if (s == "flowOS") return "flowOS";
    if (s == "Screenshots") return "Screenshots";
    return s;
}
}  // namespace

void GalleryApp::onResume() {
    std::string req = shell().requestedSection();
    if (!req.empty()) {
        if (albumsInit_) {
            for (int i = 0; i < (int)albums_.size(); i++) {
                if (lower(albums_[i]) == lower(req) ||
                    lower(prettyAlbum(albums_[i])) == lower(req)) {
                    album_ = i;
                    screen_ = Screen::Grid;
                    break;
                }
            }
        }
    }
}

bool GalleryApp::onBack() {
    if (screen_ == Screen::Viewer) { screen_ = Screen::Grid; return true; }
    if (screen_ == Screen::Grid) { screen_ = Screen::Albums; return true; }
    return false;
}

void GalleryApp::draw(UI& ui) {
    // Stock ICS Gallery is a dark Holo surface for image viewing.
    if (!ui.theme.dark) ui.theme = holo::Theme::holoDark();
    Canvas& c = ui.c;
    auto& sys = shell().system();
    c.clear(ui.theme.window);
    if (!albumsInit_) {
        albums_.clear();
        pictures_.clear();
        std::vector<Pic> walls;
        for (auto& n : {"phase-beam", "holo-dusk", "holo-grid"}) {
            Pic p;
            p.name = prettyAlbum(n);
            p.path = shell().assetPath(std::string("wallpapers/") + n + ".png");
            struct stat st {};
            p.width = 720; p.height = 1280;
            (void)st;
            walls.push_back(p);
        }
        albums_.push_back("Wallpapers");
        pictures_.push_back(walls);
        std::vector<Pic> art;
        for (auto& n : {"nebula", "signal", "grid", "dawn"}) {
            Pic p;
            p.name = prettyAlbum(n);
            p.path = shell().assetPath(std::string("images/") + n + ".png");
            p.width = 720; p.height = 960;
            art.push_back(p);
        }
        albums_.push_back("flowOS");
        pictures_.push_back(art);
        std::vector<Pic> shots;
        std::string dir = "/data/media/screenshots";
        DIR* d = opendir(dir.c_str());
        if (d) {
            struct dirent* e;
            while ((e = readdir(d))) {
                if (e->d_name[0] == '.') continue;
                std::string n = e->d_name;
                std::string ln = lower(n);
                if (ln.size() < 4) continue;
                if (ln.substr(ln.size() - 4) != ".png" && ln.substr(ln.size() - 4) != ".jpg")
                    continue;
                Pic p;
                p.path = dir + "/" + n;
                p.name = n;
                shots.push_back(p);
            }
            closedir(d);
        }
        albums_.push_back("Screenshots");
        pictures_.push_back(shots);
        std::sort(shots.begin(), shots.end(), [](const Pic& a, const Pic& b) { return a.name > b.name; });
        albumsInit_ = true;
    }

    auto imageFor = [&](const std::string& path) -> holo::Image& {
        auto it = cache_.find(path);
        if (it != cache_.end()) return it->second;
        holo::Image im;
        if (!holo::loadImage(path, im)) im = holo::makePlaceholderImage(720, 960, 0xff131c22);
        auto [it2, _] = cache_.emplace(path, std::move(im));
        (void)_;
        return it2->second;
    };

    if (screen_ == Screen::Albums) {
        ui.actionBar(Rect(0, 48, 720, 96), "Gallery", false, {});
        float contentH = std::max(1040.f, (float)((int)albums_.size() - 1) * 420.f + 494.f);
        float oy = ui.beginScroll(UI::id("gallery.albums"), Rect(0, 144, 720, 1040), contentH, 0);
        ui.font(19)->draw(c, std::to_string(albums_.size()) + " albums · stored on the virtual disk",
                          28, oy + 36, ui.theme.textSecondary);
        float y = oy + 76;
        for (int i = 0; i < (int)albums_.size(); i++) {
            Rect cover(28, y, 300, 398);
            Rect card(360, y, 332, 398);
            auto& pics = pictures_[i];
            if (!pics.empty()) {
                auto& im = imageFor(pics[0].path);
                Rect image = fitInside(Rect(cover.x, cover.y, cover.w, cover.h), im.width, im.height);
                c.fillRect(cover, Color(255, 255, 255, 8));
                if (im.ok()) c.blitScaled(im.pixels.data(), im.width, im.height, image);
            } else {
                c.fillRect(cover, Color(255, 255, 255, 9));
                drawIcon(c, Icon::Image, Rect(cover.cx() - 44, cover.cy() - 44, 88, 88),
                         ui.theme.textSecondary, 2);
            }
            c.strokeRoundRect(cover, 3, Color(255, 255, 255, 28), 1);
            ui.medium(28)->draw(c, prettyAlbum(albums_[i]), card.x + 24, y + 96, ui.theme.textPrimary);
            ui.font(21)->draw(c, std::to_string(pics.size()) + " pictures", card.x + 24, y + 132,
                              ui.theme.textSecondary);
            ui.font(18)->draw(c, i == 0 ? "Original Holo wallpapers" :
                              (i == 1 ? "Bundled flowOS photography" :
                               "Saved virtual screenshots"), card.x + 24, y + 170,
                              Color(255, 255, 255, 110));
            if (ui.tap(UI::id("gallery.album.") + i * 131, Rect(20, y, 680, 398))) {
                album_ = i;
                screen_ = Screen::Grid;
            }
            y += 420;
        }
        ui.endScroll();
        return;
    }

    if (album_ < 0 || album_ >= (int)albums_.size()) { screen_ = Screen::Albums; return; }
    auto& pics = pictures_[album_];
    if (screen_ == Screen::Grid) {
        std::vector<ActionItem> actions;
        if (!pics.empty()) actions.push_back({Icon::Play, "Slideshow", [this] {
            slideshow_ = true;
            openedAt_ = shell().nowMs();
            screen_ = Screen::Viewer;
            picture_ = 0;
        }});
        ui.actionBar(Rect(0, 48, 720, 96), prettyAlbum(albums_[album_]), true, actions,
                     [this] { screen_ = Screen::Albums; });
        if (pics.empty()) {
            ui.font(24)->drawCenter(c, "No pictures in this album", Rect(0, 380, 720, 40),
                                    ui.theme.textSecondary);
            return;
        }
        float contentH = std::max(1040.f, (float)((pics.size() + 2) / 3) * 340.f);
        float y = ui.beginScroll(UI::id("gallery.grid.") + album_, Rect(0, 144, 720, 1040),
                                 contentH, 0);
        for (int i = 0; i < (int)pics.size(); i++) {
            int row = i / 3, col = i % 3;
            Rect cell(8 + col * 236, y + row * 340, 226, 300);
            auto& im = imageFor(pics[i].path);
            c.fillRect(Rect(cell.x + 4, cell.y, cell.w - 8, 260), Color(255, 255, 255, 8));
            if (im.ok()) {
                Rect image = fitInside(Rect(cell.x + 4, cell.y, cell.w - 8, 260), im.width, im.height);
                c.blitScaled(im.pixels.data(), im.width, im.height, image);
            }
            ui.font(17)->drawCenter(c, ui.font(17)->ellipsize(pics[i].name, 210),
                                    Rect(cell.x, cell.y + 266, cell.w, 26), ui.theme.textSecondary);
            if (ui.tap(UI::id("gallery.pic.") + i * 149, cell)) {
                picture_ = i;
                screen_ = Screen::Viewer;
                openedAt_ = shell().nowMs();
            }
        }
        ui.endScroll();
        return;
    }

    // Viewer.
    if (pics.empty()) { screen_ = Screen::Grid; return; }
    if (picture_ < 0 || picture_ >= (int)pics.size()) picture_ = 0;
    if (slideshow_ && shell().nowMs() - openedAt_ > 3200) {
        picture_ = (picture_ + 1) % (int)pics.size();
        openedAt_ = shell().nowMs();
    }
    auto actions2 = std::vector<ActionItem>{
        {slideshow_ ? Icon::Pause : Icon::Play, "Slideshow",
         [this] { slideshow_ = !slideshow_; openedAt_ = shell().nowMs(); }, true}
    };
    ui.actionBar(Rect(0, 48, 720, 96), pics[picture_].name, true, actions2,
                 [this] { slideshow_ = false; screen_ = Screen::Grid; });
    auto& im = imageFor(pics[picture_].path);
    c.fillRect(Rect(0, 144, 720, 1040), Color::hex(0x000000));
    if (im.ok()) {
        Rect image = fitInside(Rect(9, 154, 702, 1010), im.width, im.height);
        c.blitScaled(im.pixels.data(), im.width, im.height, image);
        c.strokeRect(image, Color(255, 255, 255, 30), 1);
    }
    ui.font(18)->drawRightCenter(c, std::to_string(picture_ + 1) + " / " +
                                 std::to_string(pics.size()), 692,
                                 Rect(0, 1160, 720, 24), Color(255, 255, 255, 100));
    // Swipe navigation.
    if (ui.pointer.pressed) openedAt_ = shell().nowMs();
    if (ui.pointer.released) {
        float dx = ui.pointer.releaseX - ui.pointer.downX;
        float dy = ui.pointer.releaseY - ui.pointer.downY;
        if (std::abs(dx) > 70 && std::abs(dx) > std::abs(dy) && ui.pointer.y > 154) {
            if (dx < 0) picture_ = (picture_ + 1) % (int)pics.size();
            else picture_ = (picture_ - 1 + (int)pics.size()) % (int)pics.size();
            slideshow_ = false;
            openedAt_ = shell().nowMs();
        }
    }
}

}  // namespace flowos
