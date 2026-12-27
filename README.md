# hands OS

A touch interface for the Waveshare ESP32-P4-WIFI6-Touch-LCD-4.3. Project by Haider × Showaib.

![Home screen](docs/home.png)

![App Store](docs/store.png)

| One app | What is installed | Remote |
| --- | --- | --- |
| ![App](docs/store_app.png) | ![My apps](docs/store_mine.png) | ![Remote](docs/remote.png) |

![RoboStart](docs/robostart.png)

| Pick a part | Wire it | Try it |
| --- | --- | --- |
| ![Parts](docs/robostart_parts.png) | ![Wiring](docs/robostart_wiring.png) | ![LED](docs/robostart_led.png) |

![Games](docs/games.png)

![Weather, rain](docs/weather_rain.png)

| Clear and cloudy nights | Sunny days |
| --- | --- |
| ![Night](docs/weather_night.png) | ![Sun](docs/weather_sun.png) |

![Music player](docs/player.png)

| Music on the home screen | Pull-down panel | Wi-Fi keyboard |
| --- | --- | --- |
| ![Home](docs/music_home.png) | ![Panel](docs/panel.png) | ![Keyboard](docs/wifi.png) |

| Storage | Choosing files | Pictures |
| --- | --- | --- |
| ![Storage](docs/files.png) | ![Choosing](docs/files_select.png) | ![Pictures](docs/files_photo.png) |

## What works

- Start-up animation, home screen with a preview of each app, pull-down panel with brightness and volume
- Settings: Wi-Fi, Bluetooth Low Energy, display options, version and updates
- Updates over Wi-Fi from this repository's releases
- App Store: games and tools from the [`store`](store/README.md) folder here. Installs on the board or on the memory card, shows the free space of both, updates and removes. Installed games also appear in Games; those on a card come and go with it. Make your own with [handsDeveloper](developer/README.md)
- Remote: design a controller by dragging buttons, a joystick, sliders or a number pad onto the screen, and teach it the signals of a real infrared remote. RF, Bluetooth and Wi-Fi controllers can be designed and tried on the screen; sending comes later. Infrared needs a receiver on GPIO 30 and a sender on GPIO 29
- Agents: shows what an AI agent on your PC is doing and lets you answer it from the board, over the USB cable. Needs the helper in [`tools/agents`](tools/agents) on a Windows PC
- RoboStart, for beginners in robotics: pick a part (LED, servo, ultrasonic sensor or button), see on a 3D model of this very board where each wire goes, and try the part right away without writing code. The model turns under your finger and marks which pins are free, in use, or needed by the board. The board looks for wires by itself and warns about a wrong hole; GND and power pins can't be sensed, so those steps are confirmed by hand. **All pins** explains every one of the 40 pins
- Weather: a living scene that follows the forecast (a turning sun or moon with its real phase, drifting clouds, rain running down the glass, lightning, snow, fog), with matching sounds made on the board. Hourly and daily forecast, up to six places, °C or °F
- Games: seven games by [Haider-Ontor](https://github.com/Haider-Ontor/ESP32-P4-4.3-Touch-Gaming), started from the home screen: Iron Bastion, Touch Cricket, Brawlers '87, Starfall, Hollowroot, Chess and Tic-Tac-Toe. Music keeps playing underneath, and saves survive updates
- Music: plays MP3 files from built-in storage and a FAT32 memory card, with covers, a sound halo, seeking, shuffle and repeat, a card in the pull-down panel, and the cover and spectrum on the home screen
- Files: looks through the board's own storage and a FAT32 memory card, which appears as soon as it is put in. Opens folders, pictures (JPG, PNG, BMP), text and songs. Renames and deletes files and folders on both, several at once if you like, and makes folders on the card

Photos is a placeholder for now.

## Install it on a board

Open **[showaibbinnasir.github.io/hands-OS](https://showaibbinnasir.github.io/hands-OS/)** in Chrome, Edge or Firefox on a computer, connect the board to it with the port marked USB TO UART, and press Install. The same page repairs a board that doesn't start any more, without touching songs and apps. It also has the two PC apps, handsDeveloper and hands Agents. The page itself is in [`site`](site).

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

## Games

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
| `store` | The [App Store](store/README.md): its apps, and the packages boards download |
| `tools/games` | Brings in newer versions of the games, and plays them on a Linux PC |
| `main/plat.h` | The line between the screens and the hardware, and the version number |
| `tools/agents` | The Windows helper for the Agents app |
| `tools/sim` | Runs the screens on a Linux PC and saves pictures (needs LVGL 9.5.0 cloned into `lvgl/`, then `python3 gen.py && ninja && mkdir -p out && ./sim s1.txt`) |
| `tools/art` | Makes the backgrounds, fonts, icons and the 3D board (`board.glb`, `gen_robo.py`) |

## Credits

Games: [ESP32-P4-4.3-Touch-Gaming](https://github.com/Haider-Ontor/ESP32-P4-4.3-Touch-Gaming) by Haider-Ontor (MIT). Icons: [Phosphor Icons](https://phosphoricons.com) (MIT). MP3 decoding: [minimp3](https://github.com/lieff/minimp3) (CC0). Pictures: [stb_image](https://github.com/nothings/stb) (public domain). Weather data: [Open-Meteo](https://open-meteo.com) (CC BY 4.0, free for non-commercial use). Weather icons: [Meteocons](https://github.com/basmilius/weather-icons) by Bas Milius (MIT). Font: [Figtree](https://github.com/erikdkennedy/figtree) (OFL). Their licences are in `licenses/`. Built with [LVGL](https://lvgl.io) and ESP-IDF.
