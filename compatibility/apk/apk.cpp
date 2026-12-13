#include "apk.h"

#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <fstream>
#include <map>
#include <sstream>
#include <vector>

#include "miniz.h"

namespace flowos::apk {
namespace {

uint16_t rd16(const uint8_t* p) { return (uint16_t)(p[0] | (p[1] << 8)); }
uint32_t rd32(const uint8_t* p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}
int64_t fileSize(const std::string& path) {
    struct stat st {};
    return stat(path.c_str(), &st) == 0 ? st.st_size : 0;
}
bool readWhole(const std::string& path, std::vector<uint8_t>& out) {
    std::ifstream f(path, std::ios::binary);
    if (!f) return false;
    f.seekg(0, std::ios::end);
    std::streamoff n = f.tellg();
    f.seekg(0, std::ios::beg);
    if (n <= 0 || n > 128 * 1024 * 1024) return false;
    out.resize((size_t)n);
    f.read((char*)out.data(), n);
    return !!f;
}
uint32_t adler32(const uint8_t* data, size_t len) {
    uint32_t a = 1, b = 0;
    for (size_t i = 0; i < len; i++) {
        a = (a + data[i]) % 65521;
        b = (b + a) % 65521;
    }
    return (b << 16) | a;
}

class StringPool {
public:
    bool parse(const uint8_t* chunk, size_t size) {
        if (size < 28) return false;
        uint32_t count = rd32(chunk + 8);
        uint32_t flags = rd32(chunk + 16);
        uint32_t stringsStart = rd32(chunk + 20);
        if (count > 200000 || 28 + count * 4 > size) return false;
        bool utf8 = (flags & 0x100) != 0;
        for (uint32_t i = 0; i < count; i++) {
            uint32_t off = rd32(chunk + 28 + i * 4);
            size_t pos = (size_t)stringsStart + off;
            if (pos >= size) { strings_.push_back(""); continue; }
            std::string s;
            if (utf8) {
                auto readLen = [&](size_t& p) -> uint32_t {
                    if (p >= size) return 0;
                    uint32_t v = chunk[p++];
                    if (v & 0x80) {
                        if (p >= size) return 0;
                        v = ((v & 0x7f) << 8) | chunk[p++];
                    }
                    return v;
                };
                size_t p = pos;
                readLen(p);              // character count
                uint32_t byteLen = readLen(p);
                if (p + byteLen > size) continue;
                s.assign((const char*)chunk + p, byteLen);
            } else {
                if (pos + 2 > size) continue;
                uint32_t len = rd16(chunk + pos);
                size_t p = pos + 2;
                if (len & 0x8000) {
                    if (p + 2 > size) continue;
                    len = ((len & 0x7fff) << 16) | rd16(chunk + p);
                    p += 2;
                }
                for (uint32_t k = 0; k < len && p + 2 <= size; k++, p += 2) {
                    uint16_t c = rd16(chunk + p);
                    s += c < 128 ? (char)c : '?';
                }
            }
            strings_.push_back(s);
        }
        return true;
    }
    const std::string& at(uint32_t i) const {
        static const std::string empty;
        return i < strings_.size() ? strings_[i] : empty;
    }
    size_t size() const { return strings_.size(); }
private:
    std::vector<std::string> strings_;
};

struct Attr {
    std::string name;
    std::string value;
    uint32_t id = 0;
    uint32_t type = 0;
    uint32_t data = 0;
};

struct Manifest {
    std::string package;
    std::string label;
    std::string versionName;
    std::string launchActivity;
    std::vector<std::string> permissions;
    int versionCode = 0;
    int minSdk = 0;
    int targetSdk = 0;
    bool hasManifest = false;
};

bool parseManifest(const std::vector<uint8_t>& xml, Manifest& m, std::string& error) {
    if (xml.size() < 16 || rd16(xml.data()) != 0x0003) {
        error = "AndroidManifest.xml is not Android binary XML";
        return false;
    }
    StringPool pool;
    bool poolOk = false;
    std::vector<uint32_t> resourceMap;
    for (size_t off = 8; off + 8 <= xml.size();) {
        uint16_t type = rd16(&xml[off]);
        uint32_t headerSize = rd16(&xml[off + 2]);
        uint32_t chunkSize = rd32(&xml[off + 4]);
        if (chunkSize < 8 || off + chunkSize > xml.size()) break;
        if (type == 0x0001) {
            poolOk = pool.parse(&xml[off], chunkSize);
        } else if (type == 0x0180) {
            uint32_t count = (chunkSize - headerSize) / 4;
            const uint8_t* p = &xml[off + headerSize];
            for (uint32_t i = 0; i < count && off + headerSize + i * 4 + 4 <= xml.size(); i++)
                resourceMap.push_back(rd32(p + i * 4));
        }
        off += chunkSize;
    }
    if (!poolOk) { error = "Could not parse AXML string pool"; return false; }

    std::string activity;
    bool inActivity = false, main = false, launcher = false;
    bool inManifest = false;
    auto attrMap = [&](const uint8_t* base, uint32_t count, uint32_t attrSize, uint32_t start) {
        std::map<std::string, Attr> out;
        for (uint32_t i = 0; i < count; i++) {
            const uint8_t* a = base + start + i * attrSize;
            if (a + 20 > base + xml.size()) break;
            Attr at;
            uint32_t nsIdx = rd32(a);
            uint32_t nameIdx = rd32(a + 4);
            uint32_t rawIdx = rd32(a + 8);
            at.type = a[15];
            at.data = rd32(a + 16);
            (void)nsIdx;
            at.name = pool.at(nameIdx);
            if (at.name.empty() && nameIdx < resourceMap.size())
                at.id = resourceMap[nameIdx];
            if (rawIdx != 0xffffffff) at.value = pool.at(rawIdx);
            else if (at.type == 0x03) at.value = pool.at(at.data);
            else if (at.type == 0x10) at.value = std::to_string((int32_t)at.data);
            out[at.name] = at;
        }
        return out;
    };

    for (size_t off = 8; off + 8 <= xml.size();) {
        uint16_t type = rd16(&xml[off]);
        uint32_t headerSize = rd16(&xml[off + 2]);
        uint32_t chunkSize = rd32(&xml[off + 4]);
        if (chunkSize < 8 || off + chunkSize > xml.size()) break;
        if (type == 0x0102) {  // START_ELEMENT
            if (chunkSize < 36) { off += chunkSize; continue; }
            uint32_t nameIdx = rd32(&xml[off + 20]);
            uint32_t attrStart = rd16(&xml[off + 24]);
            uint32_t attrSize = rd16(&xml[off + 26]);
            uint32_t attrCount = rd16(&xml[off + 28]);
            std::string name = pool.at(nameIdx);
            auto attrs = attrMap(&xml[off], attrCount, attrSize ? attrSize : 20, 16 + attrStart);
            auto get = [&](const char* key) -> std::string {
                auto it = attrs.find(key);
                return it == attrs.end() ? "" : it->second.value;
            };
            if (name == "manifest") {
                inManifest = true;
                m.package = get("package");
                std::string vc = get("versionCode");
                std::string vn = get("versionName");
                if (!vc.empty()) try { m.versionCode = std::stoi(vc); } catch (...) {}
                m.versionName = vn;
            } else if (name == "uses-sdk") {
                std::string a = get("minSdkVersion"), b = get("targetSdkVersion");
                if (!a.empty()) try { m.minSdk = std::stoi(a); } catch (...) {}
                if (!b.empty()) try { m.targetSdk = std::stoi(b); } catch (...) {}
            } else if (name == "uses-permission") {
                std::string p = get("name");
                if (!p.empty()) m.permissions.push_back(p);
            } else if (name == "activity" || name == "activity-alias") {
                activity = get("name");
                inActivity = true;
                main = launcher = false;
            } else if (name == "action") {
                std::string a = get("name");
                if (a.size() >= 5 && a.substr(a.size() - 5) == ".MAIN") main = true;
                if (a == "android.intent.action.MAIN") main = true;
            } else if (name == "category") {
                std::string c = get("name");
                if (c.size() >= 9 && c.substr(c.size() - 9) == ".LAUNCHER") launcher = true;
                if (c == "android.intent.category.LAUNCHER") launcher = true;
            } else if (name == "application") {
                std::string l = get("label");
                if (!l.empty() && l[0] != '@') m.label = l;
            }
        } else if (type == 0x0103) {  // END_ELEMENT
            if (chunkSize < 24) { off += chunkSize; continue; }
            std::string name = pool.at(rd32(&xml[off + 20]));
            if ((name == "activity" || name == "activity-alias") && inActivity) {
                if (main && launcher && !activity.empty() && m.launchActivity.empty())
                    m.launchActivity = activity;
                inActivity = false;
                activity.clear();
                main = launcher = false;
            }
            if (name == "manifest") inManifest = false;
        }
        off += chunkSize;
    }
    m.hasManifest = inManifest || !m.package.empty();
    if (m.package.empty()) { error = "Manifest has no package name"; return false; }
    if (m.label.empty()) {
        std::string p = m.package;
        auto dot = p.rfind('.');
        if (dot != std::string::npos) p = p.substr(dot + 1);
        m.label = p.empty() ? m.package : p;
    }
    return true;
}

bool parseDex(const std::vector<uint8_t>& dex, int& classes, int& methods, std::string& summary) {
    if (dex.size() < 112 || memcmp(dex.data(), "dex\n", 4) != 0) return false;
    uint32_t fileSize = rd32(&dex[32]);
    if (fileSize > dex.size()) return false;
    uint32_t checksum = rd32(&dex[8]);
    if (adler32(&dex[12], fileSize - 12) != checksum) {
        summary = "DEX checksum mismatch";
        return false;
    }
    classes = (int)rd32(&dex[96]);
    methods = (int)rd32(&dex[88]);
    uint32_t strings = rd32(&dex[56]);
    uint32_t classOff = rd32(&dex[100]);
    summary = std::to_string(classes) + " classes, " + std::to_string(methods) +
              " methods, " + std::to_string(strings) + " strings";
    (void)classOff;
    return true;
}

void mkdirs(const std::string& path) {
    std::string cur;
    for (size_t i = 0; i <= path.size(); i++) {
        if (i == path.size() || path[i] == '/') {
            if (!cur.empty() && cur != "/") mkdir(cur.c_str(), 0755);
        }
        if (i < path.size()) cur += path[i];
    }
}

bool copyFile(const std::string& from, const std::string& to) {
    std::ifstream in(from, std::ios::binary);
    if (!in) return false;
    std::ofstream out(to, std::ios::binary | std::ios::trunc);
    if (!out) return false;
    out << in.rdbuf();
    return !!out;
}

std::string safeDir(const std::string& package) {
    std::string out;
    for (char c : package) {
        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
            (c >= '0' && c <= '9') || c == '.' || c == '_' || c == '-') out += c;
    }
    return out.empty() ? "unknown.apk" : out;
}

std::string stripLine(std::string s) {
    for (char& c : s) if (c == '\n' || c == '\r' || c == '\t') c = ' ';
    return s;
}

void writeInfo(const std::string& path, const Package& p) {
    std::ofstream f(path, std::ios::binary | std::ios::trunc);
    if (!f) return;
    f << "package=" << stripLine(p.package) << "\n";
    f << "label=" << stripLine(p.label) << "\n";
    f << "version_name=" << stripLine(p.versionName) << "\n";
    f << "version_code=" << p.versionCode << "\n";
    f << "min_sdk=" << p.minSdk << "\n";
    f << "target_sdk=" << p.targetSdk << "\n";
    f << "activity=" << stripLine(p.activity) << "\n";
    std::string perms;
    for (size_t i = 0; i < p.permissions.size(); i++) {
        if (i) perms += ",";
        perms += stripLine(p.permissions[i]);
    }
    f << "permissions=" << perms << "\n";
    f << "dex=" << stripLine(p.dexSummary) << "\n";
    f << "dex_classes=" << p.dexClasses << "\n";
    f << "dex_methods=" << p.dexMethods << "\n";
    f << "zip_entries=" << p.zipEntries << "\n";
    f << "size=" << p.size << "\n";
    f << "installed=" << p.installedAt << "\n";
    f << "launchable=" << (p.launchable ? 1 : 0) << "\n";
    f << "has_manifest=" << (p.hasManifest ? 1 : 0) << "\n";
    f << "has_dex=" << (p.hasDex ? 1 : 0) << "\n";
}

bool removeRecursive(const std::string& path) {
    struct stat st {};
    if (lstat(path.c_str(), &st) != 0) return false;
    if (!S_ISDIR(st.st_mode)) return unlink(path.c_str()) == 0;
    DIR* d = opendir(path.c_str());
    if (!d) return false;
    struct dirent* e;
    while ((e = readdir(d))) {
        if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..")) continue;
        removeRecursive(path + "/" + e->d_name);
    }
    closedir(d);
    return rmdir(path.c_str()) == 0;
}

}  // namespace

