-- LAMPLIGHTER. Run through the hollow heart of a dying star and light it again.
-- Tap left or right to hop to the next lane: the whole tunnel turns with you.
-- Tap the middle (or both sides at once) to leap ahead. Hold for a longer jump.
-- The screen is 800 x 480. Everything a program can use is in GUIDE.md.

-- 1. YOUR NUMBERS ---------------------------------------------------
-- the easiest things to change
local GAIN = 12                      -- percent of light for each second on a glowing tile
local FASTER = .45                   -- how much faster you are when the star is lit (.45 = 45%)
local TURN = 13                      -- how quickly the tunnel turns when you hop
local VIEW = 15                      -- how far you can see

-- The stars. lanes: sides of the tunnel. v: speed. lit: how many tiles glow. more: extra tiles
-- crumble, wall, slide: how often that danger comes, 0 to 1. sight: how far you can see, 1 is normal
-- bg, tile, glow: colors in the dark. dawn: the background once the star is lit
local STARS = {
  { name = "Mira",   lanes = 10, v = 3.3, lit = .46, more = 2.6, crumble = 0,   wall = 0,   slide = 0,   sight = 1,   bg = 0x0D2B36, tile = 0xE9DCC0, glow = 0xFFAE00, dawn = 0xE8875A, tip = "Run on glowing tiles to feed the star" },
  { name = "Vega",   lanes = 8,  v = 3.6, lit = .42, more = 2.0, crumble = .4,  wall = 0,   slide = 0,   sight = 1,   bg = 0x2A1747, tile = 0x93A9EC, glow = 0xFFDF45, dawn = 0x8069D8, tip = "Cracked tiles drop soon after you land" },
  { name = "Rigel",  lanes = 10, v = 3.8, lit = .42, more = 2.2, crumble = 0,   wall = .5,  slide = 0,   sight = 1,   bg = 0x3B0E1D, tile = 0xF0906F, glow = 0x7DF2D6, dawn = 0xD9486A, tip = "You can't jump a gate. Hop aside" },
  { name = "Altair", lanes = 6,  v = 4.4, lit = .44, more = .9,  crumble = .15, wall = 0,   slide = 0,   sight = 1,   bg = 0x0B2418, tile = 0x62B878, glow = 0xFFF3A6, dawn = 0x9CC95A, tip = "A narrow shaft, and a fast one" },
  { name = "Deneb",  lanes = 12, v = 3.9, lit = .42, more = 2.4, crumble = 0,   wall = .2,  slide = .7,  sight = 1,   bg = 0x20212B, tile = 0xB9BECB, glow = 0xFF6AA8, dawn = 0x8890B6, tip = "Tiles slide into place as you come" },
  { name = "Sirius", lanes = 8,  v = 4.2, lit = .42, more = 1.8, crumble = .25, wall = .25, slide = .35, sight = .62, bg = 0x060A18, tile = 0x5470DC, glow = 0xA5F4FF, dawn = 0x3D7BF0, tip = "You only see as far as your lantern" },
}
local DEEP = 1.22                    -- the second sky: the same stars, this much faster
local COAT, COAT2, HAIR, SCARF, LAMP = 0x1B2038, 0x2C3456, 0xA65A32, 0xE5484D, 0xFFD76A

-- 2. WHAT THE GAME REMEMBERS WHILE IT RUNS --------------------------
local best = {}                      -- the record for each star, 1 to 12. 7 to 12 are the deep sky
local mode, sky = "menu", 0          -- "menu", "run", "fall" or "over"
local S, star, N, R                  -- the star you are in, its number, lanes, radius
local tiles, head, hz, bandz, ends   -- the tiles, the last one of the safe path, and how far everything is built
local dist, v, lane, rot             -- how far you ran, speed, your lane, and how far the tunnel has turned
local y, vy, air, held, since, want  -- your jump
local light, lit, dawn, on, clock, record, tipt, fingers, hopdir, dead
local beat, step = 0, 0

-- 3. THE TUNNEL -----------------------------------------------------
-- One path is always possible: every tile of it can be reached from the one before. The others are there to help or to tempt
local SHORT, LONG = .42, .74         -- seconds in the air: a tap, and holding as long as it helps
local G = 9                          -- gravity
local V0 = G * SHORT / 2

