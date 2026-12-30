# handsDeveloper

Make apps for [hands OS](https://github.com/showaibbinnasir/hands-OS), play them exactly as the board does, and publish them in the App Store.

**[Download for Windows](https://github.com/showaibbinnasir/hands-OS/releases?q=handsDeveloper)**: take `handsDeveloper-Setup` from the newest handsDeveloper release. It updates itself after that. Windows may say it doesn't know the publisher: choose *More info*, then *Run anyway*.

**New here?** Read the [guide with pictures](https://showaibbinnasir.github.io/hands-OS/make.html), and take the [starter game](https://showaibbinnasir.github.io/hands-OS/files/hands-OS-starter-game.zip).

1. **New app** gives you a small game or tool that already runs. Or drop in a folder, a `.zip`, a `.lua` or a `.hap`. A `README.md` fills in the details.
2. Change `main.lua`. The preview starts again whenever you save. [Guide](templates/GUIDE.md)
3. **Checks** plays the app for two and a half minutes of board time and looks at logo, screenshots and details.
4. **Publish** sends it to `store/apps/` here. GitHub runs the same checks, packs it, and the boards see it a few minutes later.

**A new version?** Press **Update** on your app and drop the new folder or zip. It keeps its place, name and description in the store, and the version goes up. Boards that have the app offer the update.

**Share** sends songs, pictures, videos and other files to a board on the same Wi-Fi. Videos and special photos (HEIC, AVIF, RAW) are converted first. It needs hands OS 1.8.0 or newer, with Share open on the board.

## How it is built

| | |
|---|---|
| `core/` | packages, README reading and the requirements. The app and GitHub use the same files |
| `core/engine.js` | the board's app engine, compiled to WebAssembly. Source in `engine/` |
| `tools/store.mjs` | checks and packs the store. Run by `.github/workflows/store.yml` |
| `share.js` | finds boards and sends files, as written down in [SHARE.md](SHARE.md) |
| `convert.js` | turns videos and photos into kinds the board opens |
| `main.js`, `github.js`, `ui/` | the desktop app (Electron) |

`npm install`, `npm start` to run it, `npm test` for the tests.

**Releasing:** raise `version` in `package.json`, add the news on top of `CHANGES.md`, push. `.github/workflows/developer.yml` tests it, builds the installer, starts it once on Windows and publishes the release `developer-v...`. Installed copies find it by themselves. These releases are never marked as *latest*, because boards look for their own update there.

The app comes with [FFmpeg](https://ffmpeg.org) as a separate, unchanged program under the GPL version 3 (built by [ffmpeg-static](https://github.com/eugeneware/ffmpeg-static), where its source is linked too), and with [libheif](https://github.com/strukturag/libheif) through [libheif-js](https://github.com/catdad-experiments/libheif-js) (LGPL version 3).

Uses [Lua](https://www.lua.org) (MIT), [LVGL](https://lvgl.io) fonts code (MIT), [stb_image](https://github.com/nothings/stb), [Phosphor Icons](https://phosphoricons.com) (MIT), [Figtree](https://github.com/erikdkennedy/figtree) (OFL), [Electron](https://www.electronjs.org) (MIT).
