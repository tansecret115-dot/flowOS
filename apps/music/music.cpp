#include "apps.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <set>
#include <vector>

#include "shell.h"
#include "ui.h"

using namespace holo;

namespace flowos {
namespace {
std::string durationStr(int seconds) {
    char b[16];
    std::snprintf(b, sizeof(b), "%d:%02d", seconds / 60, seconds % 60);
    return b;
}
std::string playIconAsset(int repeatMode) {
    if (repeatMode == 1) return "music/ic_mp_repeat_all_btn";
    if (repeatMode == 2) return "music/ic_mp_repeat_once_btn";
    return "music/ic_mp_repeat_off_btn";
}
}  // namespace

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
    if (!albumFilter_.empty()) { albumFilter_.clear(); return true; }
    if (tab_ != 2) { tab_ = 2; return true; }
    return false;
}

void MusicApp::playTrack(const std::vector<Track>& list, int index) {
    if (index < 0 || index >= (int)list.size()) return;
    track_ = index;
    positionSec_ = 0;
    playing_ = true;
    started_ = true;
}

void MusicApp::draw(UI& ui) {
    // Stock Android 4.0.4 Music (Theme.NoTitleBar) with the 64dp top
    // TabWidget (Artists / Albums / Songs / Playlists), 64dp list rows and
    // the 64dp bottom now-playing bar. Dark surfaces in both system themes.
    if (!ui.theme.dark) ui.theme = holo::Theme::holoDark();
    Canvas& c = ui.c;
    auto list = tracks();
    if (track_ < 0 || track_ >= (int)list.size()) track_ = 0;
    int64_t now = ui.now;
    if (lastTick_ == 0) lastTick_ = now;
    if (playing_ && !seeking_) {
        double dt = (now - lastTick_) / 1000.0;
        positionSec_ += dt;
        if (positionSec_ >= list[track_].seconds) {
            if (repeatMode_ == 2) {
                positionSec_ = 0;
            } else {
                int next = track_ + 1;
                if (shuffle_) next = (track_ + 2 + (int)(now / 1000) % 4) % (int)list.size();
                if (next >= (int)list.size()) {
                    if (repeatMode_ == 1) next = 0;
                    else { positionSec_ = list[track_].seconds; playing_ = false; next = track_; }
                }
                track_ = next;
                positionSec_ = 0;
            }
        }
    }
    lastTick_ = now;
    c.clear(Color::hex(0x000000));
    if (screen_ == 1) drawPlayer(ui, list);
    else drawBrowser(ui, list);
}

void MusicApp::drawNowPlayingBar(UI& ui, const std::vector<Track>& list) {
    Canvas& c = ui.c;
    if (!started_ || screen_ == 1) return;
    Rect bar(0, 1184 - 128, 720, 128);   // 64dp nowplaying.xml
    if (!drawNinePatchAsset(c, "music/music_bottom_playback_bg", bar))
        c.gradientV(bar, Color::hex(0x3a3a3a), Color::hex(0x242424));
    bool down = ui.pointer.down && bar.contains(ui.pointer.x, ui.pointer.y) && ui.appInputEnabled;
    if (down) c.fillRect(bar, ui.theme.rowPressed);
    const Track& t = list[track_];
    Font* tf = ui.medium(36);   // textAppearanceMedium 18sp
    Font* af = ui.font(28);     // textAppearanceSmall 14sp
    tf->draw(c, tf->ellipsize(t.title, 560), 20, bar.y + 48, ui.theme.textPrimary);
    af->draw(c, af->ellipsize(t.artist, 560), 20, bar.y + 88, ui.theme.textSecondary);
    Rect icon(bar.right() - 32 - 64, bar.cy() - 32, 64, 64);
    drawImageAsset(c, "music/indicator_ic_mp_playing_large", icon);
    if (ui.tap(UI::id("music.nowbar"), bar)) {
        screen_ = 1;
        ui.clearFocus();
        ui.hideKeyboard();
    }
}

