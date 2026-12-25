// flowOS Android-x86-style hard-disk installer.
// Runs from the boot ISO when GRUB boots with flowos.installer=1.  Provides a
// Holo Dark wizard that partitions a target disk (MBR), installs GRUB BIOS
// boot images, formats the flowOS partition, copies the kernel/initramfs and
// boot configuration, seeds the persistent data layout, and reboots.
#include <dirent.h>
#include <fcntl.h>
#include <linux/fs.h>
#include <signal.h>
#include <sys/ioctl.h>
#include <sys/reboot.h>
#include <sys/stat.h>
#include <sys/sysmacros.h>
#include <time.h>
#include <unistd.h>

#include <algorithm>
#include <cerrno>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <thread>
#include <vector>

#include "holo/canvas.h"
#include "holo/font.h"
#include "holo/icons.h"
#include "holo/theme.h"
#include "platform.h"
#include "virtual_touch.h"

using namespace holo;

namespace {
volatile sig_atomic_t gStop = 0;
void onSignal(int) { gStop = 1; }

std::string assetRoot() {
    if (access("/usr/share/flowos/fonts/Roboto-Regular.ttf", R_OK) == 0) return "/usr/share/flowos";
    return "assets";
}

void kmsg(const char* msg) {
    int fd = open("/dev/kmsg", O_WRONLY | O_CLOEXEC);
    if (fd >= 0) { write(fd, msg, strlen(msg)); close(fd); }
    fprintf(stderr, "%s\n", msg);
}

int64_t steadyMs() {
    using namespace std::chrono;
    return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
}

constexpr int kLogicalWidth = 720;
constexpr int kLogicalHeight = 1280;

struct DisplayLayout {
    int dstW = kLogicalWidth, dstH = kLogicalHeight, dstX = 0, dstY = 0;
};

DisplayLayout fitDisplay(int physW, int physH) {
    DisplayLayout layout;
    if (physW <= 0 || physH <= 0) return layout;
    if (physW == kLogicalWidth && physH == kLogicalHeight) return layout;
    const float scale = std::min((float)physW / kLogicalWidth, (float)physH / kLogicalHeight);
    layout.dstW = std::max(1, (int)std::lround(kLogicalWidth * scale));
    layout.dstH = std::max(1, (int)std::lround(kLogicalHeight * scale));
    layout.dstX = (physW - layout.dstW) / 2;
    layout.dstY = (physH - layout.dstH) / 2;
    return layout;
}
bool isNative(const DisplayLayout& l) {
    return l.dstW == kLogicalWidth && l.dstH == kLogicalHeight && l.dstX == 0 && l.dstY == 0;
}
void mapPointer(const DisplayLayout& layout, flowos::PlatformInput& in) {
    if (isNative(layout)) return;
    const float x = (in.x - layout.dstX + 0.5f) * kLogicalWidth / layout.dstW - 0.5f;
    const float y = (in.y - layout.dstY + 0.5f) * kLogicalHeight / layout.dstH - 0.5f;
    in.x = std::clamp((int)std::lround(x), 0, kLogicalWidth - 1);
    in.y = std::clamp((int)std::lround(y), 0, kLogicalHeight - 1);
}
void drawMouseCursor(Canvas& canvas, int x, int y, bool down) {
    const Color outline(0, 0, 0, 235);
    const Color fill = down ? Color::hex(0x33b5e5) : Color::hex(0xf5f7f8);
    auto tri = [&](float ax, float ay, float bx, float by, float cx, float cy, Color c) {
        canvas.fillTriangle(x + ax, y + ay, x + bx, y + by, x + cx, y + cy, c);
    };
    auto quad = [&](float ax, float ay, float bx, float by, float cx, float cy,
                    float dx, float dy, Color c) {
        tri(ax, ay, bx, by, cx, cy, c); tri(ax, ay, cx, cy, dx, dy, c);
    };
    tri(0, 0, 0, 29, 22, 19, outline);
    quad(7, 16, 11, 31, 16, 29, 12, 15, outline);
    tri(3, 6, 3, 22, 16, 16, fill);
    quad(10, 19, 13, 27, 14, 26, 11, 17, fill);
}
void presentFrame(Canvas& frame, Canvas& scaled, flowos::FbPlatform& platform,
                  const DisplayLayout& layout) {
    if (isNative(layout)) {
        memcpy(platform.pixels(), frame.pixels(), frame.byteSize());
    } else {
        scaled.clear(Color::hex(0x000000));
        scaled.blitScaled(frame.pixels(), frame.width(), frame.height(),
                          Rect((float)layout.dstX, (float)layout.dstY,
                               (float)layout.dstW, (float)layout.dstH));
        memcpy(platform.pixels(), scaled.pixels(), scaled.byteSize());
    }
    platform.present();
}

struct DiskInfo {
    std::string name;
    std::string path;
    uint64_t bytes = 0;
    std::string model;
};

std::vector<DiskInfo> detectDisks() {
    std::vector<DiskInfo> out;
    DIR* d = opendir("/sys/block");
    if (!d) return out;
    while (dirent* e = readdir(d)) {
        std::string name = e->d_name;
        if (name.rfind("vd", 0) != 0 && name.rfind("sd", 0) != 0) continue;
        if (name.size() >= 2 && name.back() >= '0' && name.back() <= '9' &&
            (name.rfind("vd", 0) == 0 || name.rfind("sd", 0) == 0)) {
            // still allow names like nvme? not scanned here
        }
        std::string base = "/sys/block/" + name;
        std::string szp = base + "/size";
        FILE* f = fopen(szp.c_str(), "r");
        if (!f) continue;
        unsigned long long sectors = 0;
        if (fscanf(f, "%llu", &sectors) != 1) sectors = 0;
        fclose(f);
        if (sectors == 0) continue;
        DiskInfo di;
        di.name = name;
        di.path = "/dev/" + name;
        di.bytes = (uint64_t)sectors * 512ULL;
        std::string mp = base + "/device/model";
        if (FILE* mf = fopen(mp.c_str(), "r")) {
            char buf[128] = {};
            if (fgets(buf, sizeof(buf), mf)) {
                di.model = buf;
                while (!di.model.empty() && (di.model.back() == '\n' || di.model.back() == ' '))
                    di.model.pop_back();
            }
            fclose(mf);
        }
        if (di.model.empty()) di.model = name.rfind("vd", 0) == 0 ? "VirtIO Block Device" : "SCSI Disk";
        out.push_back(di);
    }
    closedir(d);
    std::sort(out.begin(), out.end(), [](const DiskInfo& a, const DiskInfo& b) {
        return a.name < b.name;
    });
    return out;
}

bool runCmd(const std::string& cmd, std::string* err = nullptr, const char* what = nullptr) {
    int rc = std::system(cmd.c_str());
    bool ok = rc != -1 && WIFEXITED(rc) && WEXITSTATUS(rc) == 0;
    if (!ok && err && what) *err = std::string(what) + " failed";
    return ok;
}

bool readFileBytes(const std::string& path, std::vector<uint8_t>& out, size_t maxBytes = 0) {
    FILE* f = fopen(path.c_str(), "rb");
    if (!f) return false;
    out.clear();
    uint8_t buf[65536];
    for (;;) {
        size_t n = fread(buf, 1, sizeof(buf), f);
        if (n == 0) break;
        out.insert(out.end(), buf, buf + n);
        if (maxBytes && out.size() >= maxBytes) { out.resize(maxBytes); break; }
    }
    fclose(f);
    return !out.empty();
}

bool fileExists(const std::string& path, bool needReadable = true) {
    if (needReadable) return access(path.c_str(), R_OK) == 0;
    struct stat st {};
    return lstat(path.c_str(), &st) == 0;
}

uint64_t blockDeviceBytes(const std::string& path) {
    int fd = open(path.c_str(), O_RDONLY | O_CLOEXEC);
    if (fd < 0) return 0;
    uint64_t bytes = 0;
    if (ioctl(fd, BLKGETSIZE64, &bytes) != 0) bytes = 0;
    close(fd);
    return bytes;
}

std::string formatSize(uint64_t b) {
    char buf[48];
    if (b >= 1024ULL * 1024 * 1024) std::snprintf(buf, sizeof(buf), "%.1f GB", b / (1024.0 * 1024 * 1024));
    else if (b >= 1024ULL * 1024) std::snprintf(buf, sizeof(buf), "%.0f MB", b / (1024.0 * 1024));
    else if (b >= 1024) std::snprintf(buf, sizeof(buf), "%.0f KB", b / 1024.0);
    else std::snprintf(buf, sizeof(buf), "%llu B", (unsigned long long)b);
    return buf;
}

void lbaToChs(uint64_t lba, uint8_t out[3]) {
    const uint64_t heads = 255, sectors = 63;
    uint64_t cyl = lba / (heads * sectors);
    if (cyl > 1023) cyl = 1023;
    uint64_t head = (lba / sectors) % heads;
    uint64_t sec = lba % sectors + 1;
    out[0] = (uint8_t)head;
    out[1] = (uint8_t)(sec | ((cyl >> 2) & 0xC0));
    out[2] = (uint8_t)(cyl & 0xFF);
}

struct Installer {
    Theme th = Theme::holoDark();
    Fonts fonts;
    std::vector<DiskInfo> disks;
    int diskIdx = 0;
    enum State { Welcome, Confirm, Installing, Done, Error } state = Welcome;
    int activeId = 0;
    int64_t now = 0;

