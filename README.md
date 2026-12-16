 my Telegram  https://t.me/cs16nokia CS 1.6 Nokia — Version 1.2 (BIGFPS) Update Preview
Here is what’s coming in the next major update (v1.2 BIGFPS):
1. Symbian C++ Port (30–40 FPS): The game is moving to native Symbian C++, boosting performance to a stable 30–40 FPS.
2. 7 New Maps: Seven brand-new maps will be added to the rotation.
3. 2 New Game Modes: Play in two new modes — Terminator and Hostage Rescue.
4. Proper Mod Support (mods folder): Mods will no longer need to be built as separate standalone apps. You will be able to load custom mods directly from the mods folder.
5. New Languages: Added support for French, German, Japanese, Vietnamese, and more.
6. License Protection: A license file will be introduced so unauthorized standalone builds cannot be created without permission, while keeping modding open through the mods folder.


A custom engine that runs **Counter-Strike 1.6** on button **Nokia Symbian smartphones** (built and tested on a Nokia E52) and on Windows PCs.

**English** · [Русская версия](README_RU.md)

## Which Nokia phones it runs on

The game adapts to the screen by itself: it stretches the picture to fill the display and switches to landscape on wide screens.

| Phones | Works? |
|---|---|
| **Symbian S60 3rd Edition** with keypads: E52, E55, E71, E72, E63, E66, E75, E5, N95, N82, N78, N79, N86, 6120, 6220, 6710, 5730, E51 and others | ✅ yes (`.sisx` or `.jar`) |
| Button **Series 40 / Asha** phones (6300, C2, C3, 2700, 5310, etc.) | ❌ no — not enough memory, the game is 5 MB |
| Basic phones (105, 106, 110, 3310) | ❌ no — they can't run Java |

The more powerful the phone, the smoother the game. On weak models set graphics to "Minimum" and resolution to "Auto" in the settings.

> The `res/` folder contains ready converted maps, models, sounds and textures. `start.bat` builds without Steam; a Counter-Strike 1.6 folder is only needed if you want to reconvert resources from scratch.

## How to build (2 steps)

1. **Download the project:** green **Code → Download ZIP** button, then unzip it.
2. **Run `start.bat`** ("BUILD") and wait 2–5 minutes.

The builder does everything by itself:
- finds CS 1.6: in Steam, next to the project, or by searching all drives (the path is remembered); if it can't find it, it asks;
- downloads everything that is missing: Python libraries, Java, the compiler;
- converts maps, models and sounds into the phone format;
- builds the game and creates your personal signing key.

The finished files appear **on your desktop in the folder "КС 1.6 НОКИЯ"** — at the end the builder prints its full path and opens it:

| File | What it is |
|---|---|
| `CS16_E52.sisx` | native Symbian C++ installer for S60 3rd FP2 (E52, E72, ...) |
| `CS16_E52_UNIVERSAL.sisx` | universal native Symbian C++ for S60 3rd / FP1 / FP2; no Java wrapper |
| `CS16_E52.jar` | separate pure-Java fallback for MIDP 2.0 / CLDC 1.1 button phones |
| `CS16_E52.jad` | Java descriptor for `CS16_E52.jar` |
| `CS16_E52_PC.exe` | PC version — a single file with Java inside |
| `CS16_E52_RELEASE.zip` | complete release archive; `mods/README.txt` included |

**You need the CS 1.6 folder with the `cstrike` and `valve` subfolders.** In Steam it is `...\steamapps\common\Half-Life`. It can be anywhere — the builder finds it by itself. You can also give the path manually: drag the folder onto `start.bat`.

