-- Bubble Pop: shoot bubbles, match three or more, clear the field.
local R, COLS, LAST = 18, 15, 11            -- bubble radius, bubbles in a row, last safe row
local FX, FY, RH = 130, 10, 31              -- field position, distance between rows
local FW = COLS * 36 + 18
local SX, SY = FX + FW / 2, 440             -- the shooter
local COL = { COR, AMB, GRN, BLU, 0xB06BE0, 0xF07FB0 }
local G, off, ball, cur, nxt, falling, pops
local score, best, level, misses, aim, ground, flash

local function cellx(r, c) return FX + R + (c - 1) * 36 + ((r + off) % 2 == 0 and 18 or 0) end
local function celly(r) return FY + R + (r - 1) * RH end
local function at(r, c) return G[r] and G[r][c] end

local function around(r, c, f)
  local s = (r + off) % 2 == 0 and 0 or -1
  f(r, c - 1) f(r, c + 1)
  f(r - 1, c + s) f(r - 1, c + s + 1)
  f(r + 1, c + s) f(r + 1, c + s + 1)
end

local function kinds() return min(6, 3 + level) end

local function pick()                       -- only colors that are still on the field
  local have, list = {}, {}
  for r = 1, LAST + 2 do for c = 1, COLS do local k = at(r, c) if k and not have[k] then have[k] = true list[#list + 1] = k end end end
  if #list == 0 then return rnd(kinds()) end
  return list[rnd(#list)]
end

local function row()
  local t, last = {}, nil
  for c = 1, COLS do
    last = (last and rnd(100) <= 45) and last or rnd(kinds())
    t[c] = last
  end
  return t
end

local function build()
  G, off, ball, falling, pops, misses, aim, flash = {}, 0, nil, {}, {}, 0, nil, 1
  for r = 1, LAST + 2 do G[r] = {} end
  for r = 1, min(7, 3 + level) do G[r] = row() end
  cur, nxt = pick(), pick()
end

local function new() score, level = 0, 1 build() end

function Start()
  best = floor(tonumber(load() or "0") or 0)
  new()
end

local function finish()
  local record = score > best
  if record then best = score save(tostring(best)) end
  ball = nil
  tone(300, 70, 500, .3, .4)
  result(record and "New best!" or "Game over", score .. " points, level " .. level, record and AMB or COR, new)
end

local function lost()
  for r = LAST + 1, LAST + 2 do for c = 1, COLS do if at(r, c) then return true end end end
  return false
end

local function push()                       -- the ceiling comes down by one row
  for r = LAST + 2, 2, -1 do G[r] = G[r - 1] end
  G[1] = row()
  off = 1 - off
  tone(160, 110, 160, .3, .35)
end

local function flood(r, c, same)            -- everything connected to a bubble
  local seen, list, todo = {}, {}, { { r, c } }
  local k = at(r, c)
  seen[r * 100 + c] = true
  while #todo > 0 do
    local p = table.remove(todo)
    list[#list + 1] = p
    around(p[1], p[2], function(y, x)
      local v = at(y, x)
      if v and not seen[y * 100 + x] and (not same or v == k) then seen[y * 100 + x] = true todo[#todo + 1] = { y, x } end
    end)
  end
  return list, seen
end

local function drop()                       -- bubbles that hang on nothing fall down
  local held, n = {}, 0
  for c = 1, COLS do
    if at(1, c) and not held[100 + c] then local _, s = flood(1, c, false) for k in pairs(s) do held[k] = true end end
  end
  for r = 1, LAST + 2 do for c = 1, COLS do
    if at(r, c) and not held[r * 100 + c] then
      falling[#falling + 1] = { x = cellx(r, c), y = celly(r), vx = rnd(-60, 60), vy = rnd(-80, 20), k = G[r][c] }
      G[r][c] = nil
      n = n + 1
    end
  end end
  return n
end

local function land()
  local br, bc, bd
  for r = 1, LAST + 2 do for c = 1, COLS do
    if not at(r, c) then
      local touching = r == 1
      if not touching then around(r, c, function(y, x) if at(y, x) then touching = true end end) end
      if touching then
        local dx, dy = cellx(r, c) - ball.x, celly(r) - ball.y
        local d = dx * dx + dy * dy
        if not bd or d < bd then br, bc, bd = r, c, d end
      end
    end
  end end
  local k = ball.k
  ball = nil
  if not br then return finish() end
  G[br][bc] = k
  local group = flood(br, bc, true)
  if #group >= 3 then
    for i, p in ipairs(group) do
      local x, y = cellx(p[1], p[2]), celly(p[1])
      G[p[1]][p[2]] = nil
      pops[#pops + 1] = { x = x, y = y, k = k, t = 0 }
      if i <= 14 then burst(x, y, COL[k], 5) end
    end
    local n = drop()
    score = score + #group * 10 + n * 20
    tone(420 + #group * 40, 900 + #group * 50, 130, 0, .35)
    if n > 0 then tone(700, 250, 260, .05, .25) end
    local left = false
    for c = 1, COLS do if at(1, c) then left = true end end
    if not left then
      score = score + 200
      level = level + 1
      tone(500, 1300, 450, 0, .4)
      build()
      return
    end
  else
    tone(260, 200, 60, 0, .25)
    misses = misses + 1
    if misses >= max(3, 7 - level) then misses = 0 push() end
  end
  if lost() then return finish() end
  local have = {}                           -- a color that is gone is not needed any more
  for r = 1, LAST + 2 do for c = 1, COLS do local v = at(r, c) if v then have[v] = true end end end
  if not have[cur] then cur = pick() end
  if not have[nxt] then nxt = pick() end
end

local function angle(x, y)
  local a = math.atan(SY - y, x - SX)
  if a < -pi / 2 then a = pi end
  return max(.17, min(pi - .17, a))
end

function Down(x, y)
  if x > 700 and y > 330 then
    if not ball then cur, nxt = nxt, cur tone(500, 650, 50, 0, .2) end
  elseif not ball then aim = angle(x, y) end
end
function Move(x, y) if aim then aim = angle(x, y) end end
function Up()
  if not aim then return end
  if not ball then
    ball = { x = SX, y = SY, vx = cos(aim) * 950, vy = -sin(aim) * 950, k = cur }
    cur, nxt = nxt, pick()
    tone(300, 620, 70, .05, .3)
  end
  aim = nil
end

local function hits(x, y)
  if y <= FY + R then return true end
  local r0 = floor((y - FY - R) / RH) + 1
  for r = max(1, r0 - 1), min(LAST + 2, r0 + 2) do
    for c = 1, COLS do
      if G[r][c] then
        local dx, dy = cellx(r, c) - x, celly(r) - y
        if dx * dx + dy * dy < 1000 then return true end
      end
    end
  end
  return false
end

local function fly(b, d)                    -- moves a little and bounces off the sides
  b.x, b.y = b.x + b.vx * d, b.y + b.vy * d
  if b.x < FX + R then b.x = FX + R b.vx = abs(b.vx) return true end
  if b.x > FX + FW - R then b.x = FX + FW - R b.vx = -abs(b.vx) return true end
end

local function bubble(x, y, k, r)
  circle(x, y, r, COL[k])
  circle(x - r * .32, y - r * .36, r * .24, 0xFFFFFF, .65)
end

local function guide()
  local b = { x = SX, y = SY, vx = cos(aim) * 950, vy = -sin(aim) * 950 }
  for i = 1, 150 do
    fly(b, .0095)
    if hits(b.x, b.y) then ring(b.x, b.y, R, 3, COL[cur], .8) return end
    if i % 3 == 0 then circle(b.x, b.y, 3.5, TXT, .55) end
  end
end

local function panel(x, y, w, label, value, c)
  rrect(x, y, w, 68, 20, c or ROW)
  mid(label, x + w / 2, y + 20, 15, c and INK or TX2)
  mid(value, x + w / 2, y + 46, 22, c and INK or TXT)
end

function Frame(dt)
  if ball then
    local n = max(1, math.ceil(dt * 950 / 8))
    for _ = 1, n do
      if fly(ball, dt / n) then tone(220, 260, 25, 0, .15) end
      if hits(ball.x, ball.y) then land() break end
    end
  end

  if ground then paste() else               -- what never changes is drawn once
    cls(BG)
    rrect(FX - 8, 0, FW + 16, 480, 22, ROW)
    for x = FX + 8, FX + FW - 12, 26 do rect(x, celly(LAST) + R + 4, 14, 3, COR, .7) end
    grab()
    ground = true
  end

  flash = max(0, flash - dt * 2)
  for r = 1, LAST + 2 do for c = 1, COLS do
    local k = G[r][c]
    if k then bubble(cellx(r, c), celly(r) - flash * flash * 200, k, 17.5) end
  end end

  for i = #falling, 1, -1 do
    local f = falling[i]
    f.vy = f.vy + 1100 * dt
    f.x, f.y = f.x + f.vx * dt, f.y + f.vy * dt
    if f.y > 500 then table.remove(falling, i) else bubble(f.x, f.y, f.k, 17) end
  end
  for i = #pops, 1, -1 do
    local p = pops[i]
    p.t = p.t + max(dt, card and .016 or 0) * 5
    if p.t >= 1 then table.remove(pops, i) else ring(p.x, p.y, 16 + p.t * 14, 4, COL[p.k], 1 - p.t) end
  end

  if aim and not ball then
    guide()
    line(SX, SY, SX + cos(aim) * 40, SY - sin(aim) * 40, 10, TX2)
  end
  circle(SX, SY, 27, LINE)
  bubble(SX, SY, cur, 20)
  if ball then bubble(ball.x, ball.y, ball.k, 17.5) end

  panel(8, 100, 106, "Score", score, AMB)
  panel(8, 178, 106, "Best", best)
  panel(8, 256, 106, "Level", level)
  local left = max(3, 7 - level) - misses   -- misses until the ceiling comes down
  mid("Drops in", 747, 30, 15, TX2)
  for i = 1, left do circle(747, 50 + i * 24, 7, i == left and COR or TX2) end
  rrect(704, 340, 88, 126, 22, ROW)
  mid("Next", 748, 360, 15, TX2)
  bubble(748, 402, nxt, 20)
  mid("Tap: swap", 748, 446, 15, TX2)

  sparks(max(dt, card and .016 or 0))
end
