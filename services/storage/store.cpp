#include "flowos/store.h"

#include <dirent.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <unistd.h>

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <fstream>
#include <sstream>

namespace flowos {

bool Store::init(const std::string& root, std::string* error) {
    root_ = root;
    if (!mkdirs("")) {
        if (error) *error = "cannot create storage root " + root;
        return false;
    }
    return true;
}

std::string Store::path(const std::string& rel) const {
    if (rel.empty()) return root_;
    if (rel[0] == '/') return rel;
    return root_ + "/" + rel;
}

bool Store::exists(const std::string& rel) const {
    struct stat st;
    return stat(path(rel).c_str(), &st) == 0;
}

bool Store::isDir(const std::string& rel) const {
    struct stat st;
    return stat(path(rel).c_str(), &st) == 0 && S_ISDIR(st.st_mode);
}

bool Store::mkdirs(const std::string& rel) {
    std::string p = path(rel);
    std::string cur;
    for (size_t i = 0; i <= p.size(); i++) {
        if (i == p.size() || p[i] == '/') {
            if (!cur.empty() && cur != "/") mkdir(cur.c_str(), 0755);
        }
        if (i < p.size()) cur += p[i];
    }
    return isDir(rel);
}

bool Store::read(const std::string& rel, std::string& out) const {
    std::ifstream f(path(rel), std::ios::binary);
    if (!f) return false;
    std::ostringstream ss;
    ss << f.rdbuf();
    out = ss.str();
    return true;
}

bool Store::write(const std::string& rel, const std::string& data) {
    std::string p = path(rel);
    size_t slash = p.find_last_of('/');
    if (slash != std::string::npos) {
        std::string dir = p.substr(0, slash);
        // Create parents.
        std::string cur;
        for (size_t i = 0; i <= dir.size(); i++) {
            if (i == dir.size() || dir[i] == '/') {
                if (!cur.empty() && cur != "/") mkdir(cur.c_str(), 0755);
            }
            if (i < dir.size()) cur += dir[i];
        }
    }
    std::string tmp = p + ".tmp";
    {
        std::ofstream f(tmp, std::ios::binary | std::ios::trunc);
        if (!f) return false;
        f.write(data.data(), (std::streamsize)data.size());
        f.flush();
        if (!f) return false;
    }
    if (rename(tmp.c_str(), p.c_str()) != 0) {
        unlink(tmp.c_str());
        return false;
    }
    return true;
}

bool Store::append(const std::string& rel, const std::string& data) {
    std::string existing;
    read(rel, existing);
    return write(rel, existing + data);
}

bool Store::remove(const std::string& rel) { return unlink(path(rel).c_str()) == 0; }

bool Store::removeDir(const std::string& rel) {
    std::string p = path(rel);
    DIR* d = opendir(p.c_str());
    if (!d) return false;
    struct dirent* e;
    while ((e = readdir(d))) {
        if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..")) continue;
        std::string child = rel + "/" + e->d_name;
        struct stat st;
        if (stat(path(child).c_str(), &st) == 0 && S_ISDIR(st.st_mode)) removeDir(child);
        else unlink(path(child).c_str());
    }
    closedir(d);
    return rmdir(p.c_str()) == 0;
}

std::vector<std::string> Store::list(const std::string& rel) const {
    std::vector<std::string> out;
    DIR* d = opendir(path(rel).c_str());
    if (!d) return out;
    struct dirent* e;
    while ((e = readdir(d))) {
        if (e->d_name[0] == '.') continue;
        out.push_back(e->d_name);
    }
    closedir(d);
    std::sort(out.begin(), out.end());
    return out;
}

std::vector<std::string> Store::listDirs(const std::string& rel) const {
    std::vector<std::string> out;
    for (auto& n : list(rel)) if (isDir(rel + "/" + n)) out.push_back(n);
    return out;
}

int64_t Store::diskFree() const {
    struct statvfs vfs {};
    if (statvfs(root_.c_str(), &vfs) != 0) return 0;
    return (int64_t)vfs.f_bavail * vfs.f_frsize;
}

int64_t Store::diskTotal() const {
    struct statvfs vfs {};
    if (statvfs(root_.c_str(), &vfs) != 0) return 0;
    return (int64_t)vfs.f_blocks * vfs.f_frsize;
}

std::string trim(const std::string& s) {
    size_t a = 0, b = s.size();
    while (a < b && (s[a] == ' ' || s[a] == '\t' || s[a] == '\n' || s[a] == '\r')) a++;
    while (b > a && (s[b-1] == ' ' || s[b-1] == '\t' || s[b-1] == '\n' || s[b-1] == '\r')) b--;
    return s.substr(a, b - a);
}

std::string escapeField(const std::string& s) {
    std::string o;
    o.reserve(s.size() + 8);
    for (char c : s) {
        switch (c) {
            case '\\': o += "\\\\"; break;
            case '\t': o += "\\t"; break;
            case '\n': o += "\\n"; break;
            case '\r': o += "\\r"; break;
            default: o += c;
        }
    }
    return o;
}

std::string unescapeField(const std::string& s) {
    std::string o;
    o.reserve(s.size());
    for (size_t i = 0; i < s.size(); i++) {
        if (s[i] == '\\' && i + 1 < s.size()) {
            char n = s[++i];
            if (n == 't') o += '\t';
            else if (n == 'n') o += '\n';
            else if (n == 'r') o += '\r';
            else o += n;
        } else o += s[i];
    }
    return o;
}

std::vector<std::string> splitEscaped(const std::string& line, char sep) {
    std::vector<std::string> out;
    std::string cur;
    for (size_t i = 0; i < line.size(); i++) {
        char c = line[i];
        if (c == '\\' && i + 1 < line.size()) { cur += c; cur += line[++i]; }
        else if (c == sep) { out.push_back(unescapeField(cur)); cur.clear(); }
        else cur += c;
    }
    out.push_back(unescapeField(cur));
    return out;
}

std::string joinEscaped(const std::vector<std::string>& fields, char sep) {
    std::string out;
    for (size_t i = 0; i < fields.size(); i++) {
        if (i) out += sep;
        out += escapeField(fields[i]);
    }
    return out;
}

std::string formatTimeShort(int64_t epoch) {
    time_t tv = (time_t)epoch;
    struct tm t {};
    localtime_r(&tv, &t);
    char buf[16];
    strftime(buf, sizeof(buf), "%H:%M", &t);
    return buf;
}

std::string formatDate(int64_t epoch) {
    time_t tv = (time_t)epoch;
    struct tm t {};
    localtime_r(&tv, &t);
    char buf[64];
    strftime(buf, sizeof(buf), "%A, %B %d", &t);
    return buf;
}

std::string formatDateTime(int64_t epoch) {
    time_t tv = (time_t)epoch;
    struct tm t {};
    localtime_r(&tv, &t);
    char buf[64];
    strftime(buf, sizeof(buf), "%b %d, %H:%M", &t);
    return buf;
}

std::string formatRelative(int64_t epochMs, int64_t nowMs) {
    int64_t diff = std::max<int64_t>(0, nowMs - epochMs);
    if (diff < 60000) return "now";
    if (diff < 3600000) return std::to_string(diff / 60000) + " min";
    time_t tv = (time_t)(epochMs / 1000), nt = (time_t)(nowMs / 1000);
    struct tm t {}, n {};
    localtime_r(&tv, &t);
    localtime_r(&nt, &n);
    int64_t diffSec = diff / 1000;
    if (t.tm_year == n.tm_year && t.tm_yday == n.tm_yday)
        return formatTimeShort((int64_t)tv);
    if (t.tm_year == n.tm_year && n.tm_yday - t.tm_yday == 1) return "Yesterday";
    if (diffSec < 7 * 86400) {
        char buf[16];
        strftime(buf, sizeof(buf), "%a", &t);
        return buf;
    }
    char buf[24];
    strftime(buf, sizeof(buf), "%m/%d/%y", &t);
    return buf;
}

std::string lower(std::string s) {
    for (char& c : s) if (c >= 'A' && c <= 'Z') c = (char)(c - 'A' + 'a');
    return s;
}

std::string normalizeNumber(const std::string& number) {
    std::string out;
    for (char c : number) if (c >= '0' && c <= '9') out += c;
    if (out.size() == 11 && out[0] == '1') out.erase(out.begin());
    return out;
}

bool sameNumber(const std::string& a, const std::string& b) {
    std::string na = normalizeNumber(a), nb = normalizeNumber(b);
    if (na.empty() || nb.empty()) return false;
    if (na.size() > 10) na = na.substr(na.size() - 10);
    if (nb.size() > 10) nb = nb.substr(nb.size() - 10);
    return na == nb;
}

std::string prettyNumber(const std::string& number) {
    std::string n = normalizeNumber(number);
    if (n.size() == 10) return "(" + n.substr(0,3) + ") " + n.substr(3,3) + "-" + n.substr(6,4);
    if (n.size() == 7) return n.substr(0,3) + "-" + n.substr(3);
    return number;
}

}  // namespace flowos
