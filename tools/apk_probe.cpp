// Host-side APK inspection utility used by flowOS tests.
#include <cstdio>
#include <string>

#include "compatibility/apk/apk.h"

int main(int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: %s <apk>\n", argv[0]);
        return 2;
    }
    flowos::apk::Package p;
    std::string err;
    if (!flowos::apk::probe(argv[1], p, err)) {
        std::fprintf(stderr, "FAIL: %s\n", err.c_str());
        return 1;
    }
    std::printf("package=%s\nlabel=%s\nversionName=%s\nversionCode=%d\nminSdk=%d\ntargetSdk=%d\n"
                "activity=%s\nzipEntries=%d\ndexClasses=%d\ndexMethods=%d\nhasDex=%d\n"
                "launchable=%d\nparseLog=%s\npermissions=%zu\n",
                p.package.c_str(), p.label.c_str(), p.versionName.c_str(), p.versionCode,
                p.minSdk, p.targetSdk, p.activity.c_str(), p.zipEntries, p.dexClasses,
                p.dexMethods, p.hasDex ? 1 : 0, p.launchable ? 1 : 0,
                p.parseLog.c_str(), p.permissions.size());
    for (auto& perm : p.permissions) std::printf("permission=%s\n", perm.c_str());
    return 0;
}
