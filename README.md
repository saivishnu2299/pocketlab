# PocketLAB for TrimUI Brick Pro

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/images/pocketlab-logo-white.svg">
  <img src="docs/images/pocketlab-logo-graphite.svg" alt="PocketLAB" width="420">
</picture>

**Create mini apps for your Brick Pro with your coding agent.**

https://github.com/user-attachments/assets/e625868c-07b0-4663-82e4-37cf9e3c5940

PocketLAB 2.0 lets you pick a starter on your Brick Pro, customize it on your computer and take it with you. Make a beat, fly through moving gates or build a timer that works exactly the way you want. Once installed, all five starters work unplugged.

| Your library | Create with Studio |
| --- | --- |
| ![The PocketLAB library with ESP32 detector selected and Starfall beside it](docs/images/library.png) | ![The five starters in Studio with a preview of the Pulse sequencer](docs/images/create.png) |

[Set up your Brick](#set-up-yourself) · [Upgrade from 1.x](#update-pocketlab) · [Make your first app](#make-your-own-app) · [Get help](docs/TROUBLESHOOTING.md)

## Set up yourself

You need a **TrimUI Brick Pro (TG4040)** running **TrimUI’s stock OS**. PocketLAB opens from the stock Apps menu. It leaves the firmware and games alone. Custom firmware is unsupported.

### Choose a download

Use the 2.0 source folder if you already have it. For published versions, choose a matching download on [GitHub Releases](https://github.com/saivishnu2299/pocketlab/releases).

| I want to… | Download |
| --- | --- |
| Make apps with Studio or a coding agent | **Source ZIP**. Includes the PocketLAB SDK, Studio and the ready-to-use Brick app. |
| Just try the included apps | **Device ZIP**. Includes the Brick app and its guide. |

You only need one download. A [repository checkout](https://github.com/saivishnu2299/pocketlab) also includes the SDK and Brick app. If you started with the device ZIP, you can get the SDK later.

### First install on a working card

1. Power off the Brick, put its microSD card in your computer and open it. You should see `Apps` and `Roms`. For an empty card, follow [new card setup](docs/INSTALL.md#new-card).
2. **If the card already contains `Apps/PocketLab`, [use the updater](#update-pocketlab).** Replacing that folder by hand can erase apps and saves.
3. Extract your download. Find `PocketLab` in `runtime/Apps/` in the source ZIP or `Apps/` in the device ZIP. Copy that **one folder** into the card’s existing `Apps` folder.
4. Eject the card, put it back in the powered-off Brick, then turn it on and open **Apps → PocketLAB**.

A fresh library contains **Starfall**, an offline space shooter, and **ESP32 detector**, a USB board inspector. Press **A** to open an app, **Y** to switch views or **X** to see details and pin a favorite. [All controls](docs/DEVICE.md)

Prefer to leave the card in the Brick? See [USB installation](docs/INSTALL.md#first-installation-over-usb).

### Set up with your coding agent

<details>
<summary>Copy a setup prompt for an agent running on your computer</summary>

Put the working card in your computer’s card reader first.

```text
Set up PocketLAB on my TrimUI Brick Pro. Get the project from https://github.com/saivishnu2299/pocketlab and follow the setup steps in AGENTS.md and skills/pocketlab-device/SKILL.md. Explain any steps I need to do myself. Check which card is the Brick's before writing to it. On a working card, install or update only Apps/PocketLab and preserve my apps and saves. Ask before preparing a blank card. Do not format or erase anything. Verify the install and let me know when I can put the card back in the Brick and open Apps > PocketLAB.
```

</details>

## Make your own app

**Studio runs on your computer. You choose what to build on the Brick.** You can try all five starters without writing code or setting up an AI account.

For Studio, use the source folder on macOS or Linux with [Python 3.12+ and ADB](docs/INSTALL.md#computer-prerequisites). The first build downloads the compiler. Apple Silicon Macs have been tested. See [compatibility](docs/COMPATIBILITY.md) for other computers, including Windows.

### Create from the Brick

1. **Connect the Brick.** Leave the card inside the Brick. Close **USB Storage**, open **Apps → PocketLAB** and connect a data cable to the **bottom USB-C port**. The rear **HOST** port is for accessories.
2. **Start Studio.** On a Mac, double-click **Studio.command**. On macOS or Linux, you can also run `./pocketlab studio --usb` from the project folder. Leave the window open.
3. **Choose on the Brick.** If the library is still open, press **Start** to see **Pick a starting point**. Browse with the D-pad. Press **A** to create, install and open the selected app.
4. **Take it with you.** Once the app opens, try its controls. Press **B** to return to the library. Stop Studio with **Ctrl+C** on your computer, unplug the cable and reopen the app on the Brick.

| Starter | Try this first |
| --- | --- |
| **Pulse** · drum machine | Press **X** to play. Move with the D-pad and tap **A** to toggle a beat. |
| **Orbit** · arcade game | Tap **A** to fly through the gaps. |
| **Afterglow** · light painting | Bend the ribbon with the D-pad and press **A** to change colors. |
| **Focus** · timer | Set the duration with the D-pad, then press **A** to start or pause. |
| **Counter** · tally | Press **A** to add one and **X** to subtract one. |

### Make it yours

Studio prints the new project’s folder under `miniapps/` on your computer. Open that folder in your coding agent. For example, after creating **Pulse**, try this request.

```text
Edit this Pulse project. Let me switch between two drum patterns with
the shoulder buttons. Show which pattern is playing and save both when
I exit. Keep the same app ID. Follow the PocketLAB SDK guide, test the
change and send the update to my connected Brick.
```

**Keep a separate backup of your projects.** PocketLAB excludes them from Git and public releases. The Brick keeps its installed apps and saves on the card.

<details>
<summary>Have a different idea? Ask your coding agent to build it from scratch.</summary>

Open the PocketLAB source folder in your coding agent and describe what you want. For example, try this with the Brick connected and Studio stopped.

```text
Build a two-player scorekeeper for my Brick Pro using the PocketLAB SDK.
Give each player a large score. Use L and R to award points, X to undo
and B to save and exit. Create a new project with an unused ID, test it
and send it to my connected Brick.
```

</details>

[Edit or remix an app](SDK.md#edit-an-existing-app) · [Restore a build](SDK.md#updates-and-recovery) · [Install optional agent skills](SDK.md#agent-skills)

## Update PocketLAB

Use the [update instructions](docs/INSTALL.md#update-pocketlab) for your download or Git checkout. The updater keeps installed mini apps and saves. Open PocketLAB once after updating to finish the startup check.

## Help and links

- [Installation](docs/INSTALL.md) · [Troubleshooting](docs/TROUBLESHOOTING.md) · [What’s been tested](docs/VALIDATION.md)
- [What’s new](CHANGELOG.md) · [Contributing](CONTRIBUTING.md) · [Report an issue](https://github.com/saivishnu2299/pocketlab/issues) · [Report a security concern](SECURITY.md)
- [Project page](https://www.sainathkrishnamurthy.com/work/pocketlab/) · [Original announcement](https://opuslabs.substack.com/p/i-built-pocketlab-to-vibe-code-my)

An open source project by [OpusLABS](https://www.sainathkrishnamurthy.com/opuslabs/). Independent of TrimUI.

© 2026 PocketLAB contributors · [MIT License](LICENSE) · [Third-party notices](THIRD_PARTY.md)
