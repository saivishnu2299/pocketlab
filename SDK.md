# PocketLAB SDK

Build native apps for the TrimUI Brick Pro on your computer. Send them over USB, then use them on the Brick without the cable.

[Install PocketLAB](docs/INSTALL.md) · [First app with Studio](README.md#create-from-the-brick) · [Project files](#app-contract) · [USB commands](#direct-usb-development) · [Troubleshooting](docs/TROUBLESHOOTING.md)

## Create a project

Use the full source folder on macOS or Linux and [Python 3.12+](docs/INSTALL.md#computer-prerequisites). Run commands from the folder containing `pocketlab` and `AGENTS.md`. The first build downloads the compiler. Later builds can use the local cache.

For USB commands, install ADB, leave the card inside the Brick and connect a data cable to the **bottom USB-C port**. Close **USB Storage** and open **Apps → PocketLAB**. Run `./pocketlab doctor --usb` to check the connection.

### Studio and project commands

Choose **one** way to start. These examples use the Focus timer.

| Goal | Command | Result |
| --- | --- | --- |
| Choose on the Brick | `./pocketlab studio --usb` | Pick **Focus** and press **A**. Studio builds and opens it. |
| Name it first | `./pocketlab create "Study Timer" --kit timer --usb` | The computer creates a new project, sends it and opens it. |
| Work locally first | `./pocketlab new miniapps/study-timer --name "Study Timer" --kit timer` | Creates editable source only. No Brick required. |

On macOS, **Studio.command** starts the same Studio session. **Ctrl+C** ends it. Studio accepts a starter ID from the current USB session, and its connection expires after about 25 seconds without an update.

| Starter | Pulse | Orbit | Afterglow | Focus | Counter |
| --- | --- | --- | --- | --- | --- |
| `--kit` value | `pulse` | `orbit` | `canvas` | `timer` | `counter` |

Without `--kit`, `create` starts with Pulse and `new` starts with Counter.

**Keep the project path printed by the SDK.** Studio and `create` choose an unused ID by checking local projects, installed apps and saved data. For example, a second Study Timer might become `miniapps/study-timer-2`. The local-only `new` command checks the destination folder on your computer. Check the Brick for an ID conflict before deploying it.

## Edit an existing app

Open the folder the SDK printed. Change `app.c` for behavior, `app.json` for the library entry and `cover.bmp` for the thumbnail. Use the same folder name to keep the app’s identity and saves.

For example, ask your agent to add a five-minute break after each study session. Then replace `miniapps/study-timer` in the commands below with the actual project path.

1. **Preview the first screen locally** with `./pocketlab preview miniapps/study-timer build/timer.png`. Use a new PNG filename each time. This optional step needs the [desktop preview tools](docs/INSTALL.md#computer-prerequisites) and the starter’s `POCKETLAB_PREVIEW` hook. It runs a temporary copy of your project and leaves the Brick and ARM executable alone.
2. **Build, send and open** with `./pocketlab run miniapps/study-timer --usb`. This updates the installed app with that ID. To rebuild on every save, use `./pocketlab watch miniapps/study-timer --usb` instead. **Ctrl+C** stops watching and leaves the app running.
3. **Test on the Brick.** Try each physical control, check legibility and sound, and test any accessory. Return to the library, unplug the cable and reopen the app to check its saved state.

To experiment separately, use `./pocketlab remix miniapps/study-timer miniapps/break-timer`. This copies local source and artwork under a new ID. The original project and saves stay in place. Check the new ID on the Brick before deploying it.

### Where your work lives

| Location | Contents |
| --- | --- |
| Computer, `miniapps/ID/` | Editable project. You can also keep projects outside the SDK folder. |
| Card, `Apps/PocketLab/apps/ID/` | Installed package, replaced on update |
| Card, `Apps/PocketLab/data/ID/` | Persistent state for that ID |

Git ignores local projects under `miniapps/`. Keep your own backups. Public release archives exclude personal projects, captures and app data.

## Direct USB development

Use a folder path for **PATH** and the folder name alone for **ID**. For example, `miniapps/study-timer` is a path and `study-timer` is its ID. If more than one ADB device is attached, add `--serial DEVICE_ID`.

| Command | What it does |
| --- | --- |
| `./pocketlab build-app PATH` | Build for the Brick without installing |
| `./pocketlab deploy-app PATH --usb` | Send an already-built ARM64 package and open it |
| `./pocketlab focus ID --usb` | Select its cover in the library |
| `./pocketlab open ID --usb` | Launch the installed app |
| `./pocketlab library --usb` | Close the active app and return to the library |
| `./pocketlab status --usb` | Show the running app, process ID, session and readiness |
| `./pocketlab logs --usb` | Read recent launcher messages |
| `./pocketlab history ID --usb` | List retained builds that have checksum manifests |
| `./pocketlab restore ID REVISION --usb` | Verify, install and open a retained build |

### Updates and recovery

Each upload goes to a separate folder. The SDK can reuse unchanged files of at least 64 KiB on the Brick and verifies the complete package with SHA-256 before switching builds. Keep credentials outside the project. USB uploads skip `.git`, `.env`, `.env.*`, `build/` and `data/`.

If a new build fails its startup check, PocketLAB attempts to restore the previous package. To choose a revision manually, use the full identifier from `history`. **Restore changes the installed build only.** Local source and saves stay at their current versions, so back up saves before testing older code that expects a different format.

Details counts all retained builds. A manual or older installation may lack a checksum manifest. Such a backup stays on the card and is omitted from `history` because the SDK cannot verify it.

For a failed PocketLAB update, follow [library recovery](docs/TROUBLESHOOTING.md#recover-pocketlab). For upgrading the SDK and Brick app together, see [Update PocketLAB](docs/INSTALL.md#update-pocketlab).

### Opt-in diagnostics

On the Brick, press **Select** in the library. Highlight **Development capture** and press **A**. Capture turns off when PocketLAB exits. Use a new output filename for each export.

| Goal | Command |
| --- | --- |
| Save one display frame | `./pocketlab capture build/frame.png --usb` |
| Export a starter’s recent timing and button data | `./pocketlab trace ID build/frames.csv --usb` |

A moving frame can tear during capture. To record a trace, enable capture **before** opening a starter and exit it normally. The starter saves up to 600 samples in its data folder. The columns are elapsed SDL milliseconds and a button mask. Bits 0–7 represent left, right, up, down, A, X, Y and Start. Keep captures and traces private.

## App contract

The project folder’s name is the app ID. For example, `miniapps/study-timer/` gives the app the ID `study-timer`. Keep it stable so updates can find the same saves. Use 1–48 lowercase letters, digits or hyphens, starting with a letter. Reserved IDs are `esp32`, `starfall`, `art`, `control` and `updates`. The library supports up to 126 installed mini apps plus the two built-ins.

**Upgrading a 1.x project named `art`, `control` or `updates`?** These names overlap PocketLAB’s own data folders. Keep a backup of the original project and card. Use `./pocketlab remix PATH NEW_PATH` to copy the source to an unused ID. The copy starts with separate saves. If you need the old state, copy only the files your app created after checking its save code. Leave the original shared directory in place.

### Manifest

A minimal `app.json` looks like this.

```json
{
  "name": "Study Timer",
  "description": "Alternate study sessions with short breaks.",
  "ready": "file"
}
```

Keep `app.json` under 4096 bytes. Use printable ASCII strings without embedded quotes or backslashes. The name can have up to 90 characters and the description up to 240.

| Optional fields | What they control |
| --- | --- |
| `category`, `summary` | Label and short line on the cover |
| `controls`, `needs`, `version` | Instructions, requirements and version in Details |
| `accent`, `type` | Six hex digits without #, such as `94EBCD`. Use `"type": "italic"` for a slanted title. |
| `preview` | Kit ID for an animated illustration when there is no full-screen artwork. Remove it when the starter no longer represents the app. |
| `anchor` | Horizontal center of a wide thumbnail crop, from `"1"` to `"100"` percent |

### Library artwork

- **`cover.bmp`** appears in the thumbnail strip. Use a square illustration or center the subject in a 480×192 image. The SDK generates a missing cover offline and preserves existing artwork. The shell draws a fallback if it cannot load the file.
- **`hero.bmp`** fills the 1024×768 screen. Put the subject on the right. Leave the left 420 pixels and bottom 230 pixels clear for the title, controls and strip. PocketLAB adds its own text and shading.

Use uncompressed 24-bit or 32-bit BMP up to 1024×768 and 4 MiB. The loader also accepts 32-bit bitfield BMP.

To personalize one device, place artwork under `Apps/PocketLab/data/art/ID/hero.bmp`. Packaged hero art takes priority. Display fields in an optional `info.json` beside the local image override matching manifest fields. Pins, view and selection live in `data/library.ini`.

### Launch, save and exit

PocketLAB releases its display, audio and input devices before launching an external app. It starts `launch.sh` in the app directory. The standard launcher runs the compiled executable.

```sh
#!/bin/sh
cd "$(dirname "$0")" || exit 1
exec ./app
```

1. Include `app.h`, declare `"ready": "file"` and call `pocketlab_ready()` after the first usable frame is presented with `SDL_RenderPresent`. The shell allows eight seconds. For legacy apps without that declaration, acknowledgement only means the process survived 0.8 seconds.
2. Save in `POCKETLAB_APP_DATA`. Checkpoint important data during use. Write a temporary file, flush and sync it, then rename it over the previous save.
3. Handle **B**, **Menu** or **Home** to return. On SIGTERM or SIGINT, set a `volatile sig_atomic_t` flag. Let the main loop save, close devices, release SDL resources and exit with status 0. A USB stop request allows three seconds before a forced stop.

| Environment variable | Meaning |
| --- | --- |
| `POCKETLAB_ROOT` | Absolute installation directory |
| `POCKETLAB_APP_DATA` | Writable folder for this app’s saves |
| `POCKETLAB_WIDTH`, `POCKETLAB_HEIGHT` | Logical display size, 1024×768 |
| `POCKETLAB_READY_FILE`, `POCKETLAB_SESSION` | File and launch identifier used by the readiness helper |
| `POCKETLAB_CAPTURE` | `1` for a capture-enabled launch, otherwise `0` |

PocketLAB runs native code without a sandbox. Only build, preview and install projects you trust. The controller exchanges files through existing ADB using unique request tokens. It opens no network listener. A computer with root ADB access already has access to these files.

### Controller conventions

The SDK uses raw SDL joystick indices on the TG4040. B = 0, A = 1, Y = 2, X = 3, L = 4, R = 5, Select = 6, Start = 7, Menu = 8 and Home = 15. The D-pad uses the hat. The stick uses axes 0 and 1. These indices differ from Linux evdev codes. Apply a dead zone and handle disconnects.

### Optional C helpers

- `src/ui.h` provides SDL2 drawing, Barlow and IBM Plex typography, wrapping and truncation.
- `src/usb.h` provides passive USB inventory through `usb_scan(NULL, &snapshot)` using Linux sysfs or macOS IOKit. It never opens a serial port. Use connection identity to handle hot-plugging instead of assuming a fixed port.
- `esp_probe` can reset a board. Offer an explicit on-screen confirmation, keep it off the render thread and never flash firmware. USB bridge identity alone cannot identify a microcontroller. Other peripherals need a supported driver and an agreed protocol.

## Starter app build

The SDK combines `templates/kits/runtime.c` and the chosen starter into editable `app.c`. The separate `templates/native-app/app.c` example demonstrates passive USB inventory. Add more C files or headers as needed. The builder compiles C files outside hidden, `build` and `data` directories, plus the SDK’s drawing and USB helpers.

The first build verifies downloads of Zig 0.14.1 and SDL 2.26.1. To prepare them in advance, run `./pocketlab setup --sdk`. Later builds can use `build/toolchain/` offline. The target is `aarch64-linux.4.9-gnu.2.17`. The generated SDL import library stays on the computer. Apps link to the Brick’s stock SDL2. The builder checks dependencies and GLIBC requirements before replacing `PATH/app` atomically.

To try a live desktop build, substitute your folder for `miniapps/study-timer` below.

```sh
./pocketlab build-app miniapps/study-timer --host
mkdir -p build/example-data
POCKETLAB_ROOT="$PWD" POCKETLAB_APP_DATA="$PWD/build/example-data" miniapps/study-timer/app
```

**The host build replaces the executable in your project.** Use `run` to rebuild for ARM64 before deploying. For a single frame without replacing the executable, use `preview`.

Other languages need their own compatible ARM64 output and launcher. The Brick package includes no Python, Node, Lua, browser or AI runtime. Keep remote services optional and handle network loss.

## Agent skills

A local agent can read [device setup](skills/pocketlab-device/SKILL.md) and [mini-app development](skills/pocketlab-miniapp/SKILL.md) directly. To make the skills available outside the project, run the command for your agent from the SDK folder.

<details>
<summary>Link the skills for Codex or Claude Code</summary>

For Codex, run

```sh
mkdir -p ~/.agents/skills
ln -s "$PWD/skills/pocketlab-device" "$PWD/skills/pocketlab-miniapp" ~/.agents/skills/
```

For Claude Code, run

```sh
mkdir -p ~/.claude/skills
ln -s "$PWD/skills/pocketlab-device" "$PWD/skills/pocketlab-miniapp" ~/.claude/skills/
```

Start a new agent session. The links follow changes in this checkout. Recreate them if you move the folder.

</details>
