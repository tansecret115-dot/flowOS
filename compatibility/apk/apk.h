#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace flowos::apk {

struct Package {
    std::string package;
    std::string label;
    std::string versionName;
    int versionCode = 0;
    int minSdk = 0;
    int targetSdk = 0;
    std::string activity;
    std::vector<std::string> permissions;
    std::string dexSummary;
    std::string parseLog;
    std::string path;         // source or installed apk path
    int zipEntries = 0;
    int dexClasses = 0;
    int dexMethods = 0;
    int64_t size = 0;
    int64_t installedAt = 0;
    bool hasManifest = false;
    bool hasDex = false;
    bool launchable = false;
    bool installed = false;
};

// Parse an APK's ZIP container, binary AndroidManifest.xml and DEX metadata.
bool probe(const std::string& apkPath, Package& out, std::string& error);

// Copy an APK into appsRoot/<package>/base.apk and write metadata.
bool install(const std::string& apkPath, const std::string& appsRoot, Package& out, std::string& error);

// Enumerate installed APK packages from appsRoot.
std::vector<Package> listInstalled(const std::string& appsRoot);

bool uninstall(const std::string& appsRoot, const std::string& package, std::string& error);

bool readInfo(const std::string& infoPath, Package& out);

}  // namespace flowos::apk
