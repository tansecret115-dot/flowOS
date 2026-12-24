#include "apps.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "shell.h"
#include "ui.h"

using namespace holo;

namespace flowos {

std::vector<MusicApp::Track> MusicApp::tracks() {
    return {
        {"Phase Beam", "flowOS Sound Lab", "Holo Sessions", 214, Color::hex(0x33b5e5)},
        {"Ice Cream Skies", "Nexus Ensemble", "Virtual LTE", 187, Color::hex(0x9c6ade)},
        {"Signal / Noise", "Carrier Wave", "Simulated Frequencies", 243, Color::hex(0x00bfa5)},
        {"Midnight Grid", "Holo Pattern", "Dark Surfaces", 201, Color::hex(0xef8f36)},
        {"Android Dreams", "Open Handset", "Retrospective", 232, Color::hex(0x5c6bc0)},
    };
}

bool MusicApp::onBack() {
    if (screen_ == 1) { screen_ = 0; return true; }
    return false;
}

void MusicApp::draw(UI& ui) {
    // Stock ICS Music keeps its dark album-art surface in both themes.
    if (!ui.theme.dark) ui.theme = holo::Theme::holoDark();
    Canvas& c = ui.c;
    auto list = tracks();
    if (track_ < 0 || track_ >= (int)list.size()) track_ = 0;
    int64_t now = ui.now;
    if (lastTick_ == 0) lastTick_ = now;
    if (playing_) {
        double dt = (now - lastTick_) / 1000.0;
        positionSec_ += dt;
        if (positionSec_ >= list[track_].seconds) {
            if (repeat_) positionSec_ = 0;
            else {
                track_ = (track_ + 1) % (int)list.size();
                positionSec_ = 0;
            }
        }
    }
    lastTick_ = now;
    c.clear(ui.theme.window);
    auto& t = list[track_];
    auto albumArt = [&](const Rect& area) {
        c.gradientV(area, t.color, Color::hex(0x0a1015));
        float r = std::min(area.w, area.h) * 0.34f;
        c.fillCircle(area.cx(), area.cy(), r, Color(10, 14, 18, 220));
        c.strokeCircle(area.cx(), area.cy(), r, Color(255, 255, 255, 55), 2);
        c.fillCircle(area.cx(), area.cy(), r * 0.62f, Color(24, 30, 35, 255));
        c.fillCircle(area.cx(), area.cy(), r * 0.16f, t.color);
        for (int i = 0; i < 2; i++)
            c.strokeCircle(area.cx(), area.cy(), r * 0.72f + i * 9, Color(255, 255, 255, 20), 1);
    };
    if (screen_ == 0) {
        ui.actionBar(Rect(0, 48, 720, 96), "Music", false, {});
        Rect hero(28, 164, 664, 218);
        c.fillRoundRect(hero, 5, Color(255, 255, 255, 9));
        c.strokeRoundRect(hero, 5, Color(255, 255, 255, 26), 1);
        albumArt(Rect(46, 182, 182, 182));
        ui.medium(30)->draw(c, t.title, 252, 230, ui.theme.textPrimary);
        ui.font(22)->draw(c, t.artist, 252, 262, ui.theme.textSecondary);
        ui.font(18)->draw(c, playing_ ? "Now playing · simulated" : "Paused · tap to open player",
                          252, 300, ui.theme.accent);
        drawIcon(c, Icon::ChevronRight, Rect(640, 252, 28, 28), Color(255, 255, 255, 80), 2);
        if (ui.tap(UI::id("music.hero"), hero)) screen_ = 1;
        ui.sectionHeader("Tracks", 32, 412);
        float y = 456;
        for (int i = 0; i < (int)list.size(); i++) {
            Rect row(0, y, 720, 105);
            bool active = i == track_;
            if (active) c.fillRect(row, ui.theme.rowSelected);
            if (ui.pointer.down && row.contains(ui.pointer.x, ui.pointer.y))
                c.fillRect(row, ui.theme.rowPressed);
            albumArt(Rect(30, y + 20, 64, 64));
            ui.font(25)->draw(c, list[i].title, 112, y + 46,
                              active ? ui.theme.accent : ui.theme.textPrimary);
            ui.font(19)->draw(c, list[i].artist + " · " + list[i].album, 112, y + 76,
                              ui.theme.textSecondary);
            char dur[16];
            std::snprintf(dur, sizeof(dur), "%d:%02d", list[i].seconds / 60, list[i].seconds % 60);
            ui.font(19)->drawRightCenter(c, dur, 688, Rect(0, y + 26, 720, 40),
                                         ui.theme.textSecondary);
            if (active) drawIcon(c, Icon::Volume, Rect(646, y + 62, 30, 30),
                                 ui.theme.accent, 2);
            c.fillRect(Rect(28, y + 104, 664, 1), ui.theme.divider);
            if (ui.tap(UI::id("music.track.") + i * 41, row)) {
                track_ = i;
                positionSec_ = 0;
                playing_ = true;
                screen_ = 1;
            }
            y += 105;
        }
        ui.font(17)->draw(c, "5 tracks · stored locally · no streaming", 32, y + 30,
                          Color(255, 255, 255, 80));
        return;
    }

    // Player screen.
    auto actions = std::vector<ActionItem>{};
    ui.actionBar(Rect(0, 48, 720, 96), "Now playing", true, actions, [this] { screen_ = 0; });
    Rect artArea(130, 176, 460, 440);
    albumArt(artArea);
    ui.light(38)->drawCenter(c, t.title, Rect(0, 640, 720, 50), ui.theme.textPrimary);
    ui.font(23)->drawCenter(c, t.artist, Rect(0, 694, 720, 32), ui.theme.textSecondary);
    ui.font(19)->drawCenter(c, t.album, Rect(0, 728, 720, 28), Color(255, 255, 255, 100));
    int pos = (int)positionSec_;
    int seek = pos;
    Rect seekRect(70, 800, 580, 8);
    if (ui.slider(UI::id("music.seek"), seekRect, seek, 0, t.seconds)) {
        positionSec_ = seek;
    }
    char pt[16], dt[16];
    std::snprintf(pt, sizeof(pt), "%d:%02d", (int)positionSec_ / 60, (int)positionSec_ % 60);
    std::snprintf(dt, sizeof(dt), "%d:%02d", t.seconds / 60, t.seconds % 60);
    ui.font(17)->draw(c, pt, 70, 848, ui.theme.textSecondary);
    ui.font(17)->drawRightCenter(c, dt, 650, Rect(0, 826, 720, 24), ui.theme.textSecondary);
    // Controls.
    struct Ctrl { float x; Icon icon; float size; std::function<void()> action; bool accent; };
    std::vector<Ctrl> controls;
    controls.push_back({160, Icon::Shuffle, 32, [this] { shuffle_ = !shuffle_; }, shuffle_});
    controls.push_back({250, Icon::Prev, 40, [this, &list] {
        track_ = (track_ - 1 + (int)list.size()) % (int)list.size();
        positionSec_ = 0;
    }, false});
    controls.push_back({360, playing_ ? Icon::Pause : Icon::Play, 46, [this] { playing_ = !playing_; }, false});
    controls.push_back({470, Icon::Next, 40, [this, &list] {
        track_ = (track_ + 1) % (int)list.size();
        positionSec_ = 0;
    }, false});
    controls.push_back({560, Icon::Repeat, 32, [this] { repeat_ = !repeat_; }, repeat_});
    for (auto& ctl : controls) {
        if (ctl.x == 360) {
            c.fillCircle(ctl.x, 950, 58, ui.theme.accent);
            c.strokeCircle(ctl.x, 950, 62, Color(255, 255, 255, 40), 2);
            drawIcon(c, ctl.icon, Rect(ctl.x - 27, 923, 54, 54), Color::hex(0x06222e), 2.6f);
        } else {
            if (ctl.accent) c.fillCircle(ctl.x, 950, 30, ui.theme.accent.withAlpha(40));
            drawIcon(c, ctl.icon, Rect(ctl.x - ctl.size / 2, 950 - ctl.size / 2, ctl.size, ctl.size),
                     ctl.accent ? ui.theme.accent : ui.theme.textPrimary, 2.2f);
        }
        Rect hit(ctl.x - 48, 902, 96, 96);
        if (ui.tap(UI::id("music.ctrl.") + (int)(ctl.x), hit)) ctl.action();
    }
    ui.font(18)->drawCenter(c, playing_ ? "Playing · simulated player" : "Paused",
                            Rect(0, 1050, 720, 30), Color(255, 255, 255, 95));
    ui.font(16)->drawCenter(c, "flowOS Music 1.0 · no streaming service",
                            Rect(0, 1080, 720, 26), Color(255, 255, 255, 65));
}

}  // namespace flowos
