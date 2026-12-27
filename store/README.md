# App Store for hands OS

Everything the App Store on the board shows comes from this folder.

**To add or update an app, use [handsDeveloper](../developer/README.md).** It has the templates, plays the app like the board does, checks it and publishes it here. The [guide with pictures](https://showaibbinnasir.github.io/hands-OS/make.html) shows every step.

- `apps/<id>/` is one app: `app.txt`, `main.lua`, `icon.png`, `cover.jpg`, `shot1.jpg`, `shot2.jpg` and the pictures it uses.
- `dist/` is what boards download: the list, the icons, screenshots and packages. GitHub makes it (`.github/workflows/store.yml`) after checking what changed. Don't edit it by hand.

An app that doesn't meet the requirements is refused there, and the store stays as it was. A published version never changes: every change to the code needs a higher `version`.

What an app can use: [the guide](../developer/templates/GUIDE.md). Icons: [Phosphor](https://phosphoricons.com) (MIT). The apps and their drawings are original.
