<div align="center">

<img src="docs/images/banner.png" alt="ps5torent+" width="100%">

**Torrent client, file manager and archive extractor for PS5 homebrew. One file, no PC needed after the start.**

**English** · [Русский](README.ru.md) · [Українська](README.uk.md)

[![ps5torent+](https://img.shields.io/github/v/release/look198314/ps5torent-plus?label=ps5torent%2B&color=d33e2c)](../../releases/latest)
[![downloads](https://img.shields.io/github/downloads/look198314/ps5torent-plus/total?label=downloads&color=8250df)](../../releases)
[![license](https://img.shields.io/badge/license-GPL--3.0--or--later-2ea37a)](LICENSE)
![firmware](https://img.shields.io/badge/firmware%20PS5-14.00%E2%80%9314.42%20%7C%204.00%E2%80%9313.60%20experimental-2b64c9)
![interface](https://img.shields.io/badge/interface-English%20%7C%20%D0%A0%D1%83%D1%81%D1%81%D0%BA%D0%B8%D0%B9%20%7C%20%D0%A3%D0%BA%D1%80%D0%B0%D1%97%D0%BD%D1%81%D1%8C%D0%BA%D0%B0-555)

</div>

> [!IMPORTANT]
> Your console must **already** be able to run payloads (an ELF loader on port 9021). This project does not jailbreak anything and does not help with it.
> Unofficial: not made or supported by Sony or by the Transmission project. Download only what you have the right to download.

## What it does

- **Downloads** from `.torrent` files and magnet links straight to the console: internal drive, M.2 SSD or USB
- **Side menu** with filters, speed, seeds and peers, time left and download time
- **Remote control** from a phone or a computer in the same network, through the browser
- **File manager**: browse, create, rename and delete
- **Unpacking** of ZIP, RAR, 7z, TAR, TAR.GZ, TAR.XZ, GZ and XZ, split archives included
- **Automatic updates**: when the program starts, it installs a newer release by itself (can be switched off in the settings)
- **Turn off when done**: the console powers off after the last download
- **Speed test** that shows what limits a download: the network, the drive or the processor
- **Protection of USB drives**: exFAT and FAT32 drives get a safe way of writing
- **Three languages**: English, Russian, Ukrainian; more can be added as a text file

## Screenshots

![Downloads](docs/images/en-web-ui.png)

| File manager and unpacking | Settings |
|:--:|:--:|
| ![File manager and unpacking](docs/images/en-files.png) | ![Settings](docs/images/en-settings.png) |

*Taken on a computer with demo files. The speeds in the pictures are not a benchmark.*

## Install

1. Download `ps5torent-<version>.elf` from the **[latest release](../../releases/latest)**.
2. Send it to your console: through [Payload Manager](https://github.com/itsPLK/ps5-payload-manager), or from a terminal (put in the IP address of your PS5):

   ```sh
   # Linux
   nc -q0 192.168.1.42 9021 < ps5torent-<version>.elf
   # macOS
   nc -w 3 192.168.1.42 9021 < ps5torent-<version>.elf
   ```

3. Wait for the notification with the address of the program.

A new version installs by itself: when the program starts, it checks the [releases](../../releases), downloads the newer file, compares its SHA-256 and restarts. It can be switched off in **Settings → Updates**. After a restart of the console send the file again.

| Page | Address |
|---|---|
| Downloads | `http://<PS5 IP>:9091` |
| Settings | `http://<PS5 IP>:9092` |
| File manager | `http://<PS5 IP>:9092/files` |
| Speed test | `http://<PS5 IP>:9092/speed` |

## First steps

1. Open the settings page and add a **download folder**. Without one, torrents are not accepted: this protects the memory of the console.
2. Open the downloads page and press **Add torrent** or **Open .torrent file**.
3. To unpack an archive, open **File manager** and press **Unpack** next to it. The files go to a new folder beside the archive.

## Good to know

- **There is no password.** Anyone in your home network can open the pages and delete files. Do not forward ports 9091 and 9092 to the internet.
- **Passwords of archives** work for ZIP only. Encrypted RAR and 7z are not supported.
- **Best drive**: an M.2 SSD, or a USB drive formatted by the console itself.
- **Sleep**: nothing is downloaded in rest mode. Downloads go on after the console wakes up.
- **Firmware**: 14.00–14.42; experimental on 4.00–13.60, testers needed ([details](#testers-needed)).
- **Data** is in `/data/Transmission/`. To remove the program, restart the console and delete this folder.

## Testers needed

ps5torent+ is made for firmware **14.00–14.42**. On **4.00–13.60** it is **experimental**: the SDK supports these versions, but this build has not been checked on them.

If your console has an older firmware, please help. The most useful ones now are **4.51, 5.50, 7.61 and 9.60**.

1. Close games, save your progress and send the file from the [latest release](../../releases/latest) to the console.
2. Try a download and unpacking a small archive.
3. On the settings page open **Diagnostics → Prepare report** and look through the file: it has paths and names of torrents.
4. Fill in the **[firmware test form](../../issues/new?template=firmware.yml)** and attach the report. If the program did not start, tell us that too.

> [!WARNING]
> On an unchecked firmware the program may not start, or the console may freeze and need a restart. Do not update the firmware for this test: there is no way back.

## If something does not work

| Problem | What to do |
|---|---|
| “Launch error (400)” in Payload Manager | The name of the file must not contain `+`. Use the name from the release. |
| The page does not open | The phone or computer must be in the same network. Take the exact address from the notification. |
| A torrent is not accepted | Add a download folder on the settings page. |
| Speed is 0 | Open **☰ → Preferences → Network**, turn on **uTP** and restart the torrent. |
| The speed is low | Run **Speed test**: once without downloads, and once during a download. |

Still stuck? Open an [issue](../../issues) and attach the report: settings page → **Diagnostics** → **Prepare report**. Look through it first: it contains paths and names of torrents.

## Build

```sh
./build.sh
```

The script downloads the SDK and the libraries (every file is checked by SHA-256), builds everything and writes `build/ps5torent-<version>.elf`.

| System | Needs |
|---|---|
| Ubuntu 24.04 | `clang-18 lld-18 llvm-18-dev cmake make patch perl curl xz-utils unzip build-essential` |
| macOS | [Homebrew](https://brew.sh); the script installs the rest |
| Windows | [WSL2](https://learn.microsoft.com/windows/wsl/install) with Ubuntu |

## For developers

- [`CLAUDE.md`](CLAUDE.md): architecture, rules and findings
- [`CONTRIBUTING.md`](CONTRIBUTING.md): how to propose a change
- [`docs/payload-safety-notes.md`](docs/payload-safety-notes.md): read before changing work with files, network or devices
- [`docs/releasing.md`](docs/releasing.md): how to make a release
- [`CHANGELOG.md`](CHANGELOG.md): history of versions

## License and credits

**ps5torent+** is made by **look198314** and is distributed under [GPL-3.0-or-later](LICENSE). It is based on the work of others:

- [Transmission](https://github.com/transmission/transmission): the torrent engine and the web interface
- [freefelt/Transmission-PS5](https://github.com/freefelt/Transmission-PS5): the original PS5 port
- [gorodtsovandrey-arch/Transmission-PS5](https://github.com/gorodtsovandrey-arch/Transmission-PS5): support for PS5 14.00–14.42
- [ps5-payload-dev/sdk](https://github.com/ps5-payload-dev/sdk): the SDK for PS5

Licenses of all the components: [`THIRD_PARTY_NOTICES.md`](THIRD_PARTY_NOTICES.md).
