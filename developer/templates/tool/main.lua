-- MY TOOL. A counter that keeps its number.
-- Change anything and save: it starts again by itself.
-- The screen is 800 x 480, and 0, 0 is the top left corner.
-- Everything you can use is in GUIDE.md.

-- 1. YOUR NUMBERS ---------------------------------------------------
-- the easiest things to change
local STEPS = { 1, 5, 10 }

-- 2. WHAT THE TOOL REMEMBERS ----------------------------------------
local n, step = 0, STEPS[1]

function Start()                     -- once, when the tool is opened
  n = floor(tonumber(load() or "0") or 0)
end

local function set(v)
  n = v
  tone(500, 700, 40, 0, .25)
  save(tostring(n))                  -- still there the next time
end

-- 3. DRAWING AND BUTTONS --------------------------------------------
-- the whole screen, for every picture
function Frame(dt)
  cls(BG)
  title("My Tool")

  rrect(28, 96, 744, 220, 30, ROW)
  mid(n, 400, 206, 60, TXT)

  -- button(x, y, width, height, text, color, text color, text size, roundness) is true once, when it was tapped
  if button(28, 336, 200, 110, "\u{2013}", COR, INK, 60, 30) then set(n - step) end
  if button(572, 336, 200, 110, "+", GRN, INK, 60, 30) then set(n + step) end
  for i, s in ipairs(STEPS) do
    if button(248 + (i - 1) * 102, 336, 94, 50, "x" .. s, step == s and AMB or ROW, step == s and INK or TXT) then step = s end
  end
  if button(248, 396, 304, 50, "Start at zero", TAU) then set(0) end
end