bool readInfo(const std::string& infoPath, Package& out) {
    std::ifstream f(infoPath, std::ios::binary);
    if (!f) return false;
    out = {};
    out.installed = true;
    std::string line;
    while (std::getline(f, line)) {
        auto p = line.find('=');
        if (p == std::string::npos) continue;
        std::string k = line.substr(0, p), v = line.substr(p + 1);
        try {
            if (k == "package") out.package = v;
            else if (k == "label") out.label = v;
            else if (k == "version_name") out.versionName = v;
            else if (k == "version_code") out.versionCode = std::stoi(v);
            else if (k == "min_sdk") out.minSdk = std::stoi(v);
            else if (k == "target_sdk") out.targetSdk = std::stoi(v);
            else if (k == "activity") out.activity = v;
            else if (k == "dex") out.dexSummary = v;
            else if (k == "dex_classes") out.dexClasses = std::stoi(v);
            else if (k == "dex_methods") out.dexMethods = std::stoi(v);
            else if (k == "zip_entries") out.zipEntries = std::stoi(v);
            else if (k == "size") out.size = std::stoll(v);
            else if (k == "installed") out.installedAt = std::stoll(v);
            else if (k == "launchable") out.launchable = v == "1";
            else if (k == "has_manifest") out.hasManifest = v == "1";
            else if (k == "has_dex") out.hasDex = v == "1";
            else if (k == "permissions") {
                std::istringstream ss(v);
                std::string p2;
                while (std::getline(ss, p2, ',')) if (!p2.empty()) out.permissions.push_back(p2);
            }
        } catch (...) {}
    }
    return !out.package.empty();
}