local function add(l, z0, z1)
  local t = { l = l % N, z0 = z0, z1 = z1, lit = false, drop = 0 }
  tiles[#tiles + 1] = t
  return t
end

local function path()                -- builds the next tile of the safe path
  local p, hard = head, min(1, (light + 20) / 160)
  local move = rnd() < .24 and 0 or (rnd() < .5 and -1 or 1)
  if p.crumble then move = move == 0 and 1 or move end
  local z0
  if move == 0 then z0 = p.z1 + v * (.2 + rnd() * (.16 + .16 * hard))
  elseif p.crumble then z0 = p.z0 + v * .15
  else z0 = p.z1 - v * (.35 + rnd() * .5) end
  local l = (p.l + move) % N
  if move ~= 0 then z0 = max(z0, (ends[l] or -99) + v * .3) end
  if p.crumble and z0 > p.z0 + v * .3 then p.crumble = nil end         -- it would fall before you can leave it
  local z1 = max(z0, p.z1) + v * (LONG + .5 - .22 * hard + rnd() * .55)
  local t = add(l, z0, z1)
  if move ~= 0 and not p.crumble and p.z1 - z0 > v * .5 and rnd() < S.wall then p.wall = p.z1 - .12 end       -- a gate at the end of the old tile
  t.move = move
  p.nxt = t
  if rnd() < S.lit then t.lit = true
  elseif not p.crumble and rnd() < S.crumble then t.crumble = true end
  if rnd() < S.slide then t.slide = rnd() < .5 and -1.6 or 1.6 end
  ends[l] = z1
  head = t
  hz = z1
end

local function extra()               -- more tiles around the path
  local len = v * 1.1
  local n = floor(S.more) + (rnd() < S.more % 1 and 1 or 0)
  for _ = 1, n do
    local l, a = rnd(0, N - 1), bandz + rnd() * len
    local b = a + v * (.5 + rnd() * .9)
    local free = true
    for i = #tiles, 1, -1 do
      local t = tiles[i]
      if t.l == l and a < t.z1 + v * .25 and b > t.z0 - v * .25 then free = false break end
    end
    if free then
      local t = add(l, a, b)
      t.lit = rnd() < S.lit * .5
      if rnd() < S.slide then t.slide = rnd() < .5 and -1.6 or 1.6 end
    end
  end
  bandz = bandz + len
end

local function build()
  while hz < dist + VIEW + 14 do path() end
  while bandz < dist + VIEW + 1 do extra() end
  for i = #tiles, 1, -1 do
    if tiles[i].z1 < dist - 2 then tiles[i] = tiles[#tiles] tiles[#tiles] = nil end
  end
end

local function at(l, z)              -- the tile under your feet, if there is one
  l = l % N
  for i = 1, #tiles do
    local t = tiles[i]
    if t.l == l and z >= t.z0 - .25 and z <= t.z1 and t.drop < .12 then return t end
  end
end

local function run(n)                -- a new run
  star, S = n, STARS[(n - 1) % 6 + 1]
  N, R = S.lanes, .951 / cos(pi / S.lanes)
  light, lit, dawn, record = 0, false, 0, false
  dist, lane, rot = 0, 0, 0
  v = S.v * (n > 6 and DEEP or 1)
  y, vy, air, held, since, want = 0, 0, false, false, 9, nil
  tiles, ends, clock, tipt, dead = {}, {}, 0, 0, 0
  head = add(0, -3, v * 2.6)
  ends[0], hz, bandz = head.z1, head.z1, v * 1.2
  on = head
  mode = "run"
  build()
end

-- 4. SAVING ---------------------------------------------------------
local function keep()
  local s = {}
  for i = 1, 12 do s[i] = floor(best[i] * 10) end
  save(table.concat(s, " "))
end

local function open(n) return n == 1 or best[n - 1] >= 100 end

function Start()                     -- once, when the game is opened
  for i = 1, 12 do best[i] = 0 end
  local i = 1
  for w in (load() or ""):gmatch("%d+") do
    if i <= 12 then best[i] = min(99999, tonumber(w)) / 10 end
    i = i + 1
  end
  fingers = 0
end

-- 5. THE FINGERS ----------------------------------------------------
local function jump(d)
  air, held, since, hopdir = true, P.on, 0, d
  vy, y = V0, max(y, 0)
  lane = lane + d
  if on and on.crumble and on.drop == 0 then on.drop = .001 end
  on = nil
  tone(d == 0 and 300 or 360, d == 0 and 620 or 520, 90, .05, .22)
end

local function tap(px)
  local d = px < 290 and -1 or px > 510 and 1 or 0
  if air and since < .09 and hopdir ~= 0 and d == -hopdir then lane = lane - hopdir hopdir = 0 return end      -- both sides at once: a leap
  if not air or (since > 8 and y > -.12) then jump(d) else want = { d, .14 } end      -- a little early is fine too
end

local menutap, fresh                -- fresh: the finger came down after the run was over
function Down(px, py)
  fresh = mode == "over"
  if mode == "run" then tap(px)
  elseif mode == "menu" then menutap = { px, py } end
end

local function more()                -- Down only knows the first finger, so look for the others here
  local p = { touches() }
  local n = #p // 2
  if mode == "run" and n > fingers and fingers > 0 and not (p[#p - 1] < 84 and p[#p] < 84) then tap(p[#p - 1]) end
  if n < fingers or n == 0 then held = false end
  fingers = n
end

function Back()                      -- from a run to the stars, from the stars out
  if mode ~= "menu" then mode = "menu" return true end
end

-- 6. THE RULES ------------------------------------------------------
local function lose(why)
  mode, dead, vy = "fall", 0, why == "gate" and .6 or min(vy, 0)
  record = light > best[star] + .05
  if record then best[star] = light keep() end
  tone(why == "gate" and 180 or 420, 60, 380, .25, .35)
end

local SONG = { 0, 7, 3, 10, 7, 12, 10, 3 }
local function music(dt)             -- a small tune that gets faster with you
  beat = beat - dt
  if beat > 0 then return end
  beat = .62 / v ^ .7
  step = step + 1
  local key = 98 * 2 ^ (((star - 1) % 6) / 6)
  if step % 2 == 1 then tone(key * (step % 16 < 8 and 1 or 1.335), nil, 120, 0, .13) end
  if step % 4 ~= 2 or lit then local f = key * 2 ^ (SONG[step % 8 + 1] / 12 + (lit and 2 or 1)) tone(f, f, 70, 0, .07) end
end

local function rules(dt)
  clock, since = clock + dt, since + dt
  v = S.v * (star > 6 and DEEP or 1) * (1 + FASTER * min(light / 100, 1) + max(0, light - 100) * .0022)
  local before = dist
  dist = dist + v * dt
  build()
  music(dt)

  if want then want[2] = want[2] - dt if want[2] <= 0 then want = nil end end

  if air then                        -- holding makes you float for a while
    local g = G
    if held and since < LONG * .72 and vy < 1.1 then g = G * .36 end
    vy = vy - g * dt
    y = y + vy * dt
    if y <= 0 and vy < 0 then
      local t = at(lane, dist)
      if t and y > -.22 then
        on, air, y, vy = t, false, 0, 0
        if t.lit then tone(700, 1150, 90, 0, .2) else tone(150, 90, 45, .3, .12) end
        if t.crumble and t.drop == 0 then t.drop = .001 end
        if want then local d = want[1] want = nil jump(d) end
      elseif y < -.3 then return lose("fall") end
    end
  else
    on = at(lane, dist)
    if on then
      if on.lit then
        light = light + GAIN * dt
        if light >= 100 and not lit then
          lit = true
          tone(260, 1040, 700, 0, .35) tone(390, 1560, 900, 0, .25)
          burst(400, 200, S.glow, 40)
          if best[star] < 100 then best[star] = 100 record = true keep() end
        end
        if rnd() < dt * 22 then burst(400 + rnd(-26, 26), 398, S.glow, 1) end
      end
    else air, since, vy, hopdir, held = true, 9, 0, 0, false end       -- ran over the edge. For a moment you can still jump
  end

  for i = 1, #tiles do
    local t = tiles[i]
    if t.wall and t.l == lane % N and before < t.wall and dist >= t.wall then return lose("gate") end
    if t.drop > 0 then t.drop = t.drop + dt / .62 * .12 * (t.drop < .12 and 1 or 9) end        -- below .12 it only shakes, then it falls
  end
  if lit then dawn = min(1, dawn + dt * .8) end
end

-- 7. DRAWING THE TUNNEL ---------------------------------------------
local F, HY, CAM, D = 523, 212, .42, 1.5       -- zoom, horizon, eye height, how far the runner is in front of you
local shades, shown = {}, nil

local function shade(kind, c, face, far)       -- a tile's color: darker to the sides, and lost in the distance
  local k = kind * 1000 + face * 20 + far
  local s = shades[k]
  if not s then
    local bg = blend(S.bg, S.dawn, floor(dawn * 8) / 8)
    s = blend(blend(0x000000, c, .5 + face * .05), bg, min(1, (far / 12) ^ 1.5))
    shades[k] = s
  end
  return s
end

-- four corners as two triangles. The second one reaches a little into the first, so no seam shows
local function quad(ax, ay, bx, by, cx, cy, dx, dy, c, a)
  tri(ax, ay, bx, by, cx, cy, c, a)
  tri(ax + (bx - ax) * .012, ay + (by - ay) * .012, cx + (bx - cx) * .012, cy + (by - cy) * .012, dx, dy, c, a)
end

local function order(a, b) return a.z0 > b.z0 end

local function tunnel()
  local eye, sight = dist - D, VIEW * S.sight
  local w = 2 * pi / N
  local key = floor(dawn * 8) + star * 10
  if key ~= shown then shades, shown = {}, key end
  table.sort(tiles, order)
  for i = 1, #tiles do
    local t = tiles[i]
    local z0, z1 = t.z0 - eye, t.z1 - eye
    if z1 > .7 and z0 < sight and t.drop < 1.6 then
      local front = z0 > .7
      if z0 < .7 then z0 = .7 end
      if z1 > sight then z1 = sight end
      local a = (t.l - rot) * w
      if t.slide and t.z0 - dist > v * .8 then a = a + t.slide * w * min(1, (t.z0 - dist - v * .8) / (v * .9)) end
      local r = R
      if t.drop > .12 then r = R + (t.drop - .12) * 1.4 elseif t.drop > 0 then r = R + sin(clock * 50) * .008 end
      local x0, y0, x1, y1 = sin(a - w / 2) * r, cos(a - w / 2) * r, sin(a + w / 2) * r, cos(a + w / 2) * r
      local n, f = F / z0, F / z1
      local ax, ay, bx, by = 400 + x0 * n, HY + (y0 - CAM) * n, 400 + x1 * n, HY + (y1 - CAM) * n
      local cx, cy, dx, dy = 400 + x1 * f, HY + (y1 - CAM) * f, 400 + x0 * f, HY + (y0 - CAM) * f
      if not (max(ax, bx, cx, dx) < 0 or min(ax, bx, cx, dx) > 800 or max(ay, by, cy, dy) < 0 or min(ay, by, cy, dy) > 480) then
        local face = floor((cos(a) + 1) * 5)
        local far = floor(z0 / sight * 12)
        local kind, c = 1, S.tile
        if t.lit then kind, c, face = 2, S.glow, 10 elseif t.crumble then kind, c = 3, blend(S.tile, 0x000000, .3) end
        quad(ax, ay, bx, by, cx, cy, dx, dy, shade(kind, c, face, far))
        if front then                -- the edge you see from the front
          local e = 1.09
          quad(ax, ay, bx, by, 400 + x1 * e * n, HY + (y1 * e - CAM) * n, 400 + x0 * e * n, HY + (y0 * e - CAM) * n, shade(4, blend(S.tile, S.bg, .55), face, far))
        end
        if t.lit and far < 9 then    -- a pale strip, so that glowing tiles are not only a matter of color
          local function m(p, q, k) return p + (q - p) * k end
          quad(m(ax, bx, .44), m(ay, by, .44), m(ax, bx, .56), m(ay, by, .56), m(dx, cx, .56), m(dy, cy, .56), m(dx, cx, .44), m(dy, cy, .44), shade(5, 0xFFFFFF, 10, far))
        elseif t.crumble and far < 8 then
          local k = shade(6, S.bg, 10, far)
          local th = min(5, 9 / z0)
          line(ax + (cx - ax) * .1, ay + (cy - ay) * .1, ax + (cx - ax) * .5, ay + (cy - ay) * .42, th, k)
          line(ax + (cx - ax) * .5, ay + (cy - ay) * .42, dx + (bx - dx) * .25, dy + (by - dy) * .25, th, k)
          line(ax + (cx - ax) * .5, ay + (cy - ay) * .42, bx + (dx - bx) * .25, by + (dy - by) * .25, th, k)
        end
        if t.wall and t.wall - eye > .7 and t.wall - eye < sight then
          local q = F / (t.wall - eye)
          local h = .6               -- it reaches this close to the middle
          local wf = floor((t.wall - eye) / sight * 12)
          local gx0, gy0, gx1, gy1 = 400 + x0 * q, HY + (y0 - CAM) * q, 400 + x1 * q, HY + (y1 - CAM) * q
          local hx0, hy0, hx1, hy1 = 400 + x0 * h * q, HY + (y0 * h - CAM) * q, 400 + x1 * h * q, HY + (y1 * h - CAM) * q
          quad(gx0, gy0, gx1, gy1, hx1, hy1, hx0, hy0, shade(7, 0xF2E9DC, 10, wf))
          local th = max(1.5, q * .02)
          line(gx0, gy0, hx1, hy1, th, shade(8, 0xC8102E, 10, wf))
          line(gx1, gy1, hx0, hy0, th, shade(8, 0xC8102E, 10, wf))
        end
      end
    end
  end
end

local function space()               -- the sky behind the tiles, and the star at the end
  local bg = blend(S.bg, S.dawn, floor(dawn * 8) / 8)
  cls(bg)
  local c = blend(bg, lit and 0xFFFFFF or S.tile, .32)
  for i = 1, 16 do
    local a = i * 2.39996
    local q = (i * .377 + dist * .11) % 1
    local r0, r1 = 40 + q * q * 440, 40 + (q + .05) ^ 2 * 520
    line(400 + cos(a) * r0, HY + sin(a) * r0, 400 + cos(a) * r1, HY + sin(a) * r1, 1 + q * 2, c)
  end
  local p = min(1, light / 100)
  local r = 8 + 20 * p + 14 * dawn
  circle(400, HY, r + 9 + sin(clock * 3) * 2, blend(bg, S.glow, .25 + .3 * p))
  circle(400, HY, r, blend(blend(bg, S.glow, .5), lit and 0xFFF8E0 or S.glow, p))
end

-- 8. DRAWING THE LAMPLIGHTER ----------------------------------------
local function person(x, yy, k, phase, jumping, glow)     -- yy: the ground. k: size, 1 is 120 pixels
  local function p(a, b) return x + a * k, yy - b * k end
  local function bar(a, b, c, d, t, col) local q, w = p(a, b) local e, f = p(c, d) line(q, w, e, f, t * k, col) end
  local function three(a, b, c, d, e, f, col) local q, w = p(a, b) local g, h = p(c, d) local i, j = p(e, f) tri(q, w, g, h, i, j, col) end
  local s = sin(phase)
  local up = jumping and 4 or abs(cos(phase)) * 5
  if jumping then                                         -- legs
    bar(-7, 44, -15, 24, 10, COAT) bar(-15, 24, -9, 8, 8, COAT)
    bar(7, 44, 14, 28, 10, COAT2) bar(14, 28, 21, 15, 8, COAT2)
  else
    bar(-7, 44 + up, -8, 24 + up + s * 7, 10, COAT) bar(-8, 24 + up + s * 7, -8, 4 + max(0, s) * 20, 8, COAT)
    bar(7, 44 + up, 8, 24 + up - s * 7, 10, COAT2) bar(8, 24 + up - s * 7, 8, 4 + max(0, -s) * 20, 8, COAT2)
  end
  local sway, flare = s * 3, jumping and 9 or 0
  three(-15, 84 + up, 15, 84 + up, 23 + sway + flare, 34 + up + flare, COAT2)          -- the coat
  three(-13, 84 + up, -23 + sway - flare, 34 + up + flare, 23 + sway + flare, 35 + up + flare, COAT2)
  three(0, 84 + up, -23 + sway - flare, 34 + up + flare, sway, 36 + up, COAT)
  three(0, 82 + up, -15, 84 + up, -23 + sway - flare, 34 + up + flare, COAT)
  bar(-15, 80 + up, -23, 62 + up - s * 5, 8, COAT)        -- arms, and the pole with the lantern
  bar(15, 80 + up, 26, 68 + up, 8, COAT2)
  bar(25, 46 + up, 32, 112 + up, 3, 0x7A5A3A)
  bar(32, 112 + up, 42, 110 + up, 3, 0x7A5A3A)
  local lx, ly = p(43 + sway, 97 + up)
  circle(lx, ly, (13 + 5 * glow) * k, LAMP, .28)
  circle(lx, ly, 7 * k, blend(0xC98A2B, 0xFFF6D0, glow))
  bar(36 + sway, 105 + up, 50 + sway, 105 + up, 3, COAT)
  bar(-3, 86 + up, -14 - abs(s) * 5, 76 + up + s * 4, 6, SCARF)      -- scarf, head, hat
  bar(-8, 87 + up, 8, 87 + up, 8, SCARF)
  local hx, hy = p(0, 97 + up) circle(hx, hy, 9 * k, HAIR)
  bar(-15, 101 + up, 15, 101 + up, 5, COAT)
  three(-10, 102 + up, 10, 102 + up, 8, 117 + up, COAT2) three(-10, 102 + up, 8, 117 + up, -8, 117 + up, COAT)
end

local function runner()
  local ground = HY + (.951 - CAM) * F / D
  local yy, k = ground - y * F / D, 1
  if mode == "fall" or mode == "over" then k = max(.2, 1 - dead * .9) end
  if mode == "over" then return end
  if on and mode == "run" then rrect(366, ground - 7, 68, 13, 6, 0x000000, .28)
  elseif air and mode == "run" and at(lane, dist) then local w = 52 - min(24, y * 60) rrect(400 - w / 2, ground - 5, w, 9, 4, 0x000000, .22) end
  person(400, yy, k, dist * 4.6, air or mode == "fall", on and on.lit and 1 or min(1, light / 100) * .6)
end

-- 9. THE SCREENS ----------------------------------------------------
local function percent(n) return string.format("%.1f%%", n) end

local function meter()
  rrect(606, 12, 182, 62, 18, 0x000000, .42)
  text(percent(light), 772, 12, 33, 0xFFFFFF, "right")
  rrect(622, 56, 150, 7, 3, 0xFFFFFF, .22)
  if light > 1 then rrect(622, 56, 150 * min(1, light / 100), 7, 3, S.glow) end
end

local function hints()               -- at the beginning of a run
  if clock < 3.2 and best[star] < 100 then
    local a = min(1, (3.2 - clock) * 2)
    if star == 1 and best[1] < 20 then
      local function pill(x, s, l)
        rrect(x - 100, 408, 200, 62, 20, 0x000000, .5 * a)
        text(s, x, 412, 22, 0xFFFFFF, "center", a) text(l, x, 440, 17, 0xFFFFFF, "center", a * .8)
      end
      pill(130, "Hop left", "tap here") pill(400, "Leap", "tap the middle") pill(670, "Hop right", "tap here")
    end
    local tw = textw(S.tip, 22) + 44
    rrect(400 - tw / 2, 92, tw, 42, 21, 0x000000, .5 * a)
    text(S.tip, 400, 99, 22, 0xFFFFFF, "center", a)
  elseif lit and dawn < 1 then
    text(S.name .. " is lit", 400, 96, 48, 0xFFFFFF, "center", min(1, (1 - dawn) * 3))
  end
end

local function over()
  rrect(230, 112, 340, 264, 32, 0x0B0F1C, .9)
  text(percent(light), 400, 128, 60, lit and S.glow or 0xFFFFFF, "center")
  local s = lit and S.name .. " is lit. Keep the record" or record and "New best" or "Best " .. percent(best[star])
  if record and lit then s = S.name .. " is lit. New best" end
  text(s, 400, 204, 20, 0xC9D0E0, "center")
  if button(262, 244, 276, 56, "Run again", S.glow) and fresh then run(star) return end
  local nxt = star < 12 and open(star + 1) and lit
  if nxt then
    if button(262, 308, 276, 52, "Next: " .. STARS[star % 6 + 1].name, 0x2C3456, 0xFFFFFF, 20) and fresh then sky = star >= 6 and 1 or 0 run(star + 1) end
  elseif button(262, 308, 276, 52, "All stars", 0x2C3456, 0xFFFFFF, 20) and fresh then mode = "menu" end
end

local SPOT = { { 92, 250 }, { 214, 170 }, { 338, 268 }, { 462, 186 }, { 586, 276 }, { 708, 176 } }
local function menu(dt)
  clock = (clock or 0) + dt
  local deep = sky == 1
  local bg = deep and 0x1A0A1E or 0x0B1526
  cls(bg)
  for i = 1, 26 do circle(i * 173 % 800, i * 97 % 440 + 20, i % 3 == 0 and 2 or 1.2, 0xFFFFFF, .25 + .2 * sin(clock + i)) end
  text("Lamplighter", 100, 14, 48, 0xFFFFFF)
  local n = 0 for i = 1, 12 do if best[i] >= 100 then n = n + 1 end end
  text(n == 0 and "Six stars went dark. Tap one to go in" or n .. " of 12 stars lit", 102, 70, 20, 0xA9B4CC)
  if open(7) and button(618, 22, 164, 52, deep and "First sky" or "Deep sky", 0x2C3456, 0xFFFFFF, 20) then sky = 1 - sky menutap = nil end
  for i = 1, 5 do
    local a, b = SPOT[i], SPOT[i + 1]
    line(a[1], a[2], b[1], b[2], 2, best[sky * 6 + i] >= 100 and STARS[i].glow or 0x3A4560)
  end
  for i = 1, 6 do
    local id, s, x, y0 = sky * 6 + i, STARS[i], SPOT[i][1], SPOT[i][2]
    local free, full = open(id), best[id] >= 100
    circle(x, y0, 40, bg)
    if full then circle(x, y0, 38, s.glow, .25) circle(x, y0, 25 + sin(clock * 2 + i) * 1.5, s.glow) circle(x, y0, 14, 0xFFFFFF, .75)
    elseif free then
      ring(x, y0, 34, 4, s.glow) circle(x, y0, 6 + 18 * best[id] / 100, s.glow)
      if best[id] == 0 then ring(x, y0, 38 + (clock * 12 % 14), 2, s.glow, .5 - (clock * 12 % 14) / 28) end
    else ring(x, y0, 26, 3, 0x4A5672) rrect(x - 8, y0 - 3, 16, 12, 3, 0x6B7896) ring(x, y0 - 4, 7, 3, 0x6B7896) end
    text(s.name, x, y0 + 44, 22, free and 0xFFFFFF or 0x8591AB, "center")
    text(best[id] > 0 and percent(best[id]) or free and "Ready" or "Locked", x, y0 + 71, 17, full and s.glow or 0xA9B4CC, "center")
    if menutap and abs(menutap[1] - x) < 58 and menutap[2] > y0 - 50 and menutap[2] < y0 + 96 then
      menutap = nil
      if free then tone(400, 900, 160, 0, .25) run(id) return end
      tone(200, 150, 120, .1, .2)
    end
  end
  menutap = nil
  rect(0, 452, 800, 28, deep and 0x2B1230 or 0x16233B)
  person(400 + sin(clock * .35) * 330, 454, .62, clock * 9, false, .5 + .5 * sin(clock * 2))
end

-- the whole screen, for every picture
function Frame(dt)
  more()
  if mode == "run" then rules(dt)
  elseif mode == "fall" then
    dead = dead + dt
    vy = vy - G * .7 * dt
    y = y + vy * dt
    dist = dist + v * dt * max(0, .5 - dead)
    if dead > .55 then mode = "over" end
  end
  if mode == "menu" then return menu(dt) end
  rot = rot + (lane - rot) * (1 - 2.718 ^ (-TURN * dt))
  space()
  tunnel()
  runner()
  sparks(dt)
  if mode == "over" then over() else meter() hints() end
end
