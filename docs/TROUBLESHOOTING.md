# Troubleshooting PocketLAB

Use the **source ZIP or Git checkout** on your computer. Open a terminal in the folder containing `pocketlab` and `AGENTS.md`. Replace `CARD` with the mounted path from `./pocketlab cards`, and `ID` with the app ID shown in **X → Details**.

| What are you checking? | Run |
| --- | --- |
| Computer and bundled Brick app | `./pocketlab doctor` |
| Card in a reader | `./pocketlab doctor --sd CARD` |
| Brick connected by USB | `./pocketlab doctor --usb` |

Read the first **FIX** line and its suggested action. A **WARN** line can describe a limitation even when the check succeeds. For automation, add `--json`. Failed checks return a nonzero exit status.

## Studio and USB

### The Brick says “Connect your computer”

1. Leave the card in the Brick. Wake it, close **USB Storage** and open **Apps → PocketLAB**.
2. Use a data cable in the **bottom USB-C port**. A charging cable can power the Brick without connecting it. The rear **HOST** port is for accessories.
3. Run `adb devices`. Look for one entry marked `device`. If none appears, try another data cable or port. On Linux, check USB permissions. With multiple devices, add `--serial DEVICE_ID` to your USB commands.
4. Run `./pocketlab doctor --usb`. Check for **OK** beside both `usb` and `controller`. If the controller is missing, open PocketLAB on the Brick. If it isn’t installed, follow [first installation](INSTALL.md).
5. Start **Studio.command** on a Mac or run `./pocketlab studio --usb`. Keep the window open. Press **Start** in the library to reopen the picker.

If you only see **Setup.command**, check that you have the full 2.0 source folder. If Studio asks for a newer version, [update PocketLAB on the Brick](INSTALL.md#update-pocketlab) too.

### Studio closes or the first build stalls

Check `python3 --version` and `adb version` in the terminal running Studio. Card setup accepts Python 3.9+. Building apps needs **Python 3.12+**. See [computer prerequisites](INSTALL.md#computer-prerequisites).

The first build downloads a compiler and SDL files. Use `./pocketlab setup --sdk` to prepare them separately. If a checksum fails, inspect the named download in the computer’s cache before retrying. The SD card needs no changes.

### The app didn’t open or the cable came loose

Check `./pocketlab status --usb` and `./pocketlab logs --usb` before trying again. The Brick may have opened the app even if the computer missed the reply.

- **Build failed.** The previous installed build stays in place. Fix the existing project, then run `./pocketlab run PATH --usb` with its folder path. Choosing the starter again creates a new project.
- **App failed during startup.** Declare `"ready": "file"` in `app.json` and call `pocketlab_ready()` after presenting the first usable frame. An update that misses the startup check normally rolls back to the previous build. See the [app contract](../SDK.md#app-contract).
- **App stopped responding.** Run `./pocketlab library --usb` to request a return to the library. Unsaved work may be lost.

### I want an earlier version of one mini app

Run `./pocketlab history ID --usb`. Copy the full revision you want, then run `./pocketlab restore ID REVISION --usb`. This opens a retained build on the Brick. Your computer’s source and the app’s current saves stay in place. Back up saves first if an older version may read them differently.

For a problem with PocketLAB itself, use [PocketLAB recovery](#recover-pocketlab).

## Card setup

| Symptom | What to do |
| --- | --- |
| PocketLAB is missing from Apps | Check that `Apps/PocketLab/launch.sh` exists on the card without an extra ZIP folder around it. Eject the card and start the Brick with the card inserted. |
| macOS says “Operation not permitted” or `cards` reports `unreadable` | In **System Settings → Privacy & Security → Files & Folders**, allow **Removable Volumes** for the terminal or agent app you used. Retry from that app. |
| The card is missing from the menu | Confirm that it appears in your file manager. Use **m** to enter the mounted path or follow [guided setup](INSTALL.md#working-card-in-a-reader). |
| An agent can’t use the interactive menu | Run `./pocketlab cards` and follow the `next` command for the correct card. Confirm before preparing a blank card. |
| A newly formatted card has no apps | Formatting only creates the filesystem. [Prepare the empty card](INSTALL.md#new-card) to add stock files and PocketLAB. |
| Stock copy stopped midway | Keep the hidden preparation folder and [resume on the same card](INSTALL.md#resume-an-interrupted-copy). |
| Verification passed but ejection failed | Close files on the card and eject it through your file manager. No reinstall is needed. |
| Another setup is running | Let it finish before retrying. If a USB installer lock persists, check recovery status before rebooting the Brick to clear the temporary lock. |

## Recover PocketLAB

**Never format a card to repair an installation.** If an update is waiting for a first launch, open PocketLAB on the Brick. The launcher checks startup and restores the previous version if the check fails.

For an interrupted update, use the recorded backup with **one** of these commands.

| Connection | Command |
| --- | --- |
| Card in a reader | `./pocketlab recover --sd CARD` |
| Brick over USB | `./pocketlab recover --usb` |

To select an older PocketLAB backup, use `./pocketlab backups --sd CARD` and then `./pocketlab recover --sd CARD --backup NAME`. Supply the exact token or older backup name shown in the list. Recovery preserves current mini apps and saves.

If the card is low on space, inspect the backup list first. After verifying the current installation, `./pocketlab backups --sd CARD --prune --keep 2` removes older eligible backups. It protects a pending recovery.

## Hardware and support

A USB board may appear without a serial port if its driver or USB mode is unavailable. See [ESP32 detector](DEVICE.md#esp32-detector) before attempting the optional chip check.

Launcher logs live in `Apps/PocketLab/data/pocketlab.log` and `pocketlab.previous.log`. When [reporting an issue](https://github.com/saivishnu2299/pocketlab/issues), include the PocketLAB version, Brick model and firmware, computer OS and the relevant error. Remove personal paths, device identifiers, credentials and app data. Keep card images, private projects and build caches local.