    std::vector<std::string> steps;
    int stepIndex = 0;
    int64_t stepAt = 0;
    int64_t doneAt = 0;
    std::string errorMsg;
    std::string installDevice;
    std::string installPartition;

    void log(const char* msg) { kmsg(msg); }

    void doSync() { sync(); }

    void rebootNow() {
        log("flowOS installer: rebooting");
        runCmd("/bin/sync");
        runCmd("/bin/busybox umount /mnt/target 2>/dev/null || true");
        runCmd("/bin/busybox umount /mnt/iso 2>/dev/null || true");
        sync();
        ::reboot(RB_AUTOBOOT);
        runCmd("/bin/busybox reboot -f");
        errorMsg = "Reboot failed. Power off and start the machine again.";
        state = Error;
    }

    void powerOffNow() {
        log("flowOS installer: powering off");
        runCmd("/bin/sync");
        runCmd("/bin/busybox umount /mnt/target 2>/dev/null || true");
        runCmd("/bin/busybox umount /mnt/iso 2>/dev/null || true");
        sync();
        ::reboot(RB_POWER_OFF);
        runCmd("/bin/busybox poweroff -f");
        errorMsg = "Power off failed. You can close the virtual machine.";
        state = Error;
    }

    void fail(const std::string& msg) {
        errorMsg = msg;
        state = Error;
        activeId = 0;
        log(("flowOS installer error: " + msg).c_str());
    }

