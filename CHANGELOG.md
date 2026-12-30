# Changelog

All notable changes of the released versions. The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/);
the heading of every version is `## [<version>]` (no date: the date of a release is on its GitHub Releases page), and the text under it
becomes the notes of the GitHub release (see `docs/releasing.md`). A release only needs `VERSION` to be raised and the section to be written.
Every bullet is ONE line (no wrapped lines). `VERSION` is raised only after the current version has been tagged: until then new changes go into the section of that version.

## [0.5.10]

- Fixed the encryption setting: "Allow encryption" was not saved and jumped back; it is set once by this update, you can change it later.
- Faster downloads from many peers on a fast connection.
- The Media tab icon comes back by itself if its installation failed or it was lost, and the Install button always installs it again.
- The diagnostic report no longer contains your internet address.
- The speed test page shows the real processor load.

## [0.5.9]

- Fixed automatic updates that did not arrive on a slow connection; a failed download is now reported with its reason.

## [0.5.8]

- New Year decoration of all pages from 15 December to 14 January: snow, lights, a tree and a countdown (can be switched off in Settings).

## [0.5.7]

- Automatic updates: when the program starts and there is a newer release, it is installed by itself (can be switched off in Settings → Updates).
- Faster single connections: a larger TCP receive buffer for peers.
- The speed test also measures a big buffer and 24 connections.

## [0.5.6] - 2026-12-30

- Speed profile, set once: uTP off, encryption "allowed", cache 64 MB, 40 peers per torrent and 100 in total, one download at a time.

## [0.5.5] - 2026-12-30

- New application icon (look198314): "Media" tab, browser tab, page header. A changed image registers the app anew.
- The drive eject dialog knows the new process names as its own.

## [0.5.4] - 2026-12-30

- The processes are called ps5torent+.elf, ps5torent+_d.elf and ps5torent+_i.elf; a running older version (old names) is still found and replaced.

## [0.5.3] - 2026-12-30

- Speed test page (`/speed` on the settings port): network over one and eight connections, writing to the drive, load of the running download.

## [0.5.2] - 2026-12-29

- Set once: port mapping (UPnP, NAT-PMP), DHT, PEX, local discovery, 1000 connections in total and 500 per torrent.

## [0.5.1] - 2026-12-29

- uTP socket buffers are set on FreeBSD (step down until accepted).
- The report measures the write speed of the internal drive.

## [0.5.0] - 2026-12-29

- uTP is switched off once at the first start (it can be switched on again in Preferences → Network).

## [0.4.9] - 2026-12-29

- Preferences opened from the side menu: checkboxes and tabs react again, the menu no longer stays over the dialog.

## [0.4.8] - 2026-12-29

- Write cache 32 MB, 300 peers in total and 100 per torrent (only where the old defaults were still set).

## [0.4.7] - 2026-12-29

- File manager (`/files` on the settings port): browse, new folder, rename, delete, unpack ZIP, RAR, 7z, TAR, TAR.GZ, TAR.XZ, GZ, XZ.
- The built-in updater has no release source and is off.
- Build and changes: look198314.

## [0.4.1]

