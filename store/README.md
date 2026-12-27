# App Store for hands OS

Everything the App Store on the board shows comes from this folder. The board reads `dist/index.tsv`, and downloads an app from `dist/packages/` when someone installs it.

## Add or change an app

1. Make a folder in `apps/` with `app.txt` and `main.lua` (look at `apps/timer/` for an example).
2. Changed an app that is already in the store? Raise `version` in its `app.txt`. Boards that have it then show **Update**.
3. Run `python3 make.py` (needs Python with Pillow, and `npm install @phosphor-icons/web` for the icons).
4. Pictures for the app's page: `dist/shots/<id>-1.jpg` and `-2.jpg`, 480x288. Run `make.py` again after adding them.
5. Commit and push. Boards see it within a few minutes.

`app.txt`: `id` (2-13 small letters or digits), `name`, `line`, `version`, `kind` (`game` or `tool`), `api` (1), `maker`, `c1` and `c2` (colors), `icon` (a name from phosphoricons.com), `kit=yes` to use the helpers in `lib/kit.lua`, `about`.

## What an app can use

Apps are written in Lua 5.4. The screen is 800x480. hands OS puts its own Back button in the top left corner (84x84), draws it on top, and closes an app that breaks or doesn't answer for 4 seconds. Colors are `0xRRGGBB`, `a` is 0 to 1 and can be left out.

| | |
|---|---|
| `start()` `frame(dt)` | you write these. `frame` runs for every picture and draws all of it |
| `down(x,y)` `move(x,y)` `up(x,y)` | you write these: the first finger |
| `back()` | you write it if you want: return `true` to stay in the app |
| `touches()` | x, y of every finger, up to 5 |
| `cls(c)` `rect(x,y,w,h,c,a)` `rrect(x,y,w,h,r,c,a)` `grad(x,y,w,h,c1,c2)` | areas |
| `circle(x,y,r,c,a)` `ring(x,y,r,thick,c,a)` `line(x0,y0,x1,y1,thick,c,a)` `tri(x0,y0,x1,y1,x2,y2,c,a)` | shapes |
| `text(s,x,y,size,c,"left"/"center"/"right",a)` `textw(s,size)` | sizes 12 to 60 |
| `image("file.png")` `draw(img,x,y,tint,a)` `sprite(img,count,index,x,y,tint,a)` | pictures from the app's folder |
| `grab()` `paste()` | keep a copy of the picture and bring it back |
| `tone(f0,f1,ms,noise,volume)` | sound |
| `save(text)` `load()` | up to 4000 characters, kept on the board |
| `now()` `night()` `print()` `quit()` | milliseconds, dark look?, log, leave |

`math`, `string` and `table` are there. Files, the network and other apps are out of reach.

Icons: [Phosphor](https://phosphoricons.com) (MIT). The apps and their drawings are original.