    void startConfirm() {
        if (disks.empty()) return;
        installDevice = disks[diskIdx].path;
        installPartition = installDevice + "1";
        state = Confirm;
        activeId = 0;
    }

    void startInstall() {
        if (disks.empty()) return;
        const DiskInfo& di = disks[diskIdx];
        installDevice = di.path;
        installPartition = di.path + "1";
        steps = {
            "Mounting installation media (ISO 9660)",
            "Creating MBR partition table on " + installDevice,
            "Installing GRUB BIOS bootloader (MBR + core.img)",
            "Formatting " + installPartition + " (flowOS filesystem)",
            "Mounting " + installPartition + " at /mnt/target",
            "Copying kernel, initramfs and GRUB configuration",
            "Syncing and unmounting target",
        };
        stepIndex = 0;
        stepAt = now + 300;
        state = Installing;
        activeId = 0;
    }

    std::string disk1Node(const std::string& dev) {
        // /dev/vda -> /dev/vda1
        return dev + "1";
    }

    bool ensurePartitionNode(const std::string& dev, const std::string& part, std::string& err) {
        for (int i = 0; i < 30; i++) {
            if (access(part.c_str(), F_OK) == 0) return true;
            std::string base = dev.substr(5);  // strip /dev/
            std::string sys = "/sys/class/block/" + base + "1/dev";
            FILE* f = fopen(sys.c_str(), "r");
            if (f) {
                unsigned maj = 0, min = 0;
                if (fscanf(f, "%u:%u", &maj, &min) == 2) {
                    fclose(f);
                    unlink(part.c_str());
                    if (mknod(part.c_str(), S_IFBLK | 0600, makedev(maj, min)) == 0) return true;
                    // fall back to busybox mknod
                    char cmd[160];
                    snprintf(cmd, sizeof(cmd), "/bin/busybox mknod %s b %u %u", part.c_str(), maj, min);
                    if (runCmd(cmd) && access(part.c_str(), F_OK) == 0) return true;
                } else {
                    fclose(f);
                }
            }
            usleep(50000);
        }
        err = "Partition device " + part + " did not appear";
        return false;
    }

    bool stepPartition(std::string& err) {
        uint64_t bytes = blockDeviceBytes(installDevice);
        if (bytes < 16ULL * 1024 * 1024) {
            err = "Target disk is too small (" + formatSize(bytes) + "); need at least 16 MB";
            return false;
        }
        uint64_t sectors = bytes / 512;
        const uint64_t startLba = 2048;
        if (sectors <= startLba + 2048) { err = "Target disk is too small"; return false; }
        uint64_t partSectors = sectors - startLba;
        uint8_t mbr[512] = {};
        uint8_t chsStart[3], chsEnd[3];
        lbaToChs(startLba, chsStart);
        lbaToChs(sectors - 1, chsEnd);
        uint8_t* e = mbr + 446;
        e[0] = 0x80;                    // bootable
        e[1] = chsStart[0]; e[2] = chsStart[1]; e[3] = chsStart[2];
        e[4] = 0x83;                    // Linux
        e[5] = chsEnd[0]; e[6] = chsEnd[1]; e[7] = chsEnd[2];
        e[8] = (uint8_t)(startLba & 0xff);
        e[9] = (uint8_t)((startLba >> 8) & 0xff);
        e[10] = (uint8_t)((startLba >> 16) & 0xff);
        e[11] = (uint8_t)((startLba >> 24) & 0xff);
        e[12] = (uint8_t)(partSectors & 0xff);
        e[13] = (uint8_t)((partSectors >> 8) & 0xff);
        e[14] = (uint8_t)((partSectors >> 16) & 0xff);
        e[15] = (uint8_t)((partSectors >> 24) & 0xff);
        mbr[510] = 0x55; mbr[511] = 0xaa;
        int fd = open(installDevice.c_str(), O_RDWR | O_CLOEXEC);
        if (fd < 0) { err = "Cannot open " + installDevice; return false; }
        ssize_t w = pwrite(fd, mbr, sizeof(mbr), 0);
        fsync(fd);
        close(fd);
        if (w != (ssize_t)sizeof(mbr)) { err = "Could not write MBR to " + installDevice; return false; }
        return true;
    }

