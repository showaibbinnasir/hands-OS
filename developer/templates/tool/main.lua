-- A counter with saved numbers. A small, complete tool to start from: change anything.
local n, step = 0, 1

function Start()
  n = floor(tonumber(load() or "0") or 0)
end

local function set(v)
  n = v
  tone(500, 700, 40, 0, .25)
  save(tostring(n))
end

function Frame(dt)
  cls(BG)
  title("My Tool")

  rrect(28, 96, 744, 220, 30, ROW)
  mid(n, 400, 206, 60, TXT)

  if button(28, 336, 200, 110, "\u{2013}", COR, INK, 60, 30) then set(n - step) end
  if button(572, 336, 200, 110, "+", GRN, INK, 60, 30) then set(n + step) end
  for i, s in ipairs { 1, 5, 10 } do
    if button(248 + (i - 1) * 102, 336, 94, 50, "x" .. s, step == s and AMB or ROW, step == s and INK or TXT) then step = s end
  end
  if button(248, 396, 304, 50, "Start at zero", TAU) then set(0) end
end