void MusicApp::drawBrowser(UI& ui, const std::vector<Track>& list) {
    Canvas& c = ui.c;
    // Top TabWidget (buttonbar.xml): 64dp tall, four equal tabs with
    // drawableTop 48x48hdpi tab icons and 14sp labels.
    static const char* tabSel[4] = {
        "music/ic_tab_artists_selected", "music/ic_tab_albums_selected",
        "music/ic_tab_songs_selected", "music/ic_tab_playlists_selected"};
    static const char* tabUnsel[4] = {
        "music/ic_tab_artists_unselected", "music/ic_tab_albums_unselected",
        "music/ic_tab_songs_unselected", "music/ic_tab_playlists_unselected"};
    static const char* tabLabel[4] = {"Artists", "Albums", "Songs", "Playlists"};
    Rect tabBar(0, 48, 720, 128);
    for (int i = 0; i < 4; i++) {
        Rect tr(i * 180.f, tabBar.y, 180, tabBar.h);
        bool sel = tab_ == i;
        bool down = ui.pointer.down && tr.contains(ui.pointer.x, ui.pointer.y);
        const char* bgAsset = down ? "music/buttonbar_pressed"
                                   : (sel ? "music/buttonbar_active" : "music/buttonbar_inactive");
        if (!drawNinePatchAsset(c, bgAsset, tr))
            c.fillRect(tr, sel ? Color::hex(0x3a3a3a) : Color::hex(0x222222));
        drawImageAsset(c, sel ? tabSel[i] : tabUnsel[i], Rect(tr.cx() - 32, tabBar.y + 14, 64, 64));
        ui.font(28)->drawCenter(c, tabLabel[i], Rect(tr.x, tabBar.y + 80, tr.w, 36),
                                sel ? Color::hex(0xffffff) : Color::hex(0x9a9a9a));
        if (ui.tap(UI::id("music.tab.") + i * 31, tr)) {
            if (tab_ == i && i == 2) albumFilter_.clear();
            tab_ = i;
            expandedArtist_ = -1;
            if (i == 2) albumFilter_.clear();
        }
        (void)ui;
    }
    c.fillRect(Rect(0, 176, 720, 1), Color::hex(0x111111));
    float listTop = 177.f;
    float listBottom = (started_ ? (1184.f - 128.f) : 1184.f);
    float viewH = listBottom - listTop;
    const Track& cur = list[track_];

    if (tab_ == 0) {
        // Artists tab (ArtistAlbumBrowserActivity + ExpandableListView):
        // artist group rows; expanding reveals album child rows.
        std::vector<std::string> artists;
        for (auto& t : list)
            if (std::find(artists.begin(), artists.end(), t.artist) == artists.end())
                artists.push_back(t.artist);
        std::sort(artists.begin(), artists.end());
        struct RowInfo { int artistIdx; std::vector<std::string> albums; int songs; float h; };
        std::vector<RowInfo> groups;
        float contentH = 0;
        for (int ai = 0; ai < (int)artists.size(); ai++) {
            RowInfo ri;
            ri.artistIdx = ai;
            ri.songs = 0;
            for (auto& t : list) {
                if (t.artist != artists[ai]) continue;
                ri.songs++;
                if (std::find(ri.albums.begin(), ri.albums.end(), t.album) == ri.albums.end())
                    ri.albums.push_back(t.album);
            }
            float h = 128.f;
            if (expandedArtist_ == ai) h += ri.albums.size() * 128.f;
            ri.h = h;
            contentH += h;
            groups.push_back(ri);
        }
        float baseY = ui.beginScroll(UI::id("music.artists.scroll"), Rect(0, listTop, 720, viewH),
                                     std::max(viewH, contentH), 0);
        float y = baseY;
        for (auto& g : groups) {
            const std::string& artist = artists[g.artistIdx];
            Rect row(0, y, 720, 128);
            if (ui.pointer.down && row.contains(ui.pointer.x, ui.pointer.y))
                c.fillRect(row, ui.theme.rowPressed);
            bool expanded = expandedArtist_ == g.artistIdx;
            drawIcon(c, expanded ? Icon::ChevronDown : Icon::ChevronRight,
                     Rect(20, y + 48, 32, 32), ui.theme.textSecondary, 2.2f);
            ui.font(36)->draw(c, artist, 112, y + 54, ui.theme.textPrimary);
            std::string sub = std::to_string(g.albums.size()) + (g.albums.size() == 1 ? " album" : " albums") +
                              " · " + std::to_string(g.songs) + (g.songs == 1 ? " song" : " songs");
            ui.font(28)->draw(c, sub, 112, y + 90, ui.theme.textSecondary);
            c.fillRect(Rect(0, y + 127, 720, 1), Color(255, 255, 255, 26));
            if (ui.tap(UI::id("music.artist.") + g.artistIdx * 67, row))
                expandedArtist_ = expanded ? -1 : g.artistIdx;
            y += 128;
            if (expanded) {
                for (auto& alb : g.albums) {
                    Rect child(0, y, 720, 128);
                    if (ui.pointer.down && child.contains(ui.pointer.x, ui.pointer.y))
                        c.fillRect(child, ui.theme.rowPressed);
                    // Child row: 64dp album art placeholder icon at left.
                    drawImageAsset(c, "music/albumart_mp_unknown_list",
                                   Rect(0, y, 128, 125));
                    int cnt = 0;
                    for (auto& t : list) if (t.artist == artist && t.album == alb) cnt++;
                    ui.font(36)->draw(c, alb, 146, y + 54, ui.theme.textPrimary);
                    ui.font(28)->draw(c, artist, 146, y + 90, ui.theme.textSecondary);
                    ui.font(24)->drawRightCenter(c, std::to_string(cnt) + (cnt == 1 ? " song" : " songs"),
                                                 698, Rect(0, y, 720, 128), Color(255, 255, 255, 130));
                    c.fillRect(Rect(0, y + 127, 720, 1), Color(255, 255, 255, 26));
                    if (ui.tap(UI::id("music.artist.album.") + (int)(y * 3), child)) {
                        albumFilter_ = alb;
                        tab_ = 2;
                    }
                    y += 128;
                }
            }
        }
        ui.endScroll();
    } else if (tab_ == 1) {
        // Albums tab (AlbumBrowserActivity + TrackBrowser list).
        std::vector<std::string> albums;
        for (auto& t : list)
            if (std::find(albums.begin(), albums.end(), t.album) == albums.end())
                albums.push_back(t.album);
        std::sort(albums.begin(), albums.end());
        float contentH = std::max(viewH, (float)albums.size() * 128.f);
        float baseY = ui.beginScroll(UI::id("music.albums.scroll"), Rect(0, listTop, 720, viewH),
                                     contentH, 0);
        float y = baseY;
        for (size_t ai = 0; ai < albums.size(); ai++) {
            Rect row(0, y, 720, 128);
            if (ui.pointer.down && row.contains(ui.pointer.x, ui.pointer.y))
                c.fillRect(row, ui.theme.rowPressed);
            // Generated album art thumbnail in the 64dp icon slot.
            Rect icon(0, y, 128, 128);
            c.gradientV(icon, list[0].color, Color::hex(0x101418));
            for (auto& t : list) if (t.album == albums[ai]) {
                c.gradientV(icon, t.color, Color::hex(0x0a1015));
                break;
            }
            c.fillCircle(icon.cx(), icon.cy(), 28, Color(10, 14, 18, 210));
            c.fillCircle(icon.cx(), icon.cy(), 14, Color(24, 30, 35, 255));
            int cnt = 0, total = 0;
            std::string artist;
            for (auto& t : list) if (t.album == albums[ai]) {
                cnt++; total += t.seconds; artist = t.artist;
            }
            ui.font(36)->draw(c, albums[ai], 146, y + 54, ui.theme.textPrimary);
            ui.font(28)->draw(c, artist, 146, y + 90, ui.theme.textSecondary);
            ui.font(24)->drawRightCenter(c, durationStr(total), 698, Rect(0, y, 720, 128),
                                         Color(255, 255, 255, 130));
            c.fillRect(Rect(0, y + 127, 720, 1), Color(255, 255, 255, 26));
            if (ui.tap(UI::id("music.album.") + (int)ai * 47, row)) {
                albumFilter_ = albums[ai];
                tab_ = 2;
            }
            y += 128;
        }
        ui.endScroll();
    } else if (tab_ == 2) {
        // Songs tab (TrackBrowserActivity list; 64dp rows, 18sp title, 14sp
        // artist, 12sp bold duration, play indicator on current track).
        std::vector<int> idx;
        for (int i = 0; i < (int)list.size(); i++)
            if (albumFilter_.empty() || list[i].album == albumFilter_) idx.push_back(i);
        float headerH = albumFilter_.empty() ? 0.f : 96.f;
        if (!albumFilter_.empty()) {
            Rect hb(0, listTop, 720, headerH);
            c.fillRect(hb, Color::hex(0x181818));
            drawIcon(c, Icon::Back, Rect(18, hb.cy() - 18, 36, 36), ui.theme.textSecondary, 2.6f);
            ui.font(36)->drawLeftCenter(c, albumFilter_, 66, hb, ui.theme.textPrimary);
            if (ui.tap(UI::id("music.filter.back"), hb)) albumFilter_.clear();
        }
        float top = listTop + headerH;
        float h = listBottom - top;
        float contentH = std::max(h, (float)idx.size() * 128.f);
        float baseY = ui.beginScroll(UI::id("music.songs.scroll"), Rect(0, top, 720, h),
                                     contentH, 0);
        float y = baseY;
        for (int ti : idx) {
            const Track& t = list[ti];
            Rect row(0, y, 720, 128);
            if (ui.pointer.down && row.contains(ui.pointer.x, ui.pointer.y))
                c.fillRect(row, ui.theme.rowPressed);
            if (ti == track_ && started_) c.fillRect(row, ui.theme.rowSelected);
            Rect icon(0, y, 128, 128);
            c.gradientV(icon, t.color, Color::hex(0x0a1015));
            c.fillCircle(icon.cx(), icon.cy(), 28, Color(10, 14, 18, 210));
            c.fillCircle(icon.cx(), icon.cy(), 14, Color(24, 30, 35, 255));
            ui.font(36)->draw(c, t.title, 146, y + 52, ui.theme.textPrimary);
            ui.font(28)->draw(c, t.artist, 146, y + 88, ui.theme.textSecondary);
            ui.bold(24)->drawRightCenter(c, durationStr(t.seconds), 698,
                                         Rect(0, y, 720, 52), Color(255, 255, 255, 130));
            if (ti == track_ && started_) {
                drawImageAsset(c, "music/indicator_ic_mp_playing_list",
                               Rect(720 - 24 - 36, y + 74, 36, 36));
            }
            c.fillRect(Rect(0, y + 127, 720, 1), Color(255, 255, 255, 26));
            if (ui.tap(UI::id("music.track.") + ti * 41, row)) playTrack(list, ti);
            if (ui.longPress(UI::id("music.track.long.") + ti * 41, row)) {
                int tti = ti;
                ui.showMenu(ui.pointer.x, ui.pointer.y, {
                    {Icon::Play, "Play", [this, &list, tti] { playTrack(list, tti); }, false, false}
                });
            }
            y += 128;
        }
        ui.endScroll();
    } else {
        // Playlists tab: built-in playlist rows.
        struct PL { const char* title; const char* icon; int kind; };
        PL pls[] = {
            {"Recently added", "music/ic_mp_playlist_recently_added_list", 0},
            {"All songs", "music/ic_mp_playlist_list", 1},
        };
        float contentH = std::max(viewH, 2 * 128.f);
        float baseY = ui.beginScroll(UI::id("music.playlists.scroll"), Rect(0, listTop, 720, viewH),
                                     contentH, 0);
        float y = baseY;
        for (int i = 0; i < 2; i++) {
            Rect row(0, y, 720, 128);
            if (ui.pointer.down && row.contains(ui.pointer.x, ui.pointer.y))
                c.fillRect(row, ui.theme.rowPressed);
            drawImageAsset(c, pls[i].icon, Rect(20, y + 28, 72, 72));
            ui.font(36)->draw(c, pls[i].title, 126, y + 62, ui.theme.textPrimary);
            std::string sub = std::to_string(list.size()) + " songs";
            ui.font(28)->draw(c, sub, 126, y + 98, ui.theme.textSecondary);
            c.fillRect(Rect(0, y + 127, 720, 1), Color(255, 255, 255, 26));
            if (ui.tap(UI::id("music.playlist.") + i * 53, row)) {
                albumFilter_.clear();
                tab_ = 2;
                if (pls[i].kind == 1) {
                    shuffle_ = true;
                    playTrack(list, 0);
                }
            }
            y += 128;
        }
        ui.endScroll();
    }
    drawNowPlayingBar(ui, list);
    (void)cur;
}

