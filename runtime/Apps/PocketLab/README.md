# PocketLAB 2.0 on the Brick Pro

Open **Apps → PocketLAB** on a TrimUI Brick Pro TG4040 running TrimUI’s stock OS. A fresh library contains **ESP32 detector** and **Starfall**. The five Studio starters appear in your library only after you create them.

## Find an app

| In the library | What happens |
| --- | --- |
| D-pad, stick or L/R | Move between apps |
| A | Open the selected app |
| Y | Switch between full-screen artwork and the compact index |
| X | See controls, requirements, app ID and available build information |
| X again in Details | Pin the app near the front of the library or unpin it |
| Start | Open Create |
| Select | Open settings, including the quick guide |
| B | Ask to exit PocketLAB. Press A to confirm or B to stay. |

PocketLAB remembers the selected app and view when you exit normally. To reduce motion, press **Select**, highlight **Motion** and press **A**. Press **B** to return.

## Create your first app

You’ll need the **PocketLAB SDK** on a Mac or Linux computer with Python 3.12+ and ADB. The SDK comes in the [source download](https://github.com/saivishnu2299/pocketlab/releases). You can keep using the card already in the Brick.

1. **On the Brick**, close **USB Storage** and open PocketLAB. Connect a data cable to the **bottom USB-C port**.
2. **On the computer**, double-click **Studio.command** on a Mac or run `./pocketlab studio --usb` from the SDK folder. Keep the window open. The first run needs internet to download the compiler.
3. **On the Brick**, look for **STUDIO CONNECTED**. If you’re in the library, press **Start**. Use the D-pad to see each preview. Press **B** to leave without creating anything.
4. **Press A to build and open** the selected starter. Keep the cable connected until the new app opens. The computer saves your editable project under `miniapps/` and prints its location.

| Starter | Controls |
| --- | --- |
| Pulse | **X** plays or pauses. Move with the D-pad. **A** toggles a note and **Y** changes tempo. |
| Orbit | Tap **A** to thrust. Tap again after a collision to retry. |
| Afterglow | D-pad bends the ribbon. **A** changes color, **X** changes shape and **Y** freezes motion. |
| Focus | While paused, left/right adjusts one minute and up/down adjusts five. **A** starts or pauses. **X** resets. |
| Counter | **A** adds one. **X** subtracts one. |

Press **B** to return to the library. On your computer, press **Ctrl+C** in the Studio window to disconnect. You can unplug the Brick and reopen the app. To change it later, edit the same project on your computer. Selecting a starter again creates a separate app.

## Starfall

Choose a difficulty with **L/R** on the title screen and press **A** to launch.

| During a flight | Action |
| --- | --- |
| D-pad or stick | Move |
| Hold A | Fire |
| X | Raise the shield for two seconds. It takes nine seconds to recharge. |
| Start, B or Menu | Pause |
| A or Start while paused | Resume |
| B while paused | End the flight and return to the library |
| A after game over | Try again |

Relaxed, Arcade and Expert have separate high scores. Scores save at game over, when ending a flight and on normal exit.

## ESP32 detector

Connect a board to the **rear HOST port** with a data cable. The detector refreshes automatically. Use **L/R** or the D-pad to switch boards. Press **Y** for help or **B** to return.

Passive discovery reads USB information without opening a serial port or resetting the board. A USB bridge alone cannot identify the chip behind it. If a board appears without a serial port, the stock OS may lack its driver.

To **check a chip**, press **A** to review the check. Press **B** to cancel or **A** again to proceed. Reading the chip identity can reset the board and may require BOOT/RESET. It never writes or erases flash. Compatibility varies by board.

## Install or update

For a first install, power off the Brick, move its working stock card to your computer and copy the device ZIP’s `Apps/PocketLab` folder into the card’s existing `Apps` folder. Eject the card and reinsert it before powering on.

**Already have PocketLAB?** Use the installer from the matching source download. Replacing the whole folder can erase apps and saves. Open PocketLAB after updating to finish the startup check. See `docs/INSTALL.md` and `docs/TROUBLESHOOTING.md` in the [full project](https://github.com/saivishnu2299/pocketlab).

## Data and removal

| What to back up | Where it lives |
| --- | --- |
| Editable projects | The computer’s `miniapps/` folder or your own project folder |
| Installed mini apps | `Apps/PocketLab/apps/` on the card |
| Saves, settings, pins and scores | `Apps/PocketLab/data/` on the card |

To remove PocketLAB, back up your projects and the card’s `Apps/PocketLab` folder. With the Brick powered off and the card in a reader, remove only `Apps/PocketLab`. Removing this folder also removes the installed mini apps and their saves.

## License and source code

© 2026 PocketLAB contributors. Licensed under the MIT License. See `LICENSE` and `THIRD_PARTY.md` in this folder. The matching source ZIP is distributed alongside the device ZIP. For a build installed from a checkout, use that same revision for its source.
