# APK compatibility report

flowOS 1.0 ships **real APK inspection and installation infrastructure**, not a
working Android application runtime.

## Implemented and tested

- ZIP/APK container validation via miniz.
- Extraction of `AndroidManifest.xml` and `classes.dex`.
- Android binary XML parsing:
  - package name
  - versionCode / versionName
  - minSdkVersion / targetSdkVersion
  - launchable MAIN/LAUNCHER activity
  - declared permissions
  - literal label when present
- DEX header verification (magic, file size, Adler-32 checksum) and counts for
  classes, methods and strings.
- Install into `/data/apps/<package>/base.apk`.
- Write package metadata into `apps/<package>/info.txt`.
- Display package, version, SDK, permissions, DEX metrics and installed date.
- List installed packages in APK Installer and Settings → Apps.
- Persistent installed-package listing after reboot.
- File Manager launches the APK Inspector for a tapped `.apk`.
- Corrupt/non-APK files show the AOSP **Parse error** dialog ("There is a
  problem parsing the package.") and when Settings → Security → Unknown
  sources is off, Install package shows the AOSP **Install blocked** dialog
  with Cancel/Settings (Settings opens Security).
- AOSP PackageInstaller-style source flow: **Install package** opens the
  `install_confirm` screen (app snippet, "Do you want to install this
  application?", scrollable "Allow this application to:" permission list
  with AOSP English labels for common permissions, Cancel/Install buttons),
  then the "Installing…" progress screen, then "Application installed" with
  Done/Open. If Settings → Security → Unknown sources is off, the AOSP
  "Install blocked" dialog is shown with Cancel/Settings.
- Open / Launch is intentionally disclosed: the dialog explains that flowOS
  1.0 lacks a complete third-party Activity runtime; the APK is installed but
  third-party activities cannot be launched.

## Not implemented

- Dalvik/ART execution and the Android Activity/View/Window/Package managers.
- AXML layout inflation and `resources.arsc` label/icon resolution.
- Native `.so` loading.
- Binder, ContentProviders, SQLite, SharedPreferences, MediaPlayer, etc.
- Launching third-party APK activities. The result screen's Open button shows
  an explanatory dialog rather than pretending to start the app.
- MIME/icon extraction from `resources.arsc`; install confirmation currently
  uses the flowOS APK Installer tile for the package icon.

## Measured result — F-Droid

Fixture: `tests/apks/F-Droid-2.0.3.apk` (real F-Droid package, GPLv3, not shipped
inside the OS image).

```
package=org.fdroid.fdroid
versionName=2.0.3
versionCode=2000053
minSdk=24
targetSdk=37
activity=org.fdroid.IconCalculatorActivity
zipEntries=973
dexClasses=11168
dexMethods=65003
dexStrings=62734
hasDex=1
permissions=30
parseLog= · DEX header verified
```

| Operation | Result |
|---|---|
| Probe/parse | Passed |
| Install to `/data/apps` | Passed |
| List installed | Passed |
| Persist across reboot | Passed |
| Install confirmation + progress + result | Passed on v1.0.6/v1.0.7 builds (F-Droid APK on a test disk: confirm → Installing… → Application installed; install_confirm re-captured at 480p in v1.0.7) |
| Install blocked (Unknown sources off) | Passed at 480p in v1.0.7; dialog → Settings → Security |
| Parse error (corrupt APK) | Passed at 480p in v1.0.7; AOSP Parse error dialog shown |
| Uninstall | Passed on the demo disk in earlier runs; UI present in v1.0.7 |
| Launch Android activity | Not supported (Open shows the explanatory dialog) |

The literal application label is a resource reference in this package; the
report falls back to the package's final segment, `fdroid`. Resource label
resolution is future work.

## Compatibility policy

An APK being parseable or installable is **not** a claim that it runs. Only
operations listed as tested above have been exercised. flowOS 1.0 will remain
honest about this boundary until the DEX/Activity runtime is substantially
implemented and tested.
