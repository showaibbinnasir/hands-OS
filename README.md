# hands OS

A small operating system with a touch interface for the **Waveshare ESP32-P4-WIFI6-Touch-LCD-4.3**: games, music, weather, robotics for beginners, a remote control and an App Store that everyone can publish to. hands OS is a collaboration of [Showaib](https://github.com/showaibbinnasir) and [Ali Haider Ontor](https://github.com/Haider-Ontor), who made the seven built-in games.

**[Install it from your browser](https://showaibbinnasir.github.io/hands-OS/)** · **[Make a game](https://showaibbinnasir.github.io/hands-OS/make.html)** · [Releases](https://github.com/showaibbinnasir/hands-OS/releases)

![Home screen](docs/home.png)

- [What it can do](#what-it-can-do)
- [The seven games](#the-seven-games)
- [Install it on a board](#install-it-on-a-board)
- [Make a game or tool](#make-a-game-or-tool)
- [PC apps](#pc-apps)
- [The board](#the-board)
- [How it works](#how-it-works)
- [Build and flash](#build-and-flash)
- [Releasing an update](#releasing-an-update)
- [Folders](#folders)
- [The makers](#the-makers)
- [Credits](#credits)

## What it can do

| App | What it does |
| --- | --- |
| **Home** | A row of apps with a preview of each. Pull down from the top for Wi-Fi, Bluetooth, night mode, brightness, volume and the song that plays |
| **App Store** | Games and tools from the [`store`](store/README.md) folder here. Installs on the board or a memory card, shows the free space of both, tells you when an app has an update, updates one or all, and removes |
| **Games** | [Seven built-in games](#the-seven-games): Iron Bastion, Touch Cricket, Brawlers '87, Starfall, Hollowroot, Chess and Tic-Tac-Toe. Games from the store line up next to them. Music keeps playing underneath, and saves survive updates |
| **RoboStart** | First steps in robotics, without code. Pick an LED, servo, ultrasonic sensor or button, see on a 3D model of this very board where each wire goes, and try it right away |
| **Remote** | Design a controller by dragging buttons, a joystick, sliders or a number pad onto the screen, and teach it the signals of a real infrared remote |
| **Music** | MP3 files from the board or a FAT32 memory card, with covers, a sound halo, seeking, shuffle and repeat |
| **Videos** | Full-screen player with sound: skip, repeat, shuffle, drag to any place. Plays AVI files with Motion JPEG. [Share](#share) turns MP4, MOV, MKV and nearly every other video into that while sending it |
| **Weather** | A living scene that follows the forecast, with sounds made on the board. Hourly and daily, up to six places, °C or °F |
| **Agents** | Shows what an AI agent on your PC wants to do, and lets you answer from the board. Needs [hands Agents](#pc-apps) on a Windows PC |
| **Files** | Looks through the board and a memory card. Opens pictures (JPG, PNG, WebP, GIF, BMP, TIFF, SVG, TGA, PSD, ICO, QOI and more, large ones too), videos, text and songs, renames and deletes, several at once if you like |
| **Share** | Receives songs, pictures and other files from [handsDeveloper](#pc-apps) over Wi-Fi. The board asks where to save them: memory card or board |
| **Settings** | Wi-Fi, Bluetooth Low Energy, day and night, accent colour, version and updates |

### App Store

![App Store](docs/store.png)

| One app | What is installed | Games |
| --- | --- | --- |
| ![App](docs/store_app.png) | ![My apps](docs/store_mine.png) | ![Games](docs/games.png) |

### RoboStart

The model turns under your finger and marks which pins are free, in use, or needed by the board. The board looks for wires by itself and warns about a wrong hole. GND and power pins can't be sensed, so those steps are confirmed by hand. **All pins** explains every one of the 40 pins.

| Pick a part | Wire it | Try it |
| --- | --- | --- |
| ![Parts](docs/robostart_parts.png) | ![Wiring](docs/robostart_wiring.png) | ![LED](docs/robostart_led.png) |

### Music and weather

| Player | On the home screen | Pull-down panel |
| --- | --- | --- |
| ![Player](docs/player.png) | ![Home](docs/music_home.png) | ![Panel](docs/panel.png) |
| **Sun** | **Rain** | **Night, with the real moon** |
| ![Sun](docs/weather_sun.png) | ![Rain](docs/weather_rain.png) | ![Night](docs/weather_night.png) |

### Remote, Agents and Files

| Remote | Agents | Files |
| --- | --- | --- |
| ![Remote](docs/remote.png) | ![Agents](site/public/pics/agents.webp) | ![Files](docs/files.png) |

Infrared needs a receiver on GPIO 30 and a sender on GPIO 29. Controllers for RF, Bluetooth and Wi-Fi can be designed and tried on the screen; sending comes later.

## The seven games

All of them are made by **[Ali Haider Ontor](https://github.com/Haider-Ontor)**, written from scratch in C for this board. The code is in [ESP32-P4-4.3-Touch-Gaming](https://github.com/Haider-Ontor/ESP32-P4-4.3-Touch-Gaming).

| Iron Bastion | Touch Cricket | Brawlers '87 |
| --- | --- | --- |
| ![Iron Bastion](site/public/pics/game_tower.webp) | ![Touch Cricket](site/public/pics/game_cricket.webp) | ![Brawlers '87](site/public/pics/game_brawlers.webp) |
| Tower defence. Build turrets along the road and stop the monsters, 62 levels | Bat, bowl and set your own field. 15 national teams, 1 to 50 overs | A fighter in the style of the old arcades, 14 opponents. Play as Haider or Showaib |
| **Starfall** | **Hollowroot** | **Chess** |
| ![Starfall](site/public/pics/game_starfall.webp) | ![Hollowroot](site/public/pics/game_hollowroot.webp) | ![Chess](site/public/pics/game_chess.webp) |
| Space shooter. Five sectors, each with a boss at the end | Gather by day, build a house, and get through the night in an old jungle | Six levels, from easy to master |
| **Tic-Tac-Toe** | | |
| ![Tic-Tac-Toe](site/public/pics/game_ttt.webp) | | |
| Against the board, or two players on one screen | | |

## Install it on a board

You need the board, its USB cable and a computer with Chrome, Edge or Firefox (151 or newer).

1. Open **[showaibbinnasir.github.io/hands-OS](https://showaibbinnasir.github.io/hands-OS/)**.
2. Put the cable into the port marked **USB TO UART**, and close programs that use the board, like VS Code or hands Agents.
3. Press **Connect**, pick the board in the list, then press **Install**.

The page checks the board before it writes anything. If hands OS is already there, it offers **Repair**, which keeps songs, apps, settings and Wi-Fi.

After that, updates come over Wi-Fi: **Settings > Version**.

## Make a game or tool

Apps are written in [Lua](https://www.lua.org), a small and simple language. Start from a file that already runs:

**[Starter game](https://showaibbinnasir.github.io/hands-OS/files/hands-OS-starter-game.zip)** · **[Starter tool](https://showaibbinnasir.github.io/hands-OS/files/hands-OS-starter-tool.zip)** · [Try it in the browser](https://showaibbinnasir.github.io/hands-OS/make.html#try) · [Guide with pictures](https://showaibbinnasir.github.io/hands-OS/make.html)

| 1. Drag the starter into handsDeveloper | 2. Change `main.lua`, save, play |
| --- | --- |
| ![Drag](site/public/pics/pc_drag.webp) | ![Play](site/public/pics/pc_changed.webp) |
| **3. Fill in the store page** | **4. Run the checks** |
| ![Store page](site/public/pics/pc_page.webp) | ![Checks](site/public/pics/pc_checked.webp) |
| **5. Publish** | **6. Install it on a board** |
| ![Publish](site/public/pics/pc_live.webp) | ![On the board](docs/store_app.png) |

A whole app can be this short:

```lua
local x, y = 400, 240

function Frame(dt)                -- for every picture
  cls(BG)
  title("My app")
  circle(x, y, 40, AMB)
end

function Down(px, py) x, y = px, py end
function Move(px, py) x, y = px, py end
```

| File | What it is for |
| --- | --- |
| `main.lua` | The app |
| `README.md` | Name, short line and description. handsDeveloper reads them |
| `logo.png` | A square logo. Optional, handsDeveloper can make one |
| `screenshot1.png`, `screenshot2.png` | Optional, handsDeveloper can take them |

**What the store asks for:** it survives two and a half minutes of random tapping in dark and light mode, Back always leaves it, at least 15 pictures a second, less than 5 MB of memory and 2 MB in size, a name, a short line, a description, a logo and two screenshots. Only publish what you made or may share. handsDeveloper checks this, and GitHub checks it again.

Apps from other people arrive as a request. The owner of the store gets a notification, plays the app on the Requests page of handsDeveloper and accepts or declines it there. The maker sees Pending until then. All functions are in the [guide](developer/templates/GUIDE.md).

### Videos

| All videos | The player |
| --- | --- |
| ![Videos](docs/videos.png) | ![Player](docs/video.png) |

### Share

Open Share on the board, open **Share** in handsDeveloper on a PC in the same Wi-Fi, drop the files. The board can only be found while the app is open, and nothing is saved before someone says yes on its screen. Everything goes into the folder `Received`. Videos, HEIC, AVIF and camera RAW photos are turned into the right kind on the PC first; long films arrive in parts of half an hour. Files travel without encryption, so use a Wi-Fi that you trust. [How the two talk to each other](developer/SHARE.md)

| Ready | Where to? | On the way |
| --- | --- | --- |
| ![Ready](docs/share.png) | ![Question](docs/share_ask.png) | ![Progress](docs/share_get.png) |

## PC apps

| | |
| --- | --- |
| **[handsDeveloper](developer/README.md)** | For Windows. Plays apps exactly as the board does, checks them and publishes them. Sends files to the board with Share. Updates itself. [Download](https://github.com/showaibbinnasir/hands-OS/releases?q=handsDeveloper) |
| **hands Agents** | For Windows, needs Python 3. Lets the board answer Claude Code and GitHub Copilot over the USB cable. No answer on the board never means yes. [Download](https://showaibbinnasir.github.io/hands-OS/files/hands-Agents.zip), source in [`tools/agents`](tools/agents) |

## The board

| | |
| --- | --- |
| Board | Waveshare ESP32-P4-WIFI6-Touch-LCD-4.3, with or without the camera |
| Chip | ESP32-P4, revision 3.0 or newer. An ESP32-C6 on the board does Wi-Fi and Bluetooth |
| Screen | 4.3 inch, 800 x 480 as hands OS uses it, touch |
| Flash | 32 MB |
| Memory card | FAT32. Cards of more than 32 GB usually have to be formatted as FAT32 first |
| Sound | Speaker connector on the board |

## How it works

```mermaid
flowchart TD
  A["Screens: home, store, RoboStart, music, weather (LVGL)"] --> P["main/plat.h: the line between screens and hardware"]
  G["Built-in games (C)"] --> P
  L["Apps from the store (Lua engine)"] --> P
  P --> H["Display, touch, sound, Wi-Fi, Bluetooth, storage, pins (ESP-IDF)"]
```

- **Screens never touch the hardware directly.** Everything goes through `main/plat.h`, so the same screens also run on a PC, where they are tested and photographed (`tools/sim`).
- **Apps from the store are kept apart.** They get a drawing area, touch, sound and one saved text. They have no files, no internet and no pins. An app that uses too much memory or stops answering is closed, and hands OS goes on.
- **One engine everywhere.** The board, handsDeveloper, the website and the checks on GitHub all run the same app engine. For the PC and the browser it is compiled to WebAssembly.
- **Downloads are checked.** Every package has a fingerprint in the store's list, and a damaged one isn't installed.
- **Updates have a way back.** A new version goes into the second of two slots. If it crashes in its first seconds, the board goes back to the old one.

How the 32 MB of flash are used:

| Part | Size | |
| --- | --- | --- |
| Start-up part, layout, settings | 320 KB | Settings, Wi-Fi, saved games |
| Slot 1 and slot 2 | 10 MB each | Two copies of hands OS, for safe updates |
| Storage | 11 MB | Songs, pictures and installed apps |

## Build and flash

Needs ESP-IDF 6.1.1. Open the folder in VS Code with the ESP-IDF extension and press the flame button, or run:

```
idf.py set-target esp32p4
idf.py -p COM4 flash monitor
```

Only chip revision 3.0 or newer is supported.

## Songs

Put MP3 files anywhere on a FAT32 memory card and insert it, even while the board is running. Sound comes out of the speaker connector on the board.

To keep a few songs, pictures or text files on the board itself (about 10 MB), make a folder called `music` next to `main`, put them in it, then build and flash over USB. That writes the storage anew, apps installed on the board included. Once the files are on the board, put a file called `on_board.txt` into the folder: from then on the storage is left alone. Updates over Wi-Fi never touch it. The folder is ignored by git. Don't publish songs you don't have the rights to.

Version 1.2.0 changed the storage layout, so built-in songs need one flash over USB. The memory card works after an ordinary update too.

## Wiring parts

The pins stay off until **Start** is tapped, and go off again when you leave. Connect GND first and power last. An LED needs a resistor (220 to 330 ohm). The Echo pin of an HC-SR04 gives 5 volts, so it needs two resistors (1k from Echo to GPIO 4, 2k from GPIO 4 to GND). Use one small servo at a time, and drive motors through a motor driver, never straight from a pin.

The pins used are: LED 5, servo 2, ultrasonic 3 (Trig) and 4 (Echo), button 21.

## The built-in games

The files in `main/games` come from [ESP32-P4-4.3-Touch-Gaming](https://github.com/Haider-Ontor/ESP32-P4-4.3-Touch-Gaming). To bring in a newer version, clone that repository and run:

```
python3 tools/games/import_games.py <the clone> main/games
```

Change the games there, not here: the next import replaces these files. A new game also needs a line in `main/games/games.c` and `games.lf`, and a picture from `tools/games/gen_games.py`.

## Releasing an update

1. Change the code and raise `OS_VERSION` in `main/plat.h`.
2. Build, flash over USB and test it on a board.
3. Commit and push.
4. On GitHub, open **Actions > Firmware > Run workflow**, write one short line about what is new, and run it. GitHub builds the code and publishes the release.

GitHub makes its own build, with the same ESP-IDF and library versions (`dependencies.lock`) as the tested one. To publish the exact file you tested instead, use `python3 tools/release.py`.

Boards check shortly after connecting to Wi-Fi and then every 6 hours. They show a message when there is a newer version, and nothing is installed until someone taps **Download and install**. You can also check by hand in Settings > Version.

An update file may be at most 5,963,776 bytes. A bigger one would go past 16 MB of flash in the second slot, and boards would refuse it. The release stops by itself in that case.

A new version goes into the second of two slots. If it crashes before it has been running for about 15 seconds, the board goes back to the old one at the next start.

## The website

`site` holds the pages, `node build.mjs` builds them. `.github/workflows/site.yml` publishes them after every change and every release, together with the files that the installer writes, the starters and hands Agents.

## Folders

| Folder | What is in it |
| --- | --- |
| `main/ui` | Screens, animations, keyboard |
| `main/net_wifi.c`, `net_bt.c`, `plat_sys.c` | Wi-Fi, Bluetooth, clock, storage, updates |
| `main/media`, `plat_music.c` | Finding and decoding songs, covers, speaker and memory card |
| `main/weather`, `plat_weather.c` | The weather scene, forecast reader and sounds |
| `main/files`, `ui/ui_files.c` | The file manager |
| `main/robo`, `plat_robo.c`, `ui/ui_robo.c` | RoboStart: the small 3D engine, noticing wires, running the parts |
| `main/games`, `plat_games.c` | The games, and what gives them the screen, touch, sound and saves |
| `developer` | [handsDeveloper](developer/README.md), the Windows app for making and publishing apps |
| `site` | The [website](https://showaibbinnasir.github.io/hands-OS/): installer, guide and downloads |
| `main/apps`, `main/lua` | The engine for downloaded apps, and the store on the board |
| `main/remote`, `plat_remote.c` | The Remote app |
| `main/video`, `plat_video.c` | Reading and playing videos |
| `main/pics`, `main/webp` | Opening pictures of every kind |
| `main/share`, `plat_share.c` | Share: receives files from a PC |
| `main/agents`, `plat_agents.c` | The Agents app |
| `store` | The [App Store](store/README.md): its apps, and the packages boards download |
| `tools/games` | Brings in newer versions of the games, and plays them on a Linux PC |
| `main/plat.h` | The line between the screens and the hardware, and the version number |
| `tools/agents` | The Windows helper for the Agents app |
| `tools/sim` | Runs the screens on a Linux PC and saves pictures (needs LVGL 9.5.0 cloned into `lvgl/`, then `python3 gen.py && ninja && mkdir -p out && ./sim s1.txt`) |
| `tools/art` | Makes the backgrounds, fonts, icons and the 3D board (`board.glb`, `gen_robo.py`) |

## The makers

| [Showaib](https://github.com/showaibbinnasir) | [Ali Haider Ontor](https://github.com/Haider-Ontor) |
| --- | --- |
| <img src="site/public/pics/by_showaib.webp" width="160" alt="Showaib as a fighter in Brawlers '87"> | <img src="site/public/pics/by_haider.webp" width="160" alt="Haider as a fighter in Brawlers '87"> |
| hands OS, the App Store and the PC apps | All seven built-in games |

The pictures are their fighters in Brawlers '87.

## Credits

Games: [ESP32-P4-4.3-Touch-Gaming](https://github.com/Haider-Ontor/ESP32-P4-4.3-Touch-Gaming) by Haider-Ontor (MIT). Icons: [Phosphor Icons](https://phosphoricons.com) (MIT). WebP: [libwebp](https://chromium.googlesource.com/webm/libwebp) (BSD). SVG: [nanosvg](https://github.com/memononen/nanosvg) (zlib). MP3 decoding: [minimp3](https://github.com/lieff/minimp3) (CC0). Pictures: [stb_image](https://github.com/nothings/stb) (public domain). Weather data: [Open-Meteo](https://open-meteo.com) (CC BY 4.0, free for non-commercial use). Weather icons: [Meteocons](https://github.com/basmilius/weather-icons) by Bas Milius (MIT). Font: [Figtree](https://github.com/erikdkennedy/figtree) (OFL). Their licences are in `licenses/`. Built with [LVGL](https://lvgl.io) and ESP-IDF.