If Python is not installed, `start.bat` tries to install it. If that fails, install Python 3 from [python.org](https://www.python.org/downloads/), tick **"Add python.exe to PATH"**, and run `start.bat` again.

On Linux and macOS: `python3 build.py /path/to/cs16` (JDK 11+ required; the `.exe` is not built there).

## Installing on a Nokia E52

Copy `CS16_E52.sisx` to the phone (USB, Bluetooth or a memory card) and open it. The game needs about 6 MB; a memory card is not required.

## Features

- Software 3D renderer (BSP, z-buffer, lighting), maps **de_dust2**, **de_dust**, **de_train**
- Real 3D player and first-person weapon models with animations
- Bots with map navigation and difficulty levels
- Modes: **Original** (bomb, rounds, buy menu), **Deathmatch**, **Zombie** (three zombie types: Runner, Brute, Walker)
- Multiplayer:
  - worldwide — without your own server (through free public MQTT brokers) or through your own server;
  - **worldwide game list**, just like LAN: host name, number of players (e.g. `3/10`), mode, map and score (`T 2:1 CT`) or the round number in Zombie. Pick any game from the list, press "Quick game", or create your own — it instantly shows up in everyone's list;
  - LAN (Wi-Fi) — no address to type;
  - empty slots are filled with bots; a joining player takes a bot's place;
  - players with English and Russian games can play together;
  - walkie-talkie voice chat: hold the key and talk (up to 6 seconds), release — the others hear you. On Nokia it's the green call key, on PC — `K`.
- **Two languages: English and Russian** (Settings → Language). The game starts in English
- Menus in the style of the original CS 1.6, graphics: Minimum / Medium / High / Maximum
- **Nokia FR and DLSS** — frame generation and dynamic resolution for weak phones (targets 10/15/20/25/30 FPS)
- **Native 40 FPS (no FR/DLSS)** — honest **40 real rendered frames per second**, no Nokia FR frame generation, no DLSS/upscaling. Selecting it turns Nokia FR/DLSS `0` / OFF and uses a **25 ms** frame period. Weak CPUs are helped inside rendering, not by fake frames: coarser texture steps, simplified/flat sky, reduced draw distance (~900), fewer effects; full rendered resolution is used. The same mode exists in C++ Symbian and Java.
- Portrait (240×320) and landscape screens on the phone, every key can be remapped
- PC version: keyboard and mouse, a single `.exe` with built-in Java

## Phone controls (default)

| Key | Action |
|---|---|
| 2 / 8 / 4 / 6 | move |
| joystick | look |
| 5 / joystick center | fire |
| 1 | jump |
| 3 | crouch |
| 7 | reload |
| 0 | defuse / use |
| 9 | next weapon |
| * | scope / silencer |
| # | buy |

All keys can be remapped: Settings → Keys.

## Multiplayer

By default ("Server: auto") the game finds opponents by itself through free public MQTT brokers — nothing to set up. "Find a game worldwide" shows the list of all open games. You


## Build without Steam

The `res/` folder already contains all converted maps, models, sounds and UI files, so `start.bat` / `python build.py` **does not need Steam or a Counter-Strike installation** — you can just run the build and copy `CS16_E52.sisx` to the Nokia. If `res/` is incomplete, the builder accepts **any** folder containing `cstrike/` and `valve/` (`python build.py "path"`), or searches the whole system automatically. The saved path is stored in `_cache/game_path.txt` / `_cache/gamedir`.


## v1.4 - device support

The package is built with the S60 3rd Edition FP2 SDK (Nokia E52 class).
The Java version runs on any MIDP 2.0 / CLDC 1.1 device from the list in
`config/devices.txt` (S60 3rd FP1 and FP2 button phones).

Screen resolutions are detected at runtime: 240x320 portrait and 320x240
landscape (QWERTY). Low-Memory mode is available for 64 MB RAM phones.

`start.bat` provides an interactive menu: SDK setup, E52 build,
multi-device build for button phones. Proprietary Nokia SDKs are
not bundled; if you have a licensed portable copy, put its URL in
`sdk_url.txt` next to `start.bat` and option [1] will download and unpack it.

A native Symbian C++ binary is built for S60 3rd FP2. `CS16_E52_UNIVERSAL.sisx`
is also **native Symbian C++** (no Java wrapper) and lists all three button-phone
S60 3rd targets:

- `0x101F7961` — S60 3rd Edition, Symbian 9.1 (N73, N93)
- `0x102032BE` — S60 3rd FP1, Symbian 9.2 (N95, N95 8GB, N82, N81, 6120c, 5320, E90)
- `0x102752AE` — S60 3rd FP2, Symbian 9.3 (E52, E72, C5)

The universal package contains `cs16e52.exe`, `cs16e52.rsc`,
`cs16e52_reg.rsc`, and `data\cs16\*`. Early Symbian 9.1/9.2 support needs a
real **Nokia S60 3rd Edition MR/FP1 SDK (`S60_3rd_FP1`), ARMv5/GCCE** in
`C:\S60\devices\S60_3rd_FP1`, not merely an FP2 SDK. `start.bat` checks
`sdk_url_fp1.txt` for an optional licensed download URL. Ready FP1 build files:
`src/symbian/fp1/bld.inf`, `CS16_E52_FP1.mmp`, `CS16_E52_UNIVERSAL.pkg`.

### Hybrid GPU + CPU renderer (universal FP1 build)

The universal native build can use **OpenGL ES 1.1 / PowerVR MBX** on phones such
as the N95, N95 8GB, N82 and N93. `libGLES_CM.dll` is loaded dynamically at
runtime (`RLibrary`), and an EGL pbuffer context is created. There is **no static
GLES DLL import**, so a phone without the library still starts normally.

- GPU: BSP world geometry, brush-model walls, model meshes and their textures.
- CPU: game logic, physics, hitboxes, bots, audio, particles, HUD and DSA blit.
- If the DLL is missing or EGL/GLES initialization fails, the game automatically
  uses the fast software CPU renderer (N73, 6120c, E52 and similar).
- Graphics settings show the active path: `Render: GPU + CPU (GLES)` or
  `Render: CPU`. Auto mode selects GLES only when initialization succeeds.

The hybrid renderer is compiled into both native builds; FP1 is where GLES is
expected to be active. No rendered frame is faked or generated.

### Native 40 FPS in both native builds and the Java version

`Native 40 FPS (no FR/DLSS)` is compiled into `CS16_E52.sisx` (FP2),
`CS16_E52_UNIVERSAL.sisx` (FP1) and `CS16_E52.jar`. It sets a 25 ms frame
period, disables Nokia FR and DLSS, avoids frame generation and render-resolution
upscaling, and keeps 40 real rendered frames. FP2/E52-class builds keep high
draw distance (~1600) for maximum visibility; FP1/weak-CPU builds reduce it to
~900 only when needed.

Plain `CS16_E52.jar` + `CS16_E52.jad` (MIDP 2.0 / CLDC 1.1) are separate pure
Java fallbacks. They are not embedded inside `CS16_E52_UNIVERSAL.sisx`.


## Performance on weak phones

Frame-rate targets are 10/15/20/25/30 FPS (Nokia FR and DLSS). If the
measured real frame rate stays below 12 FPS, the game switches to an
automatic economy mode: frame generation is turned off, the resolution is
no longer lowered, texture stepping is coarser and distant models are
culled. This keeps the picture readable instead of making it blurry.