    bool stepGrub(std::string& err) {
        std::vector<uint8_t> bootImg, coreImg;
        if (!readFileBytes("/mnt/iso/boot/grub/boot.img", bootImg, 512) || bootImg.size() < 446) {
            err = "Missing /boot/grub/boot.img on installation media"; return false;
        }
        if (!readFileBytes("/mnt/iso/boot/grub/disk-core.img", coreImg) || coreImg.empty()) {
            err = "Missing /boot/grub/disk-core.img on installation media"; return false;
        }
        if (coreImg.size() > (size_t)((2048 - 1) * 512)) {
            err = "GRUB core image is too large for the MBR gap"; return false;
        }
        int fd = open(installDevice.c_str(), O_RDWR | O_CLOEXEC);
        if (fd < 0) { err = "Cannot open " + installDevice; return false; }
        uint8_t mbr[512] = {};
        if (pread(fd, mbr, sizeof(mbr), 0) != (ssize_t)sizeof(mbr)) {
            close(fd); err = "Cannot read MBR"; return false;
        }
        memcpy(mbr, bootImg.data(), 446);  // preserve partition table + 55aa
        bool ok = pwrite(fd, mbr, sizeof(mbr), 0) == (ssize_t)sizeof(mbr) &&
                  pwrite(fd, coreImg.data(), coreImg.size(), 512) == (ssize_t)coreImg.size();
        fsync(fd);
        int rr = ioctl(fd, BLKRRPART, 0);
        (void)rr;
        close(fd);
        if (!ok) { err = "Could not write GRUB boot images"; return false; }
        return ensurePartitionNode(installDevice, installPartition, err);
    }

    bool stepFormat(std::string& err) {
        std::string cmd = "/bin/mke2fs -F -L flowOS " + installPartition;
        if (!runCmd(cmd, &err, "mke2fs")) return false;
        return true;
    }

    bool stepMount(std::string& err) {
        mkdir("/mnt/target", 0755);
        runCmd("/bin/busybox umount /mnt/target 2>/dev/null || true");
        std::string cmd = "/bin/mount -t ext4 -o rw,noatime " + installPartition + " /mnt/target";
        if (!runCmd(cmd, &err, "Mounting target filesystem")) {
            // ext4 driver may not accept ext2 magic on some kernels; try auto.
            cmd = "/bin/mount -t auto -o rw,noatime " + installPartition + " /mnt/target";
            if (!runCmd(cmd, &err, "Mounting target filesystem")) return false;
        }
        if (access("/mnt/target", W_OK) != 0) { err = "Mounted target is not writable"; return false; }
        return true;
    }

    bool stepCopy(std::string& err) {
        const char* cmds[] = {
            "/bin/mkdir -p /mnt/target/boot/grub /mnt/target/system /mnt/target/apps /mnt/target/media/screenshots /mnt/target/contacts /mnt/target/messages /mnt/target/calllog",
            "/bin/cp /mnt/iso/boot/flowos-kernel-x86_64 /mnt/target/boot/flowos-kernel-x86_64",
            "/bin/cp /mnt/iso/boot/initramfs.img.gz /mnt/target/boot/initramfs.img.gz",
            "/bin/cp /mnt/iso/boot/grub/grub-install.cfg /mnt/target/boot/grub/grub.cfg",
        };
        for (const char* c : cmds) {
            if (!runCmd(c, &err, "Copying flowOS files")) return false;
        }
        if (!fileExists("/mnt/target/boot/flowos-kernel-x86_64") ||
            !fileExists("/mnt/target/boot/initramfs.img.gz") ||
            !fileExists("/mnt/target/boot/grub/grub.cfg")) {
            err = "Installed boot files are missing after copy";
            return false;
        }
        return true;
    }

    bool stepFinish(std::string& err) {
        runCmd("/bin/sync");
        if (!runCmd("/bin/umount /mnt/target", &err, "Unmounting /mnt/target")) return false;
        runCmd("/bin/umount /mnt/iso 2>/dev/null || true");
        runCmd("/bin/sync");
        return true;
    }

    bool stepMountIso(std::string& err) {
        mkdir("/mnt/iso", 0755);
        runCmd("/bin/busybox umount /mnt/iso 2>/dev/null || true");
        const char* devs[] = {"/dev/sr0", "/dev/sr1", "/dev/cdrom"};
        for (const char* dev : devs) {
            struct stat st {};
            if (stat(dev, &st) != 0 || !S_ISBLK(st.st_mode)) continue;
            std::string cmd = std::string("/bin/mount -t iso9660 -o ro ") + dev + " /mnt/iso";
            if (!runCmd(cmd)) continue;
            if (fileExists("/mnt/iso/boot/flowos-kernel-x86_64") &&
                fileExists("/mnt/iso/boot/initramfs.img.gz") &&
                fileExists("/mnt/iso/boot/grub/disk-core.img") &&
                fileExists("/mnt/iso/boot/grub/boot.img") &&
                fileExists("/mnt/iso/boot/grub/grub-install.cfg")) {
                return true;
            }
            runCmd("/bin/umount /mnt/iso 2>/dev/null || true");
        }
        err = "Could not mount the flowOS installation media (/dev/sr0)";
        return false;
    }

    bool runStep(int idx, std::string& err) {
        switch (idx) {
            case 0: return stepMountIso(err);
            case 1: return stepPartition(err);
            case 2: return stepGrub(err);
            case 3: return stepFormat(err);
            case 4: return stepMount(err);
            case 5: return stepCopy(err);
            case 6: return stepFinish(err);
            default: return true;
        }
    }

    void tickInstall() {
        if (state != Installing) return;
        if (now < stepAt) return;
        if (stepIndex >= (int)steps.size()) {
            state = Done;
            doneAt = now;
            activeId = 0;
            log("flowOS installer: installation complete");
            return;
        }
        std::string err;
        if (!runStep(stepIndex, err)) {
            fail(err.empty() ? "Installation step failed" : err);
            return;
        }
        stepIndex++;
        stepAt = now + 550;
        if (stepIndex >= (int)steps.size()) {
            state = Done;
            doneAt = now + 250;
            activeId = 0;
            log("flowOS installer: installation complete");
        }
    }