void MusicApp::drawPlayer(UI& ui, const std::vector<Track>& list) {
    Canvas& c = ui.c;
    const Track& t = list[track_];
    (void)ui;
    // audio_player.xml: top area weight 1 (220dp album art + current
    // playlist/shuffle/repeat column), artist/album/song info rows, then
    // audio_player_common controls and the green-gradient SeekBar.
    const float topY = 48.f, totalH = 1136.f;
    const float infoH = 88.f + 88.f + 80.f;
    const float commonH = 2.f + 114.f + 72.f;
    const float topH = totalH - infoH - commonH;   // 692
    // Album art: 220dp = 440px with album_border_large.9 background.
    Rect art(8, topY + (topH - 456.f) * 0.5f + 16, 440, 440);
    if (!drawNinePatchAsset(c, "music/album_border_large", art)) {
        c.fillRect(art, Color::hex(0x151515));
        c.strokeRect(art, Color::hex(0x444444), 2);
    }
    Rect inner = art.inset(22);
    c.gradientV(inner, t.color, Color::hex(0x0a1015));
    float r = std::min(inner.w, inner.h) * 0.34f;
    c.fillCircle(inner.cx(), inner.cy(), r, Color(10, 14, 18, 220));
    c.strokeCircle(inner.cx(), inner.cy(), r, Color(255, 255, 255, 55), 2);
    c.fillCircle(inner.cx(), inner.cy(), r * 0.62f, Color(24, 30, 35, 255));
    c.fillCircle(inner.cx(), inner.cy(), r * 0.16f, t.color);
    // Right column: 85dp x 54dp buttons with 14dp/20dp top margins.
    float colX = 452.f + (720.f - 452.f - 170.f) * 0.5f;
    float colY = topY + (topH - 432.f) * 0.5f;
    Rect curList(colX, colY, 170, 108);
    Rect shuffleBtn(colX, colY + 148, 170, 108);
    Rect repeatBtn(colX, colY + 296, 170, 108);
    auto imgBtn = [&](const Rect& r, const std::string& asset, int idv) {
        bool down = ui.pointer.down && r.contains(ui.pointer.x, ui.pointer.y);
        if (down) c.fillRoundRect(r, 4, ui.theme.rowPressed);
        if (!drawImageAsset(c, asset, Rect(r.cx() - 32, r.cy() - 32, 64, 64))) {
            drawIcon(c, Icon::Play, Rect(r.cx() - 24, r.cy() - 24, 48, 48), ui.theme.textPrimary, 2);
        }
        return ui.tap(idv, r);
    };
    if (imgBtn(curList, "music/ic_mp_current_playlist_btn", UI::id("music.curlist"))) {
        screen_ = 0;
        tab_ = 2;
        albumFilter_.clear();
    }
    if (imgBtn(shuffleBtn, shuffle_ ? "music/ic_mp_shuffle_on_btn" : "music/ic_mp_shuffle_off_btn",
               UI::id("music.shuffle")))
        shuffle_ = !shuffle_;
    if (imgBtn(repeatBtn, playIconAsset(repeatMode_), UI::id("music.repeat")))
        repeatMode_ = (repeatMode_ + 1) % 3;

    // Info rows: artist 18sp bold, album 14sp, track 14sp with AOSP icons.
    float y = topY + topH;
    auto infoRow = [&](const char* iconAsset, const std::string& text, bool bold, float rowH,
                       float padTop, float textSize) {
        if (drawImageAsset(c, iconAsset, Rect(22, y + padTop, 64, 64))) {
            // native hdpi icon scaled to the 32dp action size
        }
        Font* f = bold ? ui.bold((int)textSize) : ui.font((int)textSize);
        f->drawLeftCenter(c, f->ellipsize(text, 720 - 94 - 16), 94,
                          Rect(0, y + padTop, 720, 64), ui.theme.textPrimary);
        y += rowH;
    };
    infoRow("music/ic_mp_artist_playback", t.artist, true, 88, 8, 36);
    infoRow("music/ic_mp_album_playback", t.album, false, 88, 8, 28);
    infoRow("music/ic_mp_song_playback", t.title, false, 80, 0, 28);

    // audio_player_common: 1px white line, #ff5a5a5a controls row, SeekBar.
    c.fillRect(Rect(0, y, 720, 2), Color::hex(0xffffff));
    Rect ctrlRow(0, y + 2, 720, 114);
    c.fillRect(ctrlRow, Color::hex(0x5a5a5a));
    char pt[16], dt[16];
    std::snprintf(pt, sizeof(pt), "%d:%02d", (int)positionSec_ / 60, (int)positionSec_ % 60);
    std::snprintf(dt, sizeof(dt), "%d:%02d", t.seconds / 60, t.seconds % 60);
    ui.bold(28)->draw(c, pt, 10, ctrlRow.bottom() - 18, ui.theme.textPrimary);
    ui.bold(28)->drawRightCenter(c, dt, 710, Rect(0, ctrlRow.y, 720, ctrlRow.h - 10),
                                 ui.theme.textPrimary);
    float midY = ctrlRow.y + 10 + 52;   // MediaButton 52dp high, top-aligned?
    // Controls vertically centered in the 52dp buttons row.
    float btnCy = ctrlRow.y + 52 + 2;
    Rect prevBtn(147, ctrlRow.y + 2, 142, 104);
    Rect playBtn(289, ctrlRow.y + 2, 142, 104);
    Rect nextBtn(431, ctrlRow.y + 2, 142, 104);
    auto mediaBtn = [&](const Rect& r, const std::string& asset, int idv) {
        bool down = ui.pointer.down && r.contains(ui.pointer.x, ui.pointer.y);
        if (down) c.fillRect(r, Color(255, 255, 255, 32));
        drawImageAsset(c, asset, Rect(r.cx() - 32, r.cy() - 32, 64, 64));
        return ui.tap(idv, r);
    };
    if (mediaBtn(prevBtn, "action/media_previous", UI::id("music.prev"))) {
        track_ = (track_ - 1 + (int)list.size()) % (int)list.size();
        positionSec_ = 0;
        started_ = true;
    }
    if (mediaBtn(playBtn, playing_ ? "action/media_pause" : "action/media_play",
                 UI::id("music.playpause"))) {
        playing_ = !playing_;
        started_ = true;
    }
    if (mediaBtn(nextBtn, "action/media_next", UI::id("music.next"))) {
        track_ = (track_ + 1) % (int)list.size();
        positionSec_ = 0;
        started_ = true;
    }
    (void)midY; (void)btnCy;
    // SeekBar: 36dp = 72px tall row with #ff5a5a5a background, old Music
    // progress gradient (#85d20f -> #466607), handle image.
    Rect seekArea(0, y + 2 + 114, 720, 72);
    c.fillRect(seekArea, Color::hex(0x5a5a5a));
    Rect trackRect(16, seekArea.cy() - 4, 688, 10);
    c.gradientV(trackRect.inset(2), Color(0x3f, 0x80, 0x80, 0x80), Color(0x7f, 0x00, 0x00, 0x00));
    float frac = std::clamp((float)positionSec_ / std::max(1, t.seconds), 0.f, 1.f);
    float knobX = trackRect.x + trackRect.w * frac;
    if (frac > 0) {
        Rect pr(trackRect.x, trackRect.y, knobX - trackRect.x, trackRect.h);
        c.gradientV(pr, Color::hex(0x85d20f), Color::hex(0x466607));
    }
    drawImageAsset(c, "music/now_playing_progress_handle_normal",
                   Rect(knobX - 20, seekArea.cy() - 35, 40, 70));
    Rect hit(0, seekArea.y, 720, seekArea.h);
    if (ui.pointer.pressed && hit.contains(ui.pointer.x, ui.pointer.y)) seeking_ = true;
    if (seeking_ && ui.pointer.down) {
        float f = std::clamp((ui.pointer.x - trackRect.x) / trackRect.w, 0.f, 1.f);
        positionSec_ = f * t.seconds;
    }
    if (seeking_ && ui.pointer.released) seeking_ = false;
}

}  // namespace flowos
