# Install or update PocketLAB 2.0

Check the model first. PocketLAB runs on the **TrimUI Brick Pro TG4040** with **TrimUI’s stock OS**. It installs under `Apps/PocketLab` on the microSD card. It leaves firmware, games and other apps alone. [Compatibility and tested firmware](COMPATIBILITY.md)

## Choose a setup path

| What you have | Start here |
| --- | --- |
| A working card and no PocketLAB yet | [Copy one folder](#manual-installation-from-the-device-zip) on Mac, Windows or Linux |
| PocketLAB already installed | [Update and keep your apps](#update-pocketlab) |
| A working card in a reader and the full project | [Use guided setup](#working-card-in-a-reader) |
| A working card inside the Brick | [Install over USB](#first-installation-over-usb) |
| An empty FAT32 card | [Prepare a new card](#new-card) |
| An unfinished card preparation | [Resume the copy](#resume-an-interrupted-copy) |
| PocketLAB 2.0 open on the Brick | [Create your first app](#first-app) |

An agent running on the computer with the card reader can also [handle setup for you](../README.md#set-up-with-your-coding-agent).

## Get the project

On [GitHub Releases](https://github.com/saivishnu2299/pocketlab/releases), choose **one** ZIP from the version you want and extract it.

- **`PocketLAB-<version>-source.zip`** includes the ready-to-run app in `runtime/Apps/`, the installer, Studio and the PocketLAB SDK. Choose this to build apps or update a card.
- **`PocketLAB-<version>-device.zip`** includes the app in `Apps/` and a device guide. It’s enough for a first manual install.

A Git checkout also includes everything in the source ZIP. To get one, run `git clone https://github.com/saivishnu2299/pocketlab`.

## Manual installation from the device ZIP

Use this method only for a first install on a working stock card. You can do it entirely in a file manager.

1. Shut down the Brick, remove the card and put it in your computer. Check for the existing `Apps` and `Roms` folders.
2. If the card already has `Apps/PocketLab`, **stop and [update](#update-pocketlab)**. Replacing the folder can delete installed mini apps and saves.
3. Copy the extracted **PocketLab** folder into the card’s **Apps** folder. Use the folder inside `runtime/Apps/` if you downloaded the source ZIP.
4. Check that `Apps/PocketLab/launch.sh` exists directly at that path. Eject the card, put it back in the powered-off Brick, then [check the installation](#check-the-installation-on-the-brick).

## Computer prerequisites

For the tools below, open a terminal in the folder containing `pocketlab` and `AGENTS.md`. On a Mac, type `cd` followed by a space, drag the folder into Terminal and press Return. Run every `./pocketlab` command from there.

| Task | What you need |
| --- | --- |
| Copy the app by hand | A card reader and a file manager |
| Use the setup tools on a working card | macOS or Linux, Python 3.9+ and a card reader |
| Prepare a blank card | The same tools plus `bsdtar` and an internet connection |
| Install or update over USB | macOS or Linux, Python 3.9+, ADB and a USB data cable |
| Use Studio or send a mini app | macOS or Linux, Python 3.12+, ADB and a USB data cable |
| Build a mini app on your computer | Python 3.12+ on macOS or Linux. The SDK downloads the compiler on first use. |
| Preview a screen on your computer | Python 3.12+, Clang and SDL2 development files. Repository tests also need Make. |

**Python.** Check `python3 --version` in the terminal you’ll use. On macOS, `xcode-select --install` provides command-line tools if missing. For app development, install a recent [Python](https://www.python.org/downloads/) or use `brew install python`. On Linux, use your distribution’s package manager.

**ADB.** This tool sends files and commands over USB. Install [Android SDK Platform Tools](https://developer.android.com/tools/releases/platform-tools) or use the package below. Check that `adb version` works in the same terminal.

| Tool | macOS | Debian or Ubuntu |
| --- | --- | --- |
| ADB | `brew install --cask android-platform-tools` | `sudo apt install adb` |
| Archive reader for blank cards | Included. Check `bsdtar --version`. | `sudo apt install libarchive-tools` |
| Desktop previews and tests | `xcode-select --install` and `brew install sdl2` | `sudo apt install clang make libsdl2-dev` |

Run `./pocketlab doctor` to check the computer and bundled Brick app. This check works without a card or USB connection. It doesn’t install missing software.

## Working card in a reader

1. Power off the Brick and put the card in your computer.
2. Double-click **Setup.command** on macOS or run `./pocketlab setup` in an interactive terminal.
3. Check the card’s name and size. For a working stock card, choose **Install or verify PocketLAB**. If the menu shows a different action, check the [card guide](#choose-a-setup-path) before continuing.
4. Wait for verification, then eject the card. If automatic ejection fails, use your file manager.
5. Reinsert the card while the Brick is off. [Open PocketLAB](#check-the-installation-on-the-brick).

For a terminal without an interactive menu, run `./pocketlab cards` and use the `next` command for the correct card. A working card should show `stock` or `stock-with-pocketlab`. To check it again before ejecting, use `./pocketlab doctor --sd CARD`.

Throughout this guide, replace `CARD` with the **mounted volume path** printed by `cards`. Put the path in quotes if it contains spaces. For an unlisted card, choose **m** in the menu to enter the path. See [card access problems](TROUBLESHOOTING.md#card-setup) if the card is unreadable.

## First installation over USB

Leave a working stock card in the powered-on Brick. Use the **bottom USB-C port** and a data cable. Close **USB Storage**. Run `adb devices` and check that the Brick appears with state `device`.

After confirming the model is **TG4040**, run the following from the full project folder.

```sh
./pocketlab install --usb --confirm-model TG4040
```

The installer checks for the stock system and ARM64 architecture. It relies on you to confirm the model. It uses the Brick’s existing USB connection and enables no new services. If several devices are connected, add `--serial DEVICE_ID` to your USB commands.

Open **Apps → PocketLAB** yourself after the first install. A message to install PocketLAB from `doctor --usb` is expected before the first install.

## Update PocketLAB

**Keep the existing `Apps/PocketLab` folder in place.** Use the full project on macOS or Linux to update from 1.x or to install a newer 2.x build. The installer keeps your mini apps, saves, settings and scores and makes a rollback copy.

Choose **one** command based on how you got the project and how you connected the Brick.

| Project on your computer | Card in a reader | Brick connected by USB |
| --- | --- | --- |
| Newly extracted source ZIP | `./pocketlab setup --sd CARD --eject` | `./pocketlab install --usb --confirm-model TG4040` |
| Git checkout | `./pocketlab update --sd CARD --eject` | `./pocketlab update --usb --confirm-model TG4040` |

- **Card reader.** Run `./pocketlab cards` first and replace `CARD` with the correct mounted path.
- **USB.** Confirm the model is TG4040, keep the card inside, use the bottom port and close USB Storage.
- **Source ZIP.** Extract into a new folder. Keep your old `miniapps/` projects or copy them across without overwriting other work.
- **Git.** The updater runs `git pull --ff-only` first. It stops if you’ve edited tracked files. Your local projects under `miniapps/` stay in place.

Open PocketLAB once after the update to complete its startup check. A USB update can restart a running copy automatically. If installation was interrupted or the app won’t open, use [PocketLAB recovery](TROUBLESHOOTING.md#recover-pocketlab).

## Check the installation on the Brick

Turn on the Brick and open **Apps → PocketLAB**. A fresh install shows **ESP32 detector** and **Starfall**. Existing mini apps should still appear after an update. Launch Starfall with **A** to try the display, buttons and sound. See the [device guide](DEVICE.md) for controls.

## First app

Leave the card in the Brick for app development. **Setup.command** manages the card. **Studio.command** creates apps over USB.

1. Open PocketLAB on the Brick. Close USB Storage and plug the computer into the bottom USB-C port.
2. From the matching 2.0 source folder, run `./pocketlab doctor --usb`. Look for **OK** beside `usb` and `controller`. Check that Python is at least 3.12.
3. Double-click **Studio.command** on a Mac or run `./pocketlab studio --usb`. Keep the window open during the first compiler download.
4. On the Brick, wait for **STUDIO CONNECTED** or press **Start** in the library. [Choose a starter](../README.md#create-from-the-brick) and press **A** to build and open it.

You can also skip the picker. With the library open and Studio stopped, run `./pocketlab create "Study Timer" --kit timer --usb`. The SDK prints the new project’s path. See [how to edit and update it](../SDK.md#edit-an-existing-app).

## New card

Use an **empty FAT32 card**. A working stock card already has the files it needs. Skip this section for an ordinary installation or update.

Choose **Prepare new FAT32 card** in guided setup, or confirm the empty card’s mounted path with `./pocketlab cards` and run the following commands.

```sh
./pocketlab prepare-card --sd CARD --new-card
./pocketlab doctor --sd CARD
```

Setup downloads and verifies the official TrimUI SD base, then copies about 1.6 GiB across 16,000 files. The download is about 400 MiB and is cached for later runs. A slow card can take an hour. Keep it connected through copying and verification.

Eject the card, insert it into the powered-off Brick and [check the installation](#check-the-installation-on-the-brick). You can also add `--eject` to `prepare-card` if you plan to skip the separate check in the reader.

### Resume an interrupted copy

Keep the hidden `.pocketlab-preparing` folder. Reconnect the **same card**. Select **Resume card preparation** or run `./pocketlab setup --sd CARD`. The installer checks completed files and continues where it stopped.

For an older or manual partial copy without a preparation record, use `./pocketlab prepare-card --sd CARD --resume` explicitly. If a file differs from the pinned base, the installer reports its path and keeps the existing file.

### Format and then prepare a new card

**Formatting erases the entire selected disk.** This is only for a new or disposable card you explicitly want to erase. Never format a card to fix a PocketLAB installation.

On macOS, choose **f. Format a new card** in guided setup for a walkthrough. For a manual plan, run `diskutil list external physical`, identify the external card by its size and identity, then run `./pocketlab format-card --disk /dev/diskN` with its whole-disk identifier. A mounted volume path is not a disk identifier.

The first command only shows a plan. Check the exact disk, FAT32/MBR layout and confirmation token. Only if you choose to erase that specific disk, repeat the command with `--confirm-erasure THE_DISPLAYED_TOKEN`. The tool checks the disk identity again before erasing it. Get a new plan if the device changes.

On Linux, use your disk utility to format the chosen empty card as FAT32 with an MBR partition table. Mount it and use its Linux path.

After manual formatting on either platform, find the newly mounted card and [prepare it](#new-card) to install the stock files and PocketLAB. The interactive macOS menu combines formatting and preparation.