    // ---------- Drawing helpers ----------
    void drawWrapped(Canvas& c, Font* f, const std::string& text, float x, float y, float maxW,
                     Color col, float lineH) {
        std::string line, out;
        std::vector<std::string> lines;
        size_t i = 0;
        while (i < text.size()) {
            size_t sp = text.find(' ', i);
            std::string word = text.substr(i, sp == std::string::npos ? std::string::npos : sp - i);
            std::string trial = line.empty() ? word : line + " " + word;
            if (!line.empty() && f->measure(trial) > maxW) {
                lines.push_back(line); line = word;
            } else line = trial;
            if (sp == std::string::npos) break;
            i = sp + 1;
        }
        if (!line.empty()) lines.push_back(line);
        float yy = y;
        for (auto& ln : lines) {
            f->draw(c, ln, x, yy + f->ascent(), col);
            yy += lineH;
        }
    }

    float wrappedHeight(Font* f, const std::string& text, float maxW, float lineH) {
        std::string line;
        int lines = 0;
        size_t i = 0;
        while (i < text.size()) {
            size_t sp = text.find(' ', i);
            std::string word = text.substr(i, sp == std::string::npos ? std::string::npos : sp - i);
            std::string trial = line.empty() ? word : line + " " + word;
            if (!line.empty() && f->measure(trial) > maxW) { lines++; line = word; }
            else line = trial;
            if (sp == std::string::npos) break;
            i = sp + 1;
        }
        if (!line.empty()) lines++;
        return std::max(1, lines) * lineH;
    }

    enum BtnKind { NormalBtn, PrimaryBtn, DangerBtn };
    bool drawButton(Canvas& c, int id, const Rect& r, const std::string& label, BtnKind kind,
                    const flowos::PlatformInput& in) {
        bool hover = r.contains(in.x, in.y);
        bool isDown = in.down && activeId == id && hover;
        if (in.pressed && hover && activeId == 0) activeId = id;
        Color top = th.buttonTop, bot = th.buttonBottom, border = th.buttonBorder;
        Color text = th.buttonText;
        if (kind == PrimaryBtn) {
            top = Color::hex(0x33b5e5); bot = Color::hex(0x0099cc);
            border = Color::hex(0x6bd0f0); text = Color::hex(0xf3f3f3);
        } else if (kind == DangerBtn) {
            top = Color::hex(0xc0392b); bot = Color::hex(0x8e1b10);
            border = Color::hex(0xd9534f); text = Color::hex(0xf3f3f3);
        }
        if (isDown) {
            top = Color::lerp(top, Color(255, 255, 255), 0.18f);
            bot = Color::lerp(bot, th.accent, 0.25f);
            border = th.accent;
        } else if (hover) {
            top = Color::lerp(top, Color(255, 255, 255), 0.07f);
            bot = Color::lerp(bot, Color(255, 255, 255), 0.04f);
        }
        c.fillRoundRect(r, 4, border);
        c.fillRoundRect(r.inset(1), 3, bot);
        Rect inner(r.x + 1, r.y + 1, r.w - 2, r.h - 3);
        c.gradientV(inner, top, bot);
        fonts.medium(29)->drawCenter(c, label, r, text);
        if (in.released) {
            bool clicked = activeId == id && hover;
            if (activeId == id) activeId = 0;
            if (clicked) return true;
        }
        if (in.pressed && !hover && activeId == id) activeId = 0;
        return false;
    }

    void drawTopBar(Canvas& c, const std::string& title, const std::string& rightText) {
        c.fillRect(Rect(0, 0, 720, 96), th.actionBar);
        c.fillRect(Rect(0, 0, 720, 2), Color::hex(0x2d2d2d));
        fonts.medium(36)->drawLeftCenter(c, title, 32, Rect(0, 0, 480, 96), th.actionBarText);
        if (!rightText.empty())
            fonts.regular(23)->drawRightCenter(c, rightText, 690, Rect(0, 0, 720, 96),
                                               th.actionBarTextSecondary);
        c.fillRect(Rect(0, 96, 720, 3), th.accent);
    }

