#pragma once
#include <string>

#include "holo/canvas.h"

namespace holo {

enum class Icon {
    None,
    Back, Backspace, Up, Forward, Close, Check, ChevronDown, ChevronUp, ChevronRight,
    Menu, Overflow, Search, Add, Remove, Delete, Edit, Share, Refresh, Info,
    Home, Recents, Phone, CallEnd, PhoneIncoming, PhoneOutgoing, PhoneMissed,
    Message, Person, People, Settings, Clock, Calculator, Gallery, Music,
    Browser, Folder, File, Image, Download, Lock, Camera, Alarm, Play, Pause,
    Next, Prev, Shuffle, Repeat, Speaker, Mute, Speakerphone, Keypad, Mic,
    Wifi, Signal, Battery, Data, Airplane, Bluetooth, Volume, Brightness,
    Storage, Apps, Warning, Star, Heart, Location, Shield, Globe, Language,
    Backup, About, Power, Reboot, Timer, Stopwatch, History, Send, Attach,
    Grid, List, Sort, Favorite, Account, ArrowUp, ArrowDown, FlowLogo
};

void setIconAssetDirectory(const std::string& dir);
bool drawImageAsset(Canvas& c, const std::string& name, const Rect& box, bool smooth = true);
bool drawImageAssetTinted(Canvas& c, const std::string& name, const Rect& box, Color tint,
                          bool smooth = true);
// Draw an unmodified AOSP *.9.png asset, stretching only the marked regions.
bool drawNinePatchAsset(Canvas& c, const std::string& name, const Rect& box);
void drawIcon(Canvas& c, Icon icon, const Rect& box, Color color, float stroke = 0);
// Richer launcher icon. appId matches the flowOS application id.
void drawAppIcon(Canvas& c, const std::string& appId, const Rect& box);
void drawFlowLogo(Canvas& c, const Rect& box, Color cloud, Color flow, bool glow = false);
const char* iconName(Icon icon);

}  // namespace holo
