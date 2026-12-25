#pragma once
#include <functional>
#include <map>
#include <string>
#include <vector>

#include "app.h"
#include "flowos/services.h"
#include "holo/icons.h"
#include "holo/image.h"
#include "compatibility/apk/apk.h"

namespace flowos {

// AOSP PackageInstaller UninstallerActivity / UninstallAppProgress flow,
// shared by APK Installer details and Settings > Apps > App info.
struct UninstallFlow {
    int step = 0;   // 0 none, 1 uninstall_confirm, 2 uninstalling, 3 result
    int64_t stepAt = 0;
    apk::Package pkg;
    bool ok = true;
    std::string error;
};

bool drawUninstallFlow(UI& ui, UninstallFlow& flow, const std::string& appsRoot,
                       const std::function<void()>& onDone);
bool handleUninstallBack(UninstallFlow& flow, const std::function<void()>& onDone);

class CalculatorApp : public App {
public:
    const char* id() const override { return "calculator"; }
    const char* title() const override { return "Calculator"; }
    void draw(UI& ui) override;
    bool onBack() override;

private:
    std::string evaluate(const std::string& expr, bool& ok) const;
    void token(const std::string& t);
    void calculate();
    std::string expr_;
    std::string result_ = "0";
    bool evaluated_ = false;
    bool error_ = false;
    bool history_ = false;
    bool advanced_ = false;
    std::vector<std::pair<std::string, std::string>> historyItems_;
};

class ClockApp : public App {
public:
    const char* id() const override { return "clock"; }
    const char* title() const override { return "Clock"; }
    void draw(UI& ui) override;
    bool onBack() override;
    void onResume() override;

private:
    enum class View { Desk, Alarms, Stopwatch, Timer, Settings };
    enum class Modal { None, Time, Repeat, Volume };
    void drawDesk(UI& ui);
    void drawAlarms(UI& ui);
    void drawClockSettings(UI& ui);
    void drawStopwatch(UI& ui);
    void drawTimer(UI& ui);
    void drawAlarmEditor(UI& ui);
    void drawTimeModal(UI& ui, float dimFrom);
    void drawRepeatModal(UI& ui, float dimFrom);
    void drawVolumeModal(UI& ui);
    void drawModalScrim(UI& ui);
    void openEditor(const AlarmService::Alarm* existing);
    View view_ = View::Desk;
    Modal modal_ = Modal::None;
    bool editing_ = false;
    bool adding_ = false;
    AlarmService::Alarm edit_{};
    std::string editLabel_;
    int editRepeat_ = 0;
    bool editVibrate_ = true;
    std::string editRingtone_ = "Silent";
    int tpHour_ = 0, tpMinute_ = 0;
    int wheel_ = 0;             // 0 none, 1 hour, 2 minute, 3 AM/PM (active drag)
    float wheelDownY_ = 0;
    int wheelStartHour_ = 0, wheelStartMinute_ = 0;
    bool wheelStartPm_ = false;
    bool wheelMoved_ = false;
    // AOSP NumberPicker SMALL (input controls) state per wheel. All wheels
    // start in SMALL mode like onAttachedToWindow()->showInputControls();
    // touching a wheel expands it to the selector wheel while dragging.
    bool wheelSmall_[4] = {true, true, true, true};
    int wheelFocus_ = 0;        // wheel owning the EditText focus (0 none)
    std::string wheelText_, wheelValid_, wheelSeenText_;
    bool wheelFresh_ = false;
    int64_t wheelLastTapAt_[4] = {0, 0, 0, 0};
    int wheelCollapseWheel_ = 0;
    int64_t wheelCollapseAt_ = 0;
    bool timeKbShift_ = false;  // layout uses previous frame's keyboard state
    int editVolume_ = 5;   // AOSP STREAM_ALARM level 0..7
    bool repeatSel_[7] = {false, false, false, false, false, false, false};
    bool stopwatchRunning_ = false;
    int64_t stopwatchStart_ = 0;
    int64_t stopwatchAccum_ = 0;
    std::vector<int64_t> laps_;
    int timerMinutes_ = 5;
    int timerSeconds_ = 0;
    bool timerRunning_ = false;
    int64_t timerEnd_ = 0;
    bool timerDone_ = false;
    int64_t lastTick_ = 0;
};

class PhoneApp : public App {
public:
    const char* id() const override { return "phone"; }
    const char* title() const override { return "Phone"; }
    void draw(UI& ui) override;
    bool onBack() override;
    void onResume() override;

private:
    void drawKeypad(UI& ui, float top);
    void drawCallLog(UI& ui, float top);
    void drawContacts(UI& ui, float top);
    void dial(UI& ui);
    void clearLog(UI& ui);
    int tab_ = 0;
    std::string number_;
    bool logSeen_ = false;
};

class ContactsApp : public App {
public:
    const char* id() const override { return "contacts"; }
    const char* title() const override { return "People"; }
    void draw(UI& ui) override;
    bool onBack() override;
    void onResume() override;

private:
    enum class Screen { List, Detail, Edit };
    void drawList(UI& ui);
    void drawDetail(UI& ui);
    void drawEdit(UI& ui);
    void startNewContact();
    Screen screen_ = Screen::List;
    int selectedId_ = -1;
    std::string search_;
    bool searchMode_ = false;
    bool focusSearch_ = false;
    std::string editName_, editNumber_, editEmail_;
    bool editingNew_ = false;
};

class MessagingApp : public App {
public:
    const char* id() const override { return "messaging"; }
    const char* title() const override { return "Messaging"; }
    void draw(UI& ui) override;
    bool onBack() override;
    void onResume() override;

private:
    void drawList(UI& ui);
    void drawThread(UI& ui);
    void drawNewMessage(UI& ui);
    void openConversation(int threadId);
    void showAttachChooser(UI& ui);
    void setAttachment(int which);
    void composePanel(UI& ui, float viewBottom, bool inThread);
    float attachmentEditorHeight() const;
    void drawAttachmentEditor(UI& ui, float y);
    void drawMessageDetails(const SmsMessage& m, const SmsThread& t);
    bool sendCurrent(int threadId);
    int threadId_ = -1;
    int screen_ = 0;  // 0 list, 1 thread, 2 new
    std::string compose_;
    std::string newNumber_;
    bool composeFocusRequest_ = false;
    bool scrollBottom_ = false;
    int64_t lastMessageCount_ = 0;
    bool newFocus_ = false;
    // Pending attachment for the next outgoing MMS.
    std::string attachKind_, attachName_, attachDetail_, attachAsset_;
    bool attachFocus_ = false;
    std::map<std::string, holo::Image> imageCache_;
};

class SettingsApp : public App {
public:
    const char* id() const override { return "settings"; }
    const char* title() const override { return "Settings"; }
    void draw(UI& ui) override;
    bool onBack() override;
    void onResume() override;

private:
    enum Screen {
        Main, Wifi, WiredNetwork, MobileNetwork, Operators, ApnEditor, DataUsage, Sound, Display,
        WallpaperPicker, Storage, Battery, Apps, AppInfo, Security, OwnerInfo,
        Language, Backup, DateTime, Simulation, SimNumbers, About, Power, CarrierName
    };
    Screen screen_ = Main;
    std::vector<Screen> nav_;
    void go(Screen s);
    void back();
    void drawMain(UI& ui);
    void drawWifi(UI& ui);
    void drawWiredNetwork(UI& ui);
    void drawMobileNetwork(UI& ui);
    void drawOperators(UI& ui);
    void drawApnEditor(UI& ui);
    void drawDataUsage(UI& ui);
    void drawSound(UI& ui);
    void drawDisplay(UI& ui);
    void drawWallpaperPicker(UI& ui);
    void drawStorage(UI& ui);
    void drawBattery(UI& ui);
    void drawApps(UI& ui);
    void drawAppInfo(UI& ui);
    void drawSecurity(UI& ui);
    void drawOwnerInfo(UI& ui);
    void drawLanguage(UI& ui);
    void drawBackup(UI& ui);
    void drawDateTime(UI& ui);
    void drawSimulation(UI& ui);
    void drawSimNumbers(UI& ui);
    void drawAbout(UI& ui);
    void drawPower(UI& ui);
    void drawCarrierName(UI& ui);
    void rowHeader(UI& ui, float y, const std::string& text);
    bool row(UI& ui, float y, holo::Icon icon, const std::string& title,
             const std::string& summary, bool chevron, bool selected = false);
    void toggleRow(UI& ui, float y, holo::Icon icon, const std::string& title,
                   const std::string& summary, const std::string& setting, bool def);
    void actionBar(UI& ui, const std::string& title, bool up = true);
    std::string selectedApk_;
    bool apkSelected_ = false;
    UninstallFlow uninstall_;
    int infoContact_ = -1;
    std::string editField_;
    bool ownerEdit_ = false;
    bool carrierEdit_ = false;
    std::string carrierName_;
    bool apnEditing_ = false;
    std::string apnName_, apnApn_, apnMcc_, apnMnc_;
    bool simNumbersLoaded_ = false;
    std::string simCallNumber_, simSmsNumber_;
    int wallpaperChoice_ = -1;
    bool wallpapersLoaded_ = false;
    std::vector<holo::Image> wallpaperImages_;
    std::vector<std::string> wallpaperNames_;
    bool scanStarted_ = false;
    int64_t scanAt_ = 0;
    int simEdit_ = 0;
};

class GalleryApp : public App {
public:
    const char* id() const override { return "gallery"; }
    const char* title() const override { return "Gallery"; }
    void draw(UI& ui) override;
    bool onBack() override;
    void onResume() override;

private:
    struct Pic { std::string path; std::string name; int width = 0, height = 0; };
    enum class Screen { Albums, Grid, Viewer };
    Screen screen_ = Screen::Albums;
    int album_ = -1;
    int picture_ = 0;
    std::vector<std::string> albums_;
    std::vector<std::vector<Pic>> pictures_;
    std::map<std::string, holo::Image> cache_;
    bool albumsInit_ = false;
    holo::Image current_;
    int currentIndex_ = -1;
    int64_t openedAt_ = 0;
    bool slideshow_ = false;
};

class MusicApp : public App {
public:
    const char* id() const override { return "music"; }
    const char* title() const override { return "Music"; }
    void draw(UI& ui) override;
    bool onBack() override;

private:
    struct Track { std::string title, artist, album; int seconds; holo::Color color; };
    static std::vector<Track> tracks();
    void drawBrowser(UI& ui, const std::vector<Track>& list);
    void drawPlayer(UI& ui, const std::vector<Track>& list);
    void drawNowPlayingBar(UI& ui, const std::vector<Track>& list);
    void playTrack(const std::vector<Track>& list, int index);
    int track_ = 0;
    bool playing_ = false;
    bool started_ = false;
    bool shuffle_ = false;
    int repeatMode_ = 0;   // 0 off, 1 repeat all, 2 repeat once
    double positionSec_ = 0;
    int64_t lastTick_ = 0;
    int screen_ = 0;       // 0 browser, 1 now playing
    int tab_ = 0;          // 0 Artists, 1 Albums, 2 Songs, 3 Playlists
    int expandedArtist_ = -1;
    std::string albumFilter_;   // empty = all songs
    bool seeking_ = false;
};

class BrowserApp : public App {
public:
    const char* id() const override { return "browser"; }
    const char* title() const override { return "Browser"; }
    void draw(UI& ui) override;
    bool onBack() override;
    void onResume() override;

private:
    struct Block {
        enum Type { Heading1, Heading2, Body, ListItem, Divider } type;
        std::string text;
        std::string href;
        bool bold = false;
    };
    void navigate(const std::string& url, bool addHistory = true);
    void loadPage(const std::string& url);
    void parseHtml(const std::string& html, const std::string& baseUrl);
    void drawPage(UI& ui);
    std::vector<Block> blocks_;
    std::string url_ = "flow://start";
    std::string title_ = "flowOS Web";
    std::string error_;
    std::string address_;
    bool editingAddress_ = false;
    bool addressFocus_ = false;
    std::vector<std::string> history_;
    int historyPos_ = -1;
    float scroll_ = 0;
    bool loading_ = false;
    bool resetScroll_ = true;
};

class FilesApp : public App {
public:
    const char* id() const override { return "files"; }
    const char* title() const override { return "File Manager"; }
    void draw(UI& ui) override;
    bool onBack() override;
    void onResume() override;

private:
    struct Entry { std::string name; bool dir; int64_t size; int64_t mtime; };
    enum class Screen { Browse, Viewer, Rename, NewFolder, Info };
    void refresh();
    void drawBrowse(UI& ui);
    void drawViewer(UI& ui);
    void drawRename(UI& ui);
    void openEntry(const std::string& full);
    Screen screen_ = Screen::Browse;
    std::string path_ = "/data";
    std::vector<Entry> entries_;
    int selected_ = -1;
    std::string renameTo_;
    std::string viewerPath_;
    std::string viewerText_;
    holo::Image viewerImage_;
    bool viewerIsImage_ = false;
    bool newFolder_ = false;
    bool fieldsLoaded_ = false;
};

class ApkInstallerApp : public App {
public:
    const char* id() const override { return "apk"; }
    const char* title() const override { return "APK Installer"; }
    void draw(UI& ui) override;
    bool onBack() override;
    void onResume() override;

private:
    void refresh();
    void loadSource(const std::string& path);
    void drawDetails(UI& ui, const apk::Package& p, bool installActions);
    void drawInstallConfirm(UI& ui);
    void drawInstallProgress(UI& ui);
    void drawInstallSnippet(UI& ui, const apk::Package& p, float progress, bool showProgress);
    void startInstallConfirm(UI& ui);
    void finishUninstall();
    bool hasCurrent_ = false;
    apk::Package current_;
    std::vector<apk::Package> installed_;
    std::string error_;
    std::string sourcePath_;
    std::string appsRoot_ = "/data/apps";
    // AOSP PackageInstaller flow: 0 details/list, 1 install_confirm,
    // 2 InstallAppProgress (installing), 3 installed, 4 install failed.
    int installStep_ = 0;
    int64_t installStepAt_ = 0;
    bool parseErrorPending_ = false;
    apk::Package installResult_;
    std::string installError_;
    UninstallFlow uninstall_;
};

class AboutApp : public App {
public:
    const char* id() const override { return "about"; }
    const char* title() const override { return "About flowOS"; }
    void draw(UI& ui) override;
    bool onBack() override { return false; }
};

}  // namespace flowos