    void drawWelcome(Canvas& c, const flowos::PlatformInput& in) {
        drawTopBar(c, "flowOS Installer", "Android-x86 style · v1.0");
        fonts.light(50)->draw(c, "Install flowOS to hard disk", 48, 200, th.textPrimary);
        std::string intro =
            "This installer writes the flowOS kernel, initramfs and GRUB BIOS bootloader to a hard disk, "
            "then creates a persistent flowOS data filesystem on the same bootable partition.";
        drawWrapped(c, fonts.regular(27), intro, 48, 236, 624, th.textSecondary, 38);

        // Target disk card (tap to cycle when multiple disks exist).
        Rect card(40, 400, 640, 132);
        c.fillRoundRect(card, 6, th.dialogBackground);
        c.strokeRoundRect(card, 6, th.dialogBorder, 1);
        drawIcon(c, Icon::Storage, Rect(66, 430, 64, 64), th.accent, 2.8f);
        if (disks.empty()) {
            fonts.medium(32)->draw(c, "No hard disk detected", 152, 455, Color::hex(0xffbb33));
            fonts.regular(23)->draw(c, "Attach a virtio/SCSI disk and reboot the installer.", 152, 492,
                                    th.textSecondary);
        } else {
            const DiskInfo& d = disks[diskIdx];
            fonts.medium(33)->draw(c, d.path + "  ·  " + formatSize(d.bytes), 152, 450,
                                   th.textPrimary);
            std::string sub = d.model;
            if (disks.size() > 1) sub += "  ·  disk " + std::to_string(diskIdx + 1) + " of " +
                                          std::to_string(disks.size()) + " (tap to change)";
            fonts.regular(23)->draw(c, sub, 152, 490, th.textSecondary);
        }
        if (in.released && activeId == 900 && card.contains(in.x, in.y) && disks.size() > 1) {
            diskIdx = (diskIdx + 1) % (int)disks.size();
        }
        if ((in.pressed || in.released) && card.contains(in.x, in.y)) {
            if (in.pressed) activeId = 900;
            if (in.released && activeId == 900) activeId = 0;
        }

        struct Row { const char* num; const char* title; const char* sub; int id; bool enabled; };
        Row rows[] = {
            {"1", "Install flowOS to hard disk",
             "Erase disk, install GRUB + kernel + persistent flowOS data", 1, !disks.empty()},
            {"2", "Reboot", "Restart the virtual machine", 2, true},
            {"3", "Power off", "Shut down the virtual machine", 3, true},
        };
        float y = 590;
        for (const auto& row : rows) {
            Rect r(32, y, 656, 112);
            bool hover = r.contains(in.x, in.y);
            bool down = in.down && hover && activeId == row.id;
            if (hover && row.enabled) c.fillRect(r, th.rowPressed.withAlpha(90));
            if (down) c.fillRect(r, th.rowPressed);
            c.fillCircle(68, y + 56, 24, row.enabled ? th.accent : th.textDisabled);
            fonts.bold(29)->drawCenter(c, row.num, Rect(44, y + 56 - 22, 48, 44),
                                       row.enabled ? Color::hex(0x000000) : th.textSecondary);
            Font* tf = fonts.medium(33);
            Font* sf = fonts.regular(23);
            tf->drawLeftCenter(c, tf->ellipsize(row.title, 560), 112, Rect(0, y, 560, 58),
                               row.enabled ? th.textPrimary : th.textDisabled);
            sf->drawLeftCenter(c, sf->ellipsize(row.sub, 560), 112, Rect(0, y + 44, 560, 48),
                               row.enabled ? th.textSecondary : th.textDisabled);
            c.fillRect(Rect(32, y + 110, 656, 1), th.divider);
            bool clicked = false;
            if (in.pressed && hover && row.enabled && activeId == 0) activeId = row.id;
            if (in.released && activeId == row.id) {
                clicked = hover && row.enabled;
                activeId = 0;
            }
            if (clicked) {
                if (row.id == 1) startConfirm();
                else if (row.id == 2) rebootNow();
                else if (row.id == 3) powerOffNow();
                return;
            }
            y += 116;
        }
        if (in.text == '1' || in.text == '\n') { if (!disks.empty()) { startConfirm(); return; } }
        else if (in.text == '2') { rebootNow(); return; }
        else if (in.text == '3') { powerOffNow(); return; }
        else if (in.backKey) { powerOffNow(); return; }

        drawWrapped(c, fonts.regular(22),
                    "Note: installation rewrites the entire selected disk. Existing data on it is lost. "
                    "Create a data disk backup first if you need it.",
                    48, 1000, 624, Color::hex(0xffbb33), 30);
        fonts.regular(22)->drawLeftCenter(c, "flowOS 1.0 · Holo Dark installer", 40,
                                          Rect(0, 1180, 640, 40), th.textSecondary);
    }

    void drawConfirm(Canvas& c, const flowos::PlatformInput& in) {
        drawTopBar(c, "Confirm installation", disks.empty() ? "" : disks[diskIdx].path);
        fonts.light(44)->draw(c, "Install flowOS to " + installPartition, 48, 190, th.textPrimary);
        Rect warn(40, 230, 640, 92);
        c.fillRoundRect(warn, 6, Color::hex(0x3a2a12));
        c.strokeRoundRect(warn, 6, Color::hex(0x7a5a1a), 1);
        drawIcon(c, Icon::Warning, Rect(64, 254, 44, 44), Color::hex(0xffbb33), 2.6f);
        fonts.medium(31)->drawLeftCenter(c, "All data on " + installDevice + " will be erased.",
                                         124, warn, Color::hex(0xffbb33));

        Rect plan(40, 350, 640, 650);
        c.fillRoundRect(plan, 6, th.dialogBackground);
        c.strokeRoundRect(plan, 6, th.dialogBorder, 1);
        fonts.medium(30)->draw(c, "Installation plan", 68, 398, th.accent);
        std::vector<std::string> items = {
            "Create an MBR partition table with one bootable Linux partition (" + installPartition + ").",
            "Install GRUB 2 BIOS boot images: boot.img in the MBR and embedded core.img in the MBR gap.",
            "Format " + installPartition + " with BusyBox mke2fs (ext2 format mounted by the ext4 driver), label flowOS.",
            "Copy /boot/flowos-kernel-x86_64, /boot/initramfs.img.gz and write /boot/grub/grub.cfg.",
            "Seed persistent flowOS data layout: /system /apps /media /contacts /messages /calllog.",
            "Default boot menu entry: flowOS 1.0 (Holo) from the installed disk.",
        };
        float y = 430;
        for (const auto& it : items) {
            c.fillCircle(78, y + 18, 5, th.accent);
            float h = wrappedHeight(fonts.regular(25), it, 560, 34);
            drawWrapped(c, fonts.regular(25), it, 96, y, 560, th.textSecondary, 34);
            y += h + 16;
        }
        bool cancel = drawButton(c, 10, Rect(40, 1136, 280, 84), "Cancel", NormalBtn, in);
        bool install = drawButton(c, 11, Rect(400, 1136, 280, 84), "Install", PrimaryBtn, in);
        if (in.pressed && !Rect(40, 1136, 280, 84).contains(in.x, in.y) &&
            !Rect(400, 1136, 280, 84).contains(in.x, in.y)) activeId = 0;
        if (cancel || in.backKey) { state = Welcome; activeId = 0; return; }
        if (install || in.text == '\n') { startInstall(); return; }
    }

