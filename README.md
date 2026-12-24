# hands OS

A touch interface for the Waveshare ESP32-P4-WIFI6-Touch-LCD-4.3. Project by Haider × Showaib.

![Home screen](docs/home.png)

![Music player](docs/player.png)

| Pull-down panel | Wi-Fi keyboard |
| --- | --- |
| ![Panel](docs/panel.png) | ![Keyboard](docs/wifi.png) |

## What works

- Start-up animation, home screen with a preview of each app, pull-down panel with brightness
- Settings: Wi-Fi, Bluetooth Low Energy, display options, version and updates
- Updates over Wi-Fi from this repository's releases

- Music: plays MP3 files from built-in storage and a FAT32 memory card, with covers, a sound halo, seeking, shuffle and repeat, and a card in the pull-down panel

Photos, Weather and Games are placeholders for now.

## Build and flash

Needs ESP-IDF 6.1.1. Open the folder in VS Code with the ESP-IDF extension and press the flame button, or run:

```
idf.py set-target esp32p4
idf.py -p COM4 flash monitor
```

Only chip revision 3.0 or newer is supported.

## Songs

Put MP3 files anywhere on a FAT32 memory card and insert it, even while the board is running. Sound comes out of the speaker connector on the board.

To keep a few songs on the board itself (about 10 MB), make a folder called `music` next to `main`, put them in it, then build and flash over USB. The folder is ignored by git. Don't publish songs you don't have the rights to.

Version 1.2.0 changed the storage layout, so built-in songs need one flash over USB. The memory card works after an ordinary update too.

## Releasing an update

1. Change the code and raise `OS_VERSION` in `main/plat.h`.
2. Build, flash over USB and test it on a board.
3. Commit and push.
4. On GitHub, open **Actions > Firmware > Run workflow**, write one short line about what is new, and run it. GitHub builds the code and publishes the release.

GitHub makes its own build, with the same ESP-IDF and library versions (`dependencies.lock`) as the tested one. To publish the exact file you tested instead, use `python3 tools/release.py`.

Boards check shortly after connecting to Wi-Fi and then every 6 hours. They show a message when there is a newer version, and nothing is installed until someone taps **Download and install**. You can also check by hand in Settings > Version.

A new version goes into the second of two slots. If it crashes before it has been running for about 15 seconds, the board goes back to the old one at the next start.

## Folders

| Folder | What is in it |
| --- | --- |
| `main/ui` | Screens, animations, keyboard |
| `main/net_wifi.c`, `net_bt.c`, `plat_sys.c` | Wi-Fi, Bluetooth, clock, storage, updates |
| `main/media`, `plat_music.c` | Finding and decoding songs, covers, speaker and memory card |
| `main/plat.h` | The line between the screens and the hardware, and the version number |
| `tools/sim` | Runs the screens on a Linux PC and saves pictures (needs LVGL 9.5.0 cloned into `lvgl/`, then `python3 gen.py && ninja && mkdir -p out && ./sim s1.txt`) |
| `tools/art` | Makes the backgrounds, fonts and icons |

## Credits

Icons: [Phosphor Icons](https://phosphoricons.com) (MIT). MP3 decoding: [minimp3](https://github.com/lieff/minimp3) (CC0). Pictures: [stb_image](https://github.com/nothings/stb) (public domain). Font: [Figtree](https://github.com/erikdkennedy/figtree) (OFL). Their licences are in `licenses/`. Built with [LVGL](https://lvgl.io) and ESP-IDF.
