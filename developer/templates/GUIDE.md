# Making an app for hands OS

An app is a folder with a file called `main.lua`. This page is all you need. You can also give it to an AI and ask for a game.

## The smallest app

```lua
local x, y = 400, 240

function Start()                 -- once, at the beginning
end

function Frame(dt)               -- for every picture. dt: seconds since the last one
  cls(BG)                        -- draw everything again, starting with an empty screen
  title("My app")
  circle(x, y, 40, AMB)
end

function Down(px, py) x, y = px, py end      -- a finger touches the screen
function Move(px, py) x, y = px, py end      -- it moves
function Up(px, py) end                      -- it lets go
```

- The screen is **800 x 480**. `0, 0` is the top left corner.
- hands OS draws its **Back button** in the top left corner, 84 x 84. Keep that corner free. You don't have to handle it.
- The language is **Lua 5.4** with `math`, `string` and `table`. There are no files, no internet and no other libraries.
- Colors are numbers like `0xFFAE00`. `a` is how solid something is, from 0 to 1. You can leave it out.

## Drawing

| Function | What it does |
|---|---|
| `cls(c)` | fills the screen |
| `rect(x, y, w, h, c, a)` | a box |
| `rrect(x, y, w, h, r, c, a)` | a box with round corners |
| `grad(x, y, w, h, c1, c2)` | a box that fades from top to bottom |
| `circle(x, y, r, c, a)` and `ring(x, y, r, thick, c, a)` | round things |
| `line(x0, y0, x1, y1, thick, c, a)` | a line with round ends |
| `tri(x0, y0, x1, y1, x2, y2, c, a)` | a triangle |
| `text(s, x, y, size, c, "left", a)` | text. Also `"center"` and `"right"`. Sizes: 12, 15, 17, 20, 22, 25, 28, 33, 40, 48, 60 |
| `textw(s, size)` | how wide a text is |
| `image("hero.png")` | loads a PNG or JPG from the app's folder. Do this once, in `Start` |
| `draw(img, x, y, tint, a)` | draws it. `tint` -1 keeps its own colors |
| `sprite(img, count, index, x, y, tint, a)` | one picture out of a strip, `index` starts at 0 |
| `grab()` and `paste()` | keep a copy of the screen, and bring it back. Good for backgrounds |

## Sound, saving, time

| Function | What it does |
|---|---|
| `tone(f0, f1, ms, noise, volume)` | a sound that slides from one pitch to another. `tone(600, 900, 80, 0, .3)` |
| `sound("jump.mp3")` | loads an MP3 or WAV from the app's folder. Do this once, in `Start`. Up to 70 seconds in all |
| `playsound(s, volume, loop)` | plays it over the tones, up to four at once. `volume` is 1 if you leave it out, `loop` is `true` to repeat |
| `stopsound(s)` | stops it. `stopsound()` stops all |
| `soundpos(s)` | seconds since it began, `nil` when it is not playing |
| `save(text)` and `load()` | one text of up to 4000 characters. `load()` is `nil` the first time |
| `now()` | milliseconds |
| `night()` | true when the board is in dark mode |
| `touches()` | x, y, x, y ... for up to five fingers |
| `print(...)` | shows a message under the preview in handsDeveloper |
| `quit()` | closes the app |

Recordings need hands OS 1.10.0. An older board has no `sound`, so ask first: `if sound then hit = sound("hit.mp3") end`, and later `if hit then playsound(hit) end`. Only use recordings that you made yourself or may share.

## Helpers from the kit

- Colors: `AMB CRM TAU BLU COR GRN INK`, and `BG ROW LINE TXT TX2` which follow dark and light mode.
- `button(x, y, w, h, "Text", color)` draws a button and is `true` once when it is pressed.
- `title("Name")` and `chip(788, value, "Label", color)` for the top line. `chip` gives back where the next one goes.
- `mid(s, x, y, size, c)` is text in the middle of a point.
- `result("Game over", "12 points", COR, new)` shows the card at the end and calls `new` for another round. While it is shown, `dt` is 0.
- `burst(x, y, color, count)` throws sparks, `sparks(dt)` draws them.
- `P.x P.y P.on` is the finger. Short names: `floor abs min max rnd sin cos pi`.
- `function Back()` may return `true` to stay in the app, for example to go from a game to its menu.

## What the store asks for

handsDeveloper checks all of this for you before you can publish:

- The app survives two and a half minutes of random tapping, in dark and light mode.
- Back always leaves it. It never stops answering for more than 4 seconds.
- At least 15 pictures a second on the board, less than 5 MB of memory, less than 2 MB in size.
- A name, a short line, a description, a logo and two screenshots.
- A higher version number for every update.

If it is slow: big areas cost the most. Draw the background once, `grab()` it, and start every picture with `paste()`.
