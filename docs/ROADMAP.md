# Roadmap

## 1.0 (current foundation)

- [x] Custom VM operating system image pipeline
- [x] Holo renderer and component library
- [x] Compositor, lock screen, launcher, shade, navbar, recents
- [x] Functional built-in apps
- [x] Simulated calls/SMS/LTE with persistent state
- [x] APK inspection/install infrastructure
- [x] Full final validation run (see TESTING.md)

## 1.1

- ALSA PCM output for music, ringtones and notifications
- Per-notification swipe dismissal and shade scrolling
- Screen timeout and lock enforcement
- Editable APN list, multi-APN selection
- More robust HTTP browser (gzip/chunked decoding, HTTPS if a TLS library is
  vendored) and browser history/bookmarks screen
- Screenshot capture from the power menu into Gallery
- DEX bytecode interpreter fixture and broader metadata/resource parsing

## 1.2

- Service daemonization with a local IPC protocol
- APK resources.arsc parsing and literal/icon extraction
- APK AXML layout inflation proof of concept
- Basic Android Activity lifecycle bridge for tightly restricted sample APKs
- Audio routing and notification tones for calls/SMS
- Virtual camera roll / screenshot integration across apps

## Long term

- Dalvik-compatible runtime subset adequate for simple utility APKs
- Multi-window/tablet layouts while retaining the 4.0 Holo identity
- More VM devices behind clean abstractions (virtual sensors, camera, location)
- Snapshot UI and live VM state capture

Material Design, Material You, and modern Android navigation patterns are
explicitly out of scope for the foreseeable roadmap.