    void drawInstalling(Canvas& c, const flowos::PlatformInput& in) {
        (void)in;
        drawTopBar(c, "Installing flowOS", installDevice);
        fonts.light(44)->draw(c, "Installing to " + installPartition, 48, 190, th.textPrimary);
        fonts.regular(25)->draw(c, "Do not remove the installation media.", 48, 232, th.textSecondary);

        float frac = (float)stepIndex / std::max<size_t>(1, steps.size());
        Rect track(48, 286, 624, 20);
        c.fillRoundRect(track, 3, Color::hex(0x3c3c3c));
        if (frac > 0.01f)
            c.fillRoundRect(Rect(track.x, track.y, std::max(8.f, track.w * frac), track.h), 3,
                            th.accent);
        char pct[16];
        std::snprintf(pct, sizeof(pct), "%d%%", (int)std::lround(frac * 100.f));
        fonts.medium(28)->drawRightCenter(c, pct, 672, Rect(0, 316, 720, 44), th.textPrimary);
        std::string current = stepIndex < (int)steps.size() ? steps[stepIndex] : "Finishing...";
        fonts.medium(30)->draw(c, current, 48, 366, th.accent);
        float y = 410;
        for (size_t i = 0; i < steps.size(); i++) {
            bool doneStep = (int)i < stepIndex;
            bool active = (int)i == stepIndex;
            Color col = doneStep ? th.textPrimary : (active ? th.accent : th.textDisabled);
            if (doneStep) {
                c.fillCircle(64, y + 24, 14, th.accent);
                drawIcon(c, Icon::Check, Rect(54, y + 14, 20, 20), Color::hex(0x000000), 2.6f);
            } else if (active) {
                float rot = (float)(now % 1200) / 1200.f * 6.2831853f;
                for (int k = 0; k < 8; k++) {
                    float a = rot + k * 0.785398f;
                    float alpha = 0.25f + 0.75f * (k / 8.f);
                    c.line(64 + std::cos(a) * 9, y + 24 + std::sin(a) * 9,
                           64 + std::cos(a) * 17, y + 24 + std::sin(a) * 17,
                           th.accent.withAlpha((uint8_t)(alpha * 255)), 3.f);
                }
            } else {
                c.strokeCircle(64, y + 24, 13, th.textDisabled, 2.f);
            }
            fonts.regular(26)->drawLeftCenter(c, steps[i], 96, Rect(0, y, 600, 48), col);
            y += 70;
        }
        fonts.regular(22)->drawLeftCenter(c, "Installing GRUB, the kernel/initramfs and data layout...",
                                          48, Rect(0, 1000, 660, 40), th.textSecondary);
    }

    void drawDone(Canvas& c, const flowos::PlatformInput& in) {
        drawTopBar(c, "Installation complete", installDevice);
        c.fillCircle(360, 250, 68, th.accent);
        drawIcon(c, Icon::Check, Rect(320, 210, 80, 80), Color::hex(0x000000), 5.f);
        fonts.light(48)->drawCenter(c, "Installation complete", Rect(0, 348, 720, 64),
                                    th.textPrimary);
        fonts.regular(29)->drawCenter(c, "flowOS 1.0 was installed to " + installPartition + ".",
                                      Rect(0, 424, 720, 44), th.textPrimary);
        drawWrapped(c, fonts.regular(25),
                    "Remove the ISO / installation media, then reboot to start flowOS from the hard disk.",
                    110, 484, 500, th.textSecondary, 34);
        Rect info(56, 596, 608, 240);
        c.fillRoundRect(info, 6, th.dialogBackground);
        c.strokeRoundRect(info, 6, th.dialogBorder, 1);
        struct KV { const char* k; const char* v; };
        KV kvs[] = {
            {"Bootloader", "GRUB 2 (BIOS) - MBR + embedded core.img"},
            {"System", "/boot/flowos-kernel-x86_64 + initramfs.img.gz"},
            {"Data", "/dev/vda1 - flowOS filesystem (ext2/ext4-compatible)"},
            {"Boot menu", "flowOS 1.0 (Holo)"},
        };
        float y = 624;
        for (auto& kv : kvs) {
            fonts.regular(23)->draw(c, kv.k, 82, y + 20, th.textSecondary);
            fonts.regular(23)->draw(c, kv.v, 232, y + 20, th.textPrimary);
            y += 50;
        }
        bool power = drawButton(c, 20, Rect(40, 1136, 280, 84), "Power off", NormalBtn, in);
        bool reboot = drawButton(c, 21, Rect(400, 1136, 280, 84), "Reboot", PrimaryBtn, in);
        if (in.pressed && !Rect(40, 1136, 280, 84).contains(in.x, in.y) &&
            !Rect(400, 1136, 280, 84).contains(in.x, in.y)) activeId = 0;
        if (power) { powerOffNow(); return; }
        if (reboot || in.text == '\n' || in.text == 'r') { rebootNow(); return; }
        if (in.text == 'p') { powerOffNow(); return; }
    }