bool probe(const std::string& apkPath, Package& out, std::string& error) {
    out = {};
    out.path = apkPath;
    out.size = fileSize(apkPath);
    std::vector<uint8_t> data;
    if (!readWhole(apkPath, data)) { error = "Cannot read APK"; return false; }
    mz_zip_archive zip {};
    if (!mz_zip_reader_init_mem(&zip, data.data(), data.size(), 0)) {
        error = "Not a valid ZIP/APK archive";
        return false;
    }
    out.zipEntries = (int)mz_zip_reader_get_num_files(&zip);
    auto extract = [&](const char* name, std::vector<uint8_t>& outData) -> bool {
        int idx = mz_zip_reader_locate_file(&zip, name, nullptr, 0);
        if (idx < 0) return false;
        mz_zip_archive_file_stat st {};
        if (!mz_zip_reader_file_stat(&zip, (mz_uint)idx, &st)) return false;
        if (st.m_uncomp_size == 0 || st.m_uncomp_size > 64 * 1024 * 1024) return false;
        outData.resize((size_t)st.m_uncomp_size);
        return mz_zip_reader_extract_to_mem(&zip, (mz_uint)idx, outData.data(), outData.size(), 0) != 0;
    };
    std::vector<uint8_t> manifest;
    Manifest man;
    if (extract("AndroidManifest.xml", manifest)) {
        std::string merr;
        if (!parseManifest(manifest, man, merr)) {
            error = merr;
            mz_zip_reader_end(&zip);
            return false;
        }
        out.hasManifest = true;
        out.package = man.package;
        out.label = man.label;
        out.versionName = man.versionName;
        out.versionCode = man.versionCode;
        out.minSdk = man.minSdk;
        out.targetSdk = man.targetSdk;
        out.activity = man.launchActivity;
        out.permissions = man.permissions;
        out.launchable = !man.launchActivity.empty();
    } else {
        mz_zip_reader_end(&zip);
        error = "APK has no AndroidManifest.xml";
        return false;
    }
    std::vector<uint8_t> dex;
    if (extract("classes.dex", dex)) {
        out.hasDex = true;
        std::string summary;
        out.dexSummary = "DEX metadata unavailable";
        if (parseDex(dex, out.dexClasses, out.dexMethods, summary)) out.dexSummary = summary;
        else out.parseLog = summary;
    } else {
        out.parseLog = "No classes.dex (resource-only package?)";
    }
    mz_zip_reader_end(&zip);
    out.parseLog += out.hasDex ? " · DEX header verified" : "";
    error.clear();
    return true;
}

