#pragma once
#include <string>
#include <vector>

#include "holo/font.h"
#include "holo/types.h"

namespace flowos {

class Shell;
class UI;

class Launcher {
public:
    explicit Launcher(Shell& shell);
    void draw(UI& ui);
    bool onBack();
    void goHomePage();
    bool overlayOpen() const { return drawerOpen_ || searchOpen_; }
    void openDrawer(bool open);
    void openSearch();
    void closeSearch();
    void setPage(int page);
    int page() const { return page_; }
    void reset();
    holo::Color themeAccent() const;

private:
    void drawHomePage(UI& ui, int pageIndex, float offsetX);
    void drawDock(UI& ui);
    void drawDrawer(UI& ui);
    void drawSearch(UI& ui);
    void drawWidgetPage(UI& ui, int pageIndex, float offsetX);
    void drawSearchWidget(UI& ui, float x, float y, float w);
    void drawClockWidget(UI& ui, float x, float y, float w);
    void drawPeopleWidget(UI& ui, float x, float y, float w);

    Shell& shell_;
    holo::Fonts& fonts_;
    float pageF_ = 0.f;
    int page_ = 0;
    float dragStartPage_ = 0.f;
    bool pageDragging_ = false;
    bool pressStartedOnIcon_ = false;
    int64_t lastTouchMs_ = 0;
    float drawerProgress_ = 0.f;
    bool drawerOpen_ = false;
    float drawerTarget_ = 0.f;
    float drawerScroll_ = 0.f;
    int drawerTab_ = 0;
    bool searchOpen_ = false;
    bool searchFocusRequest_ = false;
    std::string searchText_;
    float searchScroll_ = 0.f;
    int64_t openedAt_ = 0;
    bool longPressMenuHandled_ = false;
    int64_t pressAt_ = 0;
    float pressX_ = 0, pressY_ = 0;
    bool interactive_ = true;
};

}  // namespace flowos
