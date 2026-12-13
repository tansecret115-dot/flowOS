#pragma once
#include <string>
#include <vector>

namespace flowos {

class Store {
public:
    bool init(const std::string& root, std::string* error);
    const std::string& root() const { return root_; }
    std::string path(const std::string& rel) const;
    bool exists(const std::string& rel) const;
    bool isDir(const std::string& rel) const;
    bool read(const std::string& rel, std::string& out) const;
    bool write(const std::string& rel, const std::string& data);
    bool append(const std::string& rel, const std::string& data);
    bool remove(const std::string& rel);
    bool removeDir(const std::string& rel);
    bool mkdirs(const std::string& rel);
    std::vector<std::string> list(const std::string& rel) const;
    std::vector<std::string> listDirs(const std::string& rel) const;
    int64_t diskFree() const;
    int64_t diskTotal() const;

private:
    std::string root_;
};

std::string trim(const std::string& s);
std::string escapeField(const std::string& s);
std::string unescapeField(const std::string& s);
std::vector<std::string> splitEscaped(const std::string& line, char sep = '\t');
std::string joinEscaped(const std::vector<std::string>& fields, char sep = '\t');
std::string formatTimeShort(int64_t epoch);
std::string formatDate(int64_t epoch);
std::string formatDateTime(int64_t epoch);
std::string formatRelative(int64_t epoch, int64_t now);
std::string lower(std::string s);
std::string normalizeNumber(const std::string& number);
bool sameNumber(const std::string& a, const std::string& b);
std::string prettyNumber(const std::string& number);

}  // namespace flowos
