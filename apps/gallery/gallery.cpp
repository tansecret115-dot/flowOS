#include "apps.h"

#include <dirent.h>
#include <sys/stat.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <ctime>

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
void drawCenterCrop(Canvas& c, const Image& im, const Rect& box) {
    if (!im.ok() || im.width <= 0 || im.height <= 0) return;
    float sc = std::max(box.w / im.width, box.h / im.height);
    float dw = im.width * sc, dh = im.height * sc;
    Rect dst(box.x + (box.w - dw) * 0.5f, box.y + (box.h - dh) * 0.5f, dw, dh);
    c.pushClip(box);
    c.blitScaled(im.pixels.data(), im.width, im.height, dst);
    c.popClip();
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
    if (screen_ == Screen::Viewer) { slideshow_ = false; screen_ = Screen::Grid; return true; }
    if (screen_ == Screen::Grid) { screen_ = Screen::Albums; return true; }
    return false;
}

void GalleryApp::draw(UI& ui) {
    // AOSP Gallery 4.0.4 is a dark Holo app: GalleryPicker grid on #000,
    // ImageGallery grid cells 92dp with 8dp spacing, ViewImage black canvas.
    if (!ui.theme.dark) ui.theme = holo::Theme::holoDark();
    Canvas& c = ui.c;
    auto& sys = shell().system();
    (void)sys;
    c.clear(Color::hex(0x000000));
    if (!albumsInit_) {
        albums_.clear();
        pictures_.clear();
        std::vector<Pic> walls;
        for (auto& n : {"phase-beam", "holo-dusk", "holo-grid"}) {
            Pic p;
            p.name = prettyAlbum(n);
            p.path = shell().assetPath(std::string("wallpapers/") + n + ".png");
            p.width = 720; p.height = 1280;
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
        if (!holo::loadImage(path, im) || !im.ok()) im = holo::makePlaceholderImage(720, 960, 0xff131c22);
        auto [it2, _] = cache_.emplace(path, std::move(im));
        (void)_;
        return it2->second;
    };

    if (screen_ == Screen::Albums) {
        // GalleryPicker (gallerypicker.xml): Holo action bar + 2-column
        // GridView of 148dp album cards (142dp center-cropped thumbnails with
        // frame_gallery_preview_album overlay and 14sp white title below).
        ui.actionBar(Rect(0, 48, 720, 96), "Gallery", false, {});
        std::vector<int> visible;
        for (int i = 0; i < (int)albums_.size(); i++)
            if (!pictures_[i].empty()) visible.push_back(i);
        if (visible.empty()) {
            Rect er(360 - 110, 470, 220, 210);
            if (!drawImageAsset(c, "gallery/ic_gallery_empty2", er))
                drawIcon(c, Icon::Image, Rect(310, 480, 100, 100), ui.theme.textSecondary, 2);
            ui.font(36)->drawCenter(c, "No media found.", Rect(0, 720, 720, 48), Color::hex(0xbebebe));
            return;
        }
        const float thumb = 284.f;     // 142dp
        const float colSlot = 296.f;   // 148dp
        const float leftEdge = 48.f;
        const float gap = (720.f - leftEdge * 2 - thumb * 2);
        const float itemH = 350.f;
        int rows = ((int)visible.size() + 1) / 2;
        float contentH = std::max(1040.f, 12.f + rows * itemH);
        float baseY = ui.beginScroll(UI::id("gallery.albums"), Rect(0, 144, 720, 1040),
                                     contentH, 0);
        for (int k = 0; k < (int)visible.size(); k++) {
            int ai = visible[k];
            int col = k % 2, row = k / 2;
            float x = leftEdge + col * (thumb + gap);
            float y = baseY + 12 + row * itemH;
            Rect thumbRect(x, y, thumb, thumb);
            Rect cell(leftEdge + col * colSlot - 8, y - 6, colSlot, itemH - 6);
            bool down = ui.pointer.down && cell.contains(ui.pointer.x, ui.pointer.y);
            auto& coverIm = imageFor(pictures_[ai][0].path);
            drawCenterCrop(c, coverIm, thumbRect);
            if (down) c.fillRect(thumbRect, ui.theme.rowPressed);
            // frame_gallery_preview_album (white rounded frame + vignette).
            drawImageAsset(c, "gallery/frame_gallery_preview_album", thumbRect);
            std::string title = prettyAlbum(albums_[ai]);
            Font* tf = ui.font(28);
            tf->drawCenter(c, tf->ellipsize(title, thumb - 28),
                           Rect(x, y + thumb + 6, thumb, 36), Color::hex(0xffffff));
            if (ui.tap(UI::id("gallery.album.") + ai * 131, cell)) {
                album_ = ai;
                screen_ = Screen::Grid;
                slideshow_ = false;
            }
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
            Rect er(360 - 110, 470, 220, 210);
            drawImageAsset(c, "gallery/ic_gallery_empty2", er);
            ui.font(36)->drawCenter(c, "No media found.", Rect(0, 720, 720, 48),
                                    Color::hex(0xbebebe));
            return;
        }
        // GridViewSpecial: 92dp (184px) big cells, 8dp (16px) spacing, three
        // columns on the 720px canvas, 68px left/right edge padding.
        const float cell = 184.f, gap = 16.f;
        const float cols = 3.f;
        const float leftEdge = (720.f - (cols - 1) * gap - cols * cell) * 0.5f;
        const float rowBlock = cell + gap;
        int rows = ((int)pics.size() + 2) / 3;
        float contentH = std::max(1040.f, gap + rows * rowBlock);
        float baseY = ui.beginScroll(UI::id("gallery.grid.") + album_, Rect(0, 144, 720, 1040),
                                     contentH, 0);
        for (int i = 0; i < (int)pics.size(); i++) {
            int row = i / 3, col = i % 3;
            Rect r(leftEdge + col * (cell + gap), baseY + gap + row * rowBlock, cell, cell);
            auto& im = imageFor(pics[i].path);
            drawCenterCrop(c, im, r);
            bool down = ui.pointer.down && r.contains(ui.pointer.x, ui.pointer.y);
            if (down) c.fillRect(r, ui.theme.rowPressed);
            if (ui.tap(UI::id("gallery.pic.") + i * 149, r)) {
                picture_ = i;
                screen_ = Screen::Viewer;
                slideshow_ = false;
                openedAt_ = shell().nowMs();
            }
        }
        ui.endScroll();
        return;
    }

    // Viewer (ViewImage): black canvas, fit image, prev/next arrow overlays,
    // Holo action bar with Slideshow and Details.
    if (pics.empty()) { screen_ = Screen::Grid; return; }
    if (picture_ < 0 || picture_ >= (int)pics.size()) picture_ = 0;
    if (slideshow_ && shell().nowMs() - openedAt_ > 3200) {
        picture_ = (picture_ + 1) % (int)pics.size();
        openedAt_ = shell().nowMs();
    }
    std::vector<ActionItem> actions2;
    actions2.push_back({Icon::Info, "Details", [this, &pics] {
        const Pic& p = pics[picture_];
        std::string path = p.path;
        struct stat st {};
        long size = 0;
        if (stat(path.c_str(), &st) == 0) size = (long)st.st_size;
        char sizeBuf[32];
        if (size >= 1024 * 1024) std::snprintf(sizeBuf, sizeof(sizeBuf), "%.1f MB", size / 1048576.0);
        else if (size >= 1024) std::snprintf(sizeBuf, sizeof(sizeBuf), "%.0f KB", size / 1024.0);
        else std::snprintf(sizeBuf, sizeof(sizeBuf), "%ld bytes", size);
        std::string msg = "File size: " + std::string(sizeBuf);
        msg += "\nResolution: " + std::to_string(p.width) + " x " + std::to_string(p.height);
        msg += "\nDate taken: " + formatDateTime(st.st_mtime ? st.st_mtime : std::time(nullptr));
        shell().ui().alert("Details", msg);
    }, true, "gallery/ic_menu_view_details"});
    actions2.push_back({slideshow_ ? Icon::Pause : Icon::Play, "Slideshow",
                        [this] { slideshow_ = !slideshow_; openedAt_ = shell().nowMs(); }, true});
    ui.actionBar(Rect(0, 48, 720, 96), prettyAlbum(albums_[album_]), true, actions2,
                 [this] { slideshow_ = false; screen_ = Screen::Grid; });
    c.fillRect(Rect(0, 144, 720, 1040), Color::hex(0x000000));
    auto& im = imageFor(pics[picture_].path);
    if (im.ok()) {
        Rect image = fitInside(Rect(0, 144, 720, 1040), im.width, im.height);
        c.blitScaled(im.pixels.data(), im.width, im.height, image);
    }
    // Prev/next arrow overlays (btn_camera_arrow_left/right, 90x128 hdpi).
    if (pics.size() > 1 && !slideshow_) {
        Rect leftArrow(6, 144 + (1040 - 128) / 2, 90, 128);
        Rect rightArrow(720 - 6 - 90, 144 + (1040 - 128) / 2, 90, 128);
        drawImageAsset(c, "gallery/btn_camera_arrow_left", leftArrow);
        drawImageAsset(c, "gallery/btn_camera_arrow_right", rightArrow);
        if (ui.tap(UI::id("gallery.viewer.prev"), leftArrow)) {
            picture_ = (picture_ - 1 + (int)pics.size()) % (int)pics.size();
            openedAt_ = shell().nowMs();
        }
        if (ui.tap(UI::id("gallery.viewer.next"), rightArrow)) {
            picture_ = (picture_ + 1) % (int)pics.size();
            openedAt_ = shell().nowMs();
        }
    }
    // Swipe navigation.
    if (ui.pointer.pressed) openedAt_ = shell().nowMs();
    if (ui.pointer.released) {
        float dx = ui.pointer.releaseX - ui.pointer.downX;
        float dy = ui.pointer.releaseY - ui.pointer.downY;
        if (std::abs(dx) > 70 && std::abs(dx) > std::abs(dy) && ui.pointer.y > 144) {
            if (dx < 0) picture_ = (picture_ + 1) % (int)pics.size();
            else picture_ = (picture_ - 1 + (int)pics.size()) % (int)pics.size();
            slideshow_ = false;
            openedAt_ = shell().nowMs();
        }
    }
}

}  // namespace flowos