bool install(const std::string& apkPath, const std::string& appsRoot, Package& out, std::string& error) {
    if (!probe(apkPath, out, error)) return false;
    std::string dir = appsRoot + "/" + safeDir(out.package);
    mkdirs(dir);
    std::string dest = dir + "/base.apk";
    if (!copyFile(apkPath, dest)) { error = "Could not copy APK into app storage"; return false; }
    out.path = dest;
    out.installed = true;
    out.installedAt = (int64_t)time(nullptr);
    writeInfo(dir + "/info.txt", out);
    return true;
}

std::vector<Package> listInstalled(const std::string& appsRoot) {
    std::vector<Package> out;
    DIR* d = opendir(appsRoot.c_str());
    if (!d) return out;
    struct dirent* e;
    while ((e = readdir(d))) {
        if (e->d_name[0] == '.') continue;
        std::string dir = appsRoot + "/" + e->d_name;
        struct stat st {};
        if (stat(dir.c_str(), &st) != 0 || !S_ISDIR(st.st_mode)) continue;
        Package p;
        if (readInfo(dir + "/info.txt", p)) {
            p.path = dir + "/base.apk";
            out.push_back(p);
        }
    }
    closedir(d);
    std::sort(out.begin(), out.end(), [](const Package& a, const Package& b) {
        return a.label < b.label;
    });
    return out;
}

bool uninstall(const std::string& appsRoot, const std::string& package, std::string& error) {
    std::string dir = appsRoot + "/" + safeDir(package);
    if (!removeRecursive(dir)) { error = "Could not remove installed package"; return false; }
    return true;
}

}  // namespace flowos::apk
