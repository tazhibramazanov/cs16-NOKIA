**My Telegram:** https://t.me/+Sv9SXkgUTrM3ZDNi

> ⚠️ **IMPORTANT REQUIREMENT:** 
You can just download the zip in my Telegram, and that’s iTo build this project, you **MUST** have the **Symbian OS SDK for Nokia (E52, E72, and other S60 3rd Edition devices)** installed on your PC.

## CS 1.6 Nokia — Version 1.3 Relea
sed!

**Version 1.3 is out now!** Available via the github and [Telegram channel](https://t.me/+Sv9SXkgUTrM3ZDNi).

**What's new in v1.3:**
* **New Game Modes:** Terminator and Hostage Rescue.
* **New Maps:** Expanded map pool including `cs_italy`, `de_cbble`, and `cs_office`.
* **Mod Support:** Direct loading from the `mods` folder.

A custom engine bringing **Counter-Strike 1.6** to Nokia Symbian smartphones (tested on the Nokia E52) and Windows PCs.

**English** · [Русская версия](README_RU.md)

## Compatibility

| Phones | Status |
|---|---|
| **Symbian S60 3rd Ed.** (E52, E71, E72, E63, N95, etc.) | ✅ Supported (`.sisx` / `.jar`) |
| **Symbian S60 5th Ed. & Symbian^3/Anna/Belle** (N97, E7, etc.) | ✅ Supported (with keyboard) |
| Touch-only (5800, N8, etc.) | ⚠️ Boots (no touch controls yet) |
| Series 40 / Asha | ❌ Inadequate memory (5 MB app size) |
| Basic phones (105, 3310, etc.) | ❌ No Java support |

> *Note: Repository contains engine code only. Game assets (maps, models, sounds) from Counter-Strike 1.6 are required to build.*

## How to Build (2 Steps)

1. **Download:** Get the project via **Code → Download ZIP** and extract it.
2. **Compile:** Run `start.bat` and wait 2–5 minutes. The script auto-locates CS 1.6 files (or prompts for them), downloads dependencies, converts assets, and outputs build files to **`КС 1.6 НОКИЯ`** on your desktop (`CS16_E52.sisx`, `CS16_E52.jar`, and PC `CS16_E52_PC.exe`).

## Installation & Features

* **Nokia E52:** Transfer `CS16_E52.sisx` via USB/Bluetooth (~6 MB) and install.
* **Key Features:** Software 3D renderer, bot navigation, multiple modes (Original, Deathmatch, Zombie, Terminator, Hostage Rescue), global/LAN multiplayer via MQTT, voice chat, and dual English/Russian language support.
* **Controls:** Default keymap uses `2/8/4/6` for movement, `5`/joystick for firing, `1`/`3` for jump/crouch, and `#` for the buy menu (all remappable in Settings).

*For full technical specifications, offline build instructions without Steam, and default key mappings, please refer to the repository documentation.*