### Changes
- Built with [ps5-payload-dev/sdk](https://github.com/ps5-payload-dev/sdk) v0.50 plus `crt/` updates from commit `dfcd88c` (`crt1.o` rebuilt cleanly in `scripts/deps.sh`), adding support for PS5 firmware **14.00–14.42**.
- Fixed macOS (`scripts/build-elf.sh`) ELF header verification when GNU `readelf` is absent by falling back cleanly to `llvm-readelf-18` / `llvm-readelf`.
- Pointed the Settings page repository link and built-in release updater (`src/manager/updater.cc`) to `gorodtsovandrey-arch/Transmission-PS5` so 14.xx updates stay within this fork, and updated documentation for PS5 14.42 and macOS payload sending (`nc -w 3`).

### Notes
- Hardware-verified on PS5 firmware **14.42** (payload loads cleanly via `elfldr` port `9021`, web UI on `9091` and settings page on `9092` active). Builds cleanly on both macOS (Apple Silicon, Homebrew `llvm@18`) and Ubuntu 24.04.
- Forked from [freefelt/Transmission-PS5](https://github.com/freefelt/Transmission-PS5) `0.4`.

### Install
[How to install](https://github.com/gorodtsovandrey-arch/Transmission-PS5#-install)

## [0.4]

### Changes
- Improved the closing flow.
- Added updating from the settings page.
- Add Torrents: the "Browse…" button is now localized.
- A .torrent file can now be chosen on the console.
- Diagnostics now has a button that prepares a report for the author.
- Interface improvements.
- .torrent files can be chosen on iPad Safari again.

### Install
[How to install](https://github.com/freefelt/Transmission-PS5#-install)

## [0.3]

### Changes
- Transmission no longer runs while the console is in rest mode. The console does not freeze the payload in rest mode (it kept running, and the daemon used a whole CPU core for ten minutes), so the manager now watches the power state of the console (the system's event flags, the same way as ShadowMountPlus): when the console goes to sleep or shuts down, Transmission is stopped cleanly (the torrents are paused and remembered), and it starts again, and resumes them, when the console is awake. The Diagnostics card shows the power state.
- The notification says "Transmission stopped before sleep or shutdown" and that the torrents resume after wake-up or at the next start.
- The bell hears that the console's system service (game detection, keep awake) does not answer only if the silence lasts more than 2 minutes in total: right after a wake-up the console's services are slow, and that is only written to the log.

### Notes
- Developed and tested on firmware 11.20: going to sleep, waking up, a power off and a reboot were watched there. Other firmware versions are not verified.

### Install
[How to install](https://github.com/freefelt/Transmission-PS5#-install)

## [0.2]

### Changes
- Built with PS5 Payload SDK v0.45, the first line of SDKs that know firmware 13.60 (v0.41 does not know it, so 0.1 most probably did not start there); the diagnostics show the SDK version and the build time.
- Transmission 4.1.4 (fixes zero-byte files in torrents, a rare hang on shutdown and hardens `torrent-add`).
- The "system does not answer" message (game detection, keep awake) no longer stays forever after a console sleep: the 30 s count restarts at wake-up and the service comes back by itself, with a bell entry.
- Safer and clearer settings page: short captions, details in a "?" popup; download folders have square icon buttons (eject, open folder, remove), "drive not connected" is less alarming.
- Shorter names in the settings (“Pause during a game”: Do not pause / When the game is on screen / When the game is running; “Open folder” item: Do not show / BFpilot / PS5 Web File Manager); the rest mode method moved to the Advanced settings; the dialogs of the Transmission page show our icon instead of the stock logo.
- Starting and stopping the daemon no longer waits for a DNS server that does not answer (a network that lets only some DNS servers through used to cost 30 seconds each): name lookups of the daemon are given up after 4 seconds, two failures in a row stop further lookups for 30 seconds, and the DHT looks up its bootstrap name in the background.
- Diagnostics: a button “Manager log file” (shim.log from the disk, with the starts of other instances of the manager) and the same in the diagnostic snapshot.
- A new release is announced on the settings page: next to the version a link "update available N" to the latest release appears (your browser, not the console, asks GitHub at most once in a few hours; nothing is installed automatically).
- The build of the payload no longer reuses the Transmission build folder of another version (a warm `.deps` could silently build the old Transmission).
- An icon installed by an older version is recognised again ("Installed" instead of "not installed", and "Remove" now tells the system).

### Notes
- Developed and tested on firmware 11.20. Firmware 13.60 is covered by the SDK now, but this release was not tried there. Other firmware versions are not verified.

### Install
[How to install](https://github.com/freefelt/Transmission-PS5#-install)

## [0.1]

The first public release.

### Features
- Transmission 4.1.3 as one PS5 payload: the web interface on port 9091 (adapted for the PS5 browser: themes, icons, a disk panel, folder tiles) and a settings page on port 9092.
- Download folders protection: torrents can only be added to (and moved to) folders from a list; a folder on a disk that is not connected is never used.
- Care for USB disks: the per-torrent "USB disk fix" for exFAT and FAT32, warnings in the folder picker, safe eject of a USB drive through the system (for the console's extended storage the system does not offer it: eject it with the console itself).
- A watchdog that restarts Transmission when it hangs or after a network change; sleep or power off when all downloads finish; downloads pause while a game is on the screen.
- Notifications on the console and in a log (the bell on the settings page), English and Russian built in, other languages as plain text files.
- An optional icon on the "Media" tab.

### Notes
- Developed and tested on firmware 11.20. On 10.01 a user reported that it starts and downloads a torrent. Other firmware versions are not verified.

### Install
[How to install](https://github.com/freefelt/Transmission-PS5#-install)
