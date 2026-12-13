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

## Not implemented

- Dalvik/ART execution and the Android Activity/View/Window/Package managers.
- AXML layout inflation and `resources.arsc` label/icon resolution.
- Native `.so` loading.
- Binder, ContentProviders, SQLite, SharedPreferences, MediaPlayer, etc.
- Launching third-party APK activities. The UI says so and does not offer a
  launch button as if it worked.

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
| Uninstall | UI present; not exercised in the final validation run |
| Launch Android activity | Not supported |

The literal application label is a resource reference in this package; the
report falls back to the package's final segment, `fdroid`. Resource label
resolution is future work.

## Compatibility policy

An APK being parseable or installable is **not** a claim that it runs. Only
operations listed as tested above have been exercised. flowOS 1.0 will remain
honest about this boundary until the DEX/Activity runtime is substantially
implemented and tested.