    void drawError(Canvas& c, const flowos::PlatformInput& in) {
        drawTopBar(c, "Installation failed", installDevice);
        drawIcon(c, Icon::Warning, Rect(320, 190, 80, 80), Color::hex(0xffbb33), 4.f);
        fonts.light(46)->drawCenter(c, "Installation failed", Rect(0, 300, 720, 60),
                                    Color::hex(0xffbb33));
        drawWrapped(c, fonts.regular(28), errorMsg, 72, 390, 576, th.textPrimary, 38);
        drawWrapped(c, fonts.regular(24),
                    "The target disk may be partially modified. Check the disk and try again.",
                    72, 560, 576, th.textSecondary, 34);
        bool back = drawButton(c, 30, Rect(40, 1136, 280, 84), "Back", NormalBtn, in);
        bool reboot = drawButton(c, 31, Rect(400, 1136, 280, 84), "Reboot", PrimaryBtn, in);
        if (reboot) { rebootNow(); return; }
        if (back || in.backKey || in.text == '\n') { state = Welcome; activeId = 0; }
    }

    void draw(Canvas& c, const flowos::PlatformInput& in) {
        c.clear(th.window);
        switch (state) {
            case Welcome: drawWelcome(c, in); break;
            case Confirm: drawConfirm(c, in); break;
            case Installing: drawInstalling(c, in); break;
            case Done: drawDone(c, in); break;
            case Error: drawError(c, in); break;
        }
    }
};

}  // namespace

int main() {
    signal(SIGTERM, onSignal);
    signal(SIGINT, onSignal);
    signal(SIGHUP, onSignal);
    std::string err;
    flowos::FbPlatform platform;
    if (!platform.init(&err)) {
        fprintf(stderr, "flowOS installer fatal: %s\n", err.c_str());
        return 1;
    }
    const int physW = platform.width(), physH = platform.height();
    const DisplayLayout layout = fitDisplay(physW, physH);
    Canvas canvas(kLogicalWidth, kLogicalHeight);
    Canvas scaled;
    if (!isNative(layout)) scaled.resize(physW, physH);
    canvas.clear(Color::hex(0x000000));
    presentFrame(canvas, scaled, platform, layout);
    kmsg("flowOS installer: starting (Android-x86 style hard-disk installer)");

    Installer inst;
    std::string assets = assetRoot();
    if (!inst.fonts.loadAll(assets + "/fonts")) {
        fprintf(stderr, "flowOS installer fatal: %s\n", inst.fonts.error().c_str());
        return 1;
    }
    flowos::VirtualTouch virtualTouch;
    if (virtualTouch.init("/dev/ttyS1")) kmsg("flowOS installer: virtual touch ready");

    auto detect = [&] {
        inst.disks = detectDisks();
        if (inst.diskIdx >= (int)inst.disks.size()) inst.diskIdx = 0;
    };
    detect();
    {
        char msg[160];
        snprintf(msg, sizeof(msg), "flowOS installer: detected %zu hard disk(s)%s%s",
                 inst.disks.size(), inst.disks.empty() ? "" : " first=",
                 inst.disks.empty() ? "" : inst.disks[0].path.c_str());
        kmsg(msg);
    }

    bool cursorVisible = false;
    int cursorX = 0, cursorY = 0;
    bool cursorDown = false;
    int64_t lastFrame = 0;
    while (!gStop) {
        flowos::PlatformInput input;
        platform.poll(input);
        mapPointer(layout, input);
        const bool mouseMoved = input.mouseMotion;
        const int mouseX = input.x, mouseY = input.y;
        const bool mouseDown = input.down;
        int64_t now = steadyMs();
        virtualTouch.apply(now, input);
        inst.now = now;
        inst.tickInstall();
        inst.draw(canvas, input);
        if (mouseMoved) {
            cursorVisible = true;
            cursorX = mouseX; cursorY = mouseY; cursorDown = mouseDown;
        }
        if (cursorVisible) drawMouseCursor(canvas, cursorX, cursorY, cursorDown);
        presentFrame(canvas, scaled, platform, layout);
        int64_t spent = steadyMs() - lastFrame;
        lastFrame = steadyMs();
        int sleepMs = spent < 16 ? (int)(16 - spent) : 1;
        std::this_thread::sleep_for(std::chrono::milliseconds(sleepMs));
    }
    platform.shutdown();
    return 0;
}
