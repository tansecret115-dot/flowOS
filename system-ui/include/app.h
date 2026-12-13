#pragma once
#include <memory>
#include <string>
#include <vector>

namespace flowos {

class Shell;
class UI;

struct AppMeta {
    const char* id;
    const char* title;
    bool dock;
};

const std::vector<AppMeta>& appCatalog();
std::string appTitleFor(const std::string& id);

class App {
public:
    virtual ~App() = default;
    virtual const char* id() const = 0;
    virtual const char* title() const = 0;
    virtual void onStart(Shell& shell) { shell_ = &shell; }
    virtual void onResume() {}
    virtual void onPause() {}
    virtual void draw(UI& ui) = 0;
    virtual bool onBack() { return false; }
    virtual void onTick(UI& ui) {}

protected:
    Shell& shell() { return *shell_; }
    Shell* shell_ = nullptr;
};

std::unique_ptr<App> createApp(const std::string& id);

}  // namespace flowos
