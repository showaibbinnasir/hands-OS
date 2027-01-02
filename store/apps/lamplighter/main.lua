-- LAMPLIGHTER. Run through the hollow heart of a dying star and light it again.
-- Tap left or right to hop to the next lane: the whole tunnel turns with you.
-- Tap the middle (or both sides at once) to leap ahead. Hold for a longer jump.
-- The screen is 800 x 480. Everything a program can use is in GUIDE.md.

-- 1. YOUR NUMBERS ---------------------------------------------------
-- the easiest things to change
local GAIN = 12                      -- percent of light for each second on a glowing tile
local FASTER = .45                   -- how much faster you are when the star is lit (.45 = 45%)
local TURN = 10                      -- how quickly the tunnel turns when you hop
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
local STRIDE = .533                  -- seconds for two steps at the beginning. They get quicker with the speed
local COAT, COAT2, HAIR, SCARF, LAMP = 0x2A3360, 0x3B4880, 0xA65A32, 0xE5484D, 0xFFD76A
local PANTS, PANTS2, BOOT, SOLE, GLOVE, BELT = 0x6A5A50, 0x80705F, 0x3A241A, 0xB98A62, 0xE8B48C, 0x0E1120

-- 2. WHAT THE GAME REMEMBERS WHILE IT RUNS --------------------------
local best = {}                      -- the record for each star, 1 to 12. 7 to 12 are the deep sky
local mode, sky = "menu", 0          -- "menu", "run", "fall" or "over"
local S, star, N, R                  -- the star you are in, its number, lanes, radius
local tiles, head, hz, bandz, ends   -- the tiles, the last one of the safe path, and how far everything is built
local dist, v, lane, rot             -- how far you ran, speed, your lane, and how far the tunnel has turned
local y, vy, air, held, since, want  -- your jump
local land                           -- the moment of the stride when you will land
local light, lit, dawn, on, clock, record, tipt, fingers, hopdir, dead
local stride, fly, dip, lean, bob = 0, 0, 0, 0, 0      -- the runner's movement
local beat, step = 0, 0

-- 3. THE TUNNEL -----------------------------------------------------
-- One path is always possible: every tile of it can be reached from the one before. The others are there to help or to tempt
local SHORT, LONG = .52, .84         -- seconds in the air: a tap, and holding as long as it helps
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
  stride, fly, dip, lean, bob = .05, 0, 0, 0, 0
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
  dist = dist + v * dt * min(1, .45 + clock * .7)        -- the first steps are slower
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
        on, air, y, vy, dip = t, false, 0, 0, 1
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
        if rnd() < dt * 12 then burst(400 + rnd(-26, 26), 398, S.glow, 1) end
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

-- 6b. HOW THE RUNNER MOVES -------------------------------------------
-- On the ground the stride follows the speed. In the air it goes on in slow motion, just so fast that a foot is there for the landing
local function move(dt)
  local was = stride
  if mode == "fall" then stride = stride + dt * 2.6 fly = min(1, fly + dt * 8)
  elseif air then
    local left = max(.04, (vy + (vy * vy + 2 * G * max(y, 0)) ^ .5) / G)
    if since <= dt * 1.5 or not land then land = math.ceil((stride + .6) * 2) / 2 end      -- the foot to land on
    stride = stride + max(0, land - stride) * min(1, dt / left * (since < .1 and 1.9 or 1))     -- a quick push, then slow
    fly = min(1, fly + dt * 7)
    if left < .12 then fly = min(fly, left / .12) end
  else
    land = nil
    stride = stride + dt / STRIDE * (v / (S.v * (star > 6 and DEEP or 1))) ^ .6 * min(1, .6 + clock * .5)
    fly = max(0, fly - dt * 9)
    if floor(stride * 2) > floor(was * 2) then tone(105, 60, 28, .5, .1) end       -- a step
  end
  dip = dip * 2.718 ^ (-9 * dt)
  lean = lean + ((lane - rot) * .9 - lean) * (1 - 2.718 ^ (-14 * dt))
  lean = max(-1, min(1, lean))
  bob = (air and 0 or cos((stride - .36) * 4 * pi) * -1.3) + 7 * dip * (1 - dip) * 3
end

-- 7. DRAWING THE TUNNEL ---------------------------------------------
local F, HY, CAM, D = 523, 212, .42, 1.5
local BAND = 1.6                     -- how long the pieces of a tile are. Shorter looks deeper, longer is quicker
local cam = CAM                      -- the camera rises a little when you jump
-- zoom, horizon, eye height, how far the runner is in front of you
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

-- four corners as two triangles. The second one reaches one pixel into the first, so no seam shows
local function quad(ax, ay, bx, by, cx, cy, dx, dy, c, a)
  tri(ax, ay, bx, by, cx, cy, c, a)
  local p, q = .9 / (abs(bx - ax) + abs(by - ay) + 1), .9 / (abs(bx - cx) + abs(by - cy) + 1)
  tri(ax + (bx - ax) * p, ay + (by - ay) * p, cx + (bx - cx) * q, cy + (by - cy) * q, dx, dy, c, a)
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
    if z1 > 1 and z0 < sight and t.drop < 1.6 then
      local front = z0 > 1
      if z0 < 1 then z0 = 1 end
      if z1 > sight then z1 = sight end
      local a = (t.l - rot) * w
      if t.slide and t.z0 - dist > v * .8 then a = a + t.slide * w * min(1, (t.z0 - dist - v * .8) / (v * .9)) end
      local r = R
      if t.drop > .12 then r = R + (t.drop - .12) * 1.4 elseif t.drop > 0 then r = R + sin(clock * 50) * .008 end
      local x0, y0, x1, y1 = sin(a - w / 2) * r, cos(a - w / 2) * r, sin(a + w / 2) * r, cos(a + w / 2) * r
      local n, f = F / z0, F / z1
      local ax, ay, bx, by = 400 + x0 * n, HY + (y0 - cam) * n, 400 + x1 * n, HY + (y1 - cam) * n
      local cx, cy, dx, dy = 400 + x1 * f, HY + (y1 - cam) * f, 400 + x0 * f, HY + (y0 - cam) * f
      if not (max(ax, bx, cx, dx) < 0 or min(ax, bx, cx, dx) > 800 or max(ay, by, cy, dy) < 0 or min(ay, by, cy, dy) > 480) then
        local face = floor((cos(a) + 1) * 5)
        local far = floor(z0 / sight * 12)
        local kind, c = 1, S.tile
        if t.lit then kind, c, face = 2, S.glow, 10 elseif t.crumble then kind, c = 3, blend(S.tile, 0x000000, .3) end
        -- the sides of the slab, if you can see them from here
        local e, edge = 1.13, blend(S.tile, 0x000000, .45)
        for g = 0, 1 do
          local X, Y = g == 0 and x0 or x1, g == 0 and y0 or y1
          local see = (X * cam) * (g == 0 and -1 or 1)
          if see > .17 and far < 6 then
            local f = F / min(z1, z0 + 3.5)              -- only the near part, the rest is too thin to see
            quad(400 + X * n, HY + (Y - cam) * n, 400 + X * e * n, HY + (Y * e - cam) * n, 400 + X * e * f, HY + (Y * e - cam) * f, 400 + X * f, HY + (Y - cam) * f, shade(20, edge, 6, far))
          end
        end
        if front then                -- the end that looks at you
          quad(ax, ay, bx, by, 400 + x1 * e * n, HY + (y1 * e - cam) * n, 400 + x0 * e * n, HY + (y0 * e - cam) * n, shade(4, blend(S.tile, S.bg, .55), face, far))
        end
        -- the top, in pieces: each one further away is a little more lost in the distance
        local za, pa, qa, pb, qb = z0, ax, ay, bx, by
        while za < z1 do
          local zb = z1
          if za < 5 and z1 - za > 1.5 then
            zb = (math.ceil((za + eye) / BAND + .01)) * BAND - eye
            if zb > z1 - .4 then zb = z1 end
          end
          local q = F / zb
          local ra, sa, rb, sb = 400 + x0 * q, HY + (y0 - cam) * q, 400 + x1 * q, HY + (y1 - cam) * q
          quad(pa, qa, pb, qb, rb, sb, ra, sa, shade(kind, c, face, floor((za + zb) / 2 / sight * 12)))
          za, pa, qa, pb, qb = zb, ra, sa, rb, sb
        end
        if t.drop < .12 then         -- seams that rush past: they show how fast you are
          local g0 = math.ceil(max(t.z0 + .15, eye + .8) / .8) * .8
          for z = g0, min(t.z1 - .1, eye + 6.4), .8 do
            local q = F / (z - eye)
            line(400 + x0 * q, HY + (y0 - cam) * q, 400 + x1 * q, HY + (y1 - cam) * q, max(1, 5 / (z - eye)), shade(9 + kind, blend(c, 0x000000, .24), face, floor((z - eye) / sight * 12)))
          end
        end
        if far < 7 then              -- a bright rim where the light catches the edge
          local rim = shade(13 + kind, blend(c, 0xFFFFFF, .55), face, far)
          if front then line(ax, ay, bx, by, max(1, 4 / z0), rim) end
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
          local gx0, gy0, gx1, gy1 = 400 + x0 * q, HY + (y0 - cam) * q, 400 + x1 * q, HY + (y1 - cam) * q
          local hx0, hy0, hx1, hy1 = 400 + x0 * h * q, HY + (y0 * h - cam) * q, 400 + x1 * h * q, HY + (y1 * h - cam) * q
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
  for i = 1, 12 do
    local a = i * 2.39996
    local q = (i * .377 + dist * .11) % 1
    local r0, r1 = 40 + q * q * 440, 40 + (q + .05) ^ 2 * 520
    line(400 + cos(a) * r0, HY + sin(a) * r0, 400 + cos(a) * r1, HY + sin(a) * r1, 1 + q * 2, c)
  end
  local p = min(1, light / 100)
  local r = 8 + 20 * p + 14 * dawn
  circle(400, HY, r + 9 + sin(clock * 3) * 2, blend(bg, S.glow, .25 + .3 * p))
  local c0, c1 = blend(bg, S.glow, .45 + .3 * p), lit and 0xFFF8E0 or blend(S.glow, 0xFFFFFF, .25)
  for i = 0, 3 do circle(400 - r * .09 * i, HY - r * .1 * i, r * (1 - i * .22), blend(c0, c1, i / 3 * (.45 + .55 * p))) end
end

-- 8. THE RUNNER -----------------------------------------------------
-- A small skeleton in 3D: x to the right, y up, z ahead. bones() says where every joint is, skin() draws on top of it.
-- To give the runner another look, change only skin(). To change how it moves, change the tables here.
-- One stride is two steps and goes from 0 to 1: left foot lands at 0, pushes off at .28, the right one half a stride later
local FZ = { 19, -1, -24, -37, -28, 0, 25, 32 }          -- where the foot is, 8 moments of a stride: ahead or behind
local FY = { 0, 0, 2, 20, 36, 35, 26, 9 }                -- and how high
local FA = { 12, 0, -35, -80, -98, -62, -20, 10 }        -- and where the toes point, in degrees
local THIGH, SHIN, ARM, HAND = 31, 31, 17, 18
local J = {}                         -- the joints, found again for every picture

local function curve(t, p)           -- a smooth line through the 8 moments
  p = p % 1 * 8
  local i = floor(p)
  local f = p - i
  local a, b, c, d = t[(i - 1) % 8 + 1], t[i % 8 + 1], t[(i + 1) % 8 + 1], t[(i + 2) % 8 + 1]
  return b + .5 * f * (c - a + f * (2 * a - 5 * b + 4 * c - d + f * (3 * (b - c) + d - a)))
end

-- p: the moment of the stride. fly: 0 on the ground, 1 in the air. dip: knees bent after landing. lean: into a turn, -1 to 1
local function bones(p, fly, dip, lean)
  local w = cos((p - .3) * 2 * pi)                       -- 1: left arm in front, -1: right arm in front
  local hip = 56 + 2.8 * cos((p - .36) * 4 * pi) - 11 * dip
  local tip = -.09 * w * (1 + fly) + lean * .34                     -- the body tips from side to side, and into a turn
  local bow = .2 + .16 * dip - .05 * fly
  local turn = .30 * w                                   -- shoulders turn one way, hips the other
  J.hip, J.yaw = hip, turn
  J.px, J.py, J.pz = 0, hip, 0
  local ux, uy, uz = sin(tip), cos(tip) * cos(bow), sin(bow)            -- along the spine
  J.cx, J.cy, J.cz = ux * 33, hip + uy * 33, uz * 33                    -- between the shoulders
  J.nx, J.ny, J.nz = ux * 39, hip + uy * 39, uz * 39 + 1                -- neck, and a head that stays level
  J.hx, J.hy, J.hz = ux * 44 + sin(tip * .5) * 7, hip + uy * 41 + 9, uz * 44 + 1
  for s = -1, 1, 2 do                                    -- -1 is the left side
    local q = s < 0 and p or p + .5
    local L = s < 0 and "l" or "r"
    -- leg: the foot goes where the table says, the knee follows
    local hx, hy, hz = s * 6.5 * cos(tip), hip - s * 6.5 * sin(tip) * .6, s * 4 * turn
    local fz, fy = curve(FZ, q) * (1 + .3 * fly), max(0, curve(FY, q)) * (1 - .25 * fly) + 4 - 3 * fly
    local dz, dy = fz - hz, fy - hy
    local d = (dz * dz + dy * dy) ^ .5
    if d > 61.6 then dz, dy, d = dz * 61.6 / d, dy * 61.6 / d, 61.6 end
    local a = math.acos(max(-1, min(1, (THIGH * THIGH + d * d - SHIN * SHIN) / (2 * THIGH * d))))
    local b = math.atan(dz, -dy) + a
    local fx = s * (3.4 + 7 * fly) - w * 5 * fly + lean * 5
    local A = math.rad(curve(FA, q)) * (1 - .25 * fly)
    J[L .. "hx"], J[L .. "hy"], J[L .. "hz"] = hx, hy, hz
    J[L .. "kx"], J[L .. "ky"], J[L .. "kz"] = (hx + fx) / 2 + s * 1.6, hy - cos(b) * THIGH, hz + sin(b) * THIGH
    J[L .. "fx"], J[L .. "fy"], J[L .. "fz"] = fx, hy + dy, hz + dz
    J[L .. "tx"], J[L .. "ty"], J[L .. "tz"] = fx + s, hy + dy - 1 + sin(A) * 10, hz + dz + cos(A) * 10
    J[L .. "sole"] = A < -.7
    -- arm: up beside the head in front, low and open behind. In the air it opens wide like a wing
    local c = s < 0 and w or -w
    local back = (1 - c) / 2
    local swing = .1 + .86 * c + fly * (.45 * (1 - back) + .5 * back)
    local out = .40 - .16 * c + fly * (.1 + 1.05 * back)
    local bend = 1.45 + .68 * c - fly * (.5 - .2 * c)
    local sx, sy, sz = J.cx + s * 12.5 * cos(tip), J.cy - s * 12.5 * sin(tip), J.cz - s * 12.5 * turn
    local ca = cos(out)
    local ex, ey, ez = sx + s * sin(out) * ARM, sy - cos(swing) * ca * ARM, sz + sin(swing) * ca * ARM
    local wrist = out * .9
    ca = cos(wrist)
    J[L .. "sx"], J[L .. "sy"], J[L .. "sz"] = sx, sy, sz
    J[L .. "ex"], J[L .. "ey"], J[L .. "ez"] = ex, ey, ez
    J[L .. "wx"], J[L .. "wy"], J[L .. "wz"] = ex + s * sin(wrist) * HAND, ey - cos(swing + bend) * ca * HAND, ez + sin(swing + bend) * ca * HAND
  end
end

-- Light comes from the upper left. Every color has 8 tones, from the shadow side to the light side
local function tones(c)
  local t = {}
  for i = 0, 7 do t[i] = i < 5 and blend(blend(c, 0x0A0C20, .62), c, i / 5) or blend(c, 0xFFFFFF, (i - 5) * .16 + .04) end
  return t
end
local T = {}
for k, c in pairs { coat = COAT2, pants = PANTS2, pants2 = PANTS, boot = BOOT, sole = SOLE, glove = GLOVE, belt = BELT, hair = HAIR, scarf = SCARF, hat = COAT } do T[k] = tones(c) end

T.body = {} for i = 0, 7 do T.body[i] = T.coat[3] end

local function ball(x, y, r, t)      -- a round thing
  circle(x, y, r, t[1])
  circle(x - r * .12, y - r * .14, r * .84, t[3])
  circle(x - r * .24, y - r * .28, r * .58, t[5])
  circle(x - r * .36, y - r * .42, r * .24, t[7])
end

local function limb(x0, y0, x1, y1, w, t)            -- a round arm or leg
  line(x0, y0, x1, y1, w, t[1])
  local a, b = w * .11, w * .09
  line(x0 - a, y0 - b, x1 - a, y1 - b, w * .74, t[3])
  a, b = w * .2, w * .16
  line(x0 - a, y0 - b, x1 - a, y1 - b, w * .4, t[5])
end

-- x, yy: the spot on the ground. k: size, 1 is about 120 pixels. side: 0 from behind, 1 from the side. spin: turned in the picture
-- RING: the jacket from the hem to the neck. How far up the spine, half as wide, half as deep
local RING = { { -6, 12.2, 8.6 }, { 6, 9.8, 7 }, { 21, 12.4, 8.2 }, { 31, 13.2, 7 }, { 37, 6, 5 } }
local RX, RY = { {}, {}, {}, {}, {} }, { {}, {}, {}, {}, {} }
local function skin(x, yy, k, side, p, glow, spin)
  local cs, sn = cos(side * 1.35), sin(side * 1.35)
  local up, ahead = .93 + .07 * side, .36 * (1 - side)   -- you look down on the runner a little
  local cr, sr = cos(spin), sin(spin)
  local function at2(a, b, c)
    local q, h = a * cs + c * sn, b * up + (c * cs - a * sn) * ahead
    local oy = h - 50
    return x + (q * cr + oy * sr) * k, yy - (oy * cr - q * sr + 50) * k
  end
  local function bar(a, b, c, d, e, f, t, col)
    local x0, y0 = at2(a, b, c)
    local x1, y1 = at2(d, e, f)
    limb(x0, y0, x1, y1, t * k, col)
  end
  local function leg(L, c1)
    local x0, y0 = at2(J[L .. "hx"], J[L .. "hy"], J[L .. "hz"])
    local x1, y1 = at2(J[L .. "kx"], J[L .. "ky"], J[L .. "kz"])
    local x2, y2 = at2(J[L .. "fx"], J[L .. "fy"], J[L .. "fz"])
    local x3, y3 = at2(J[L .. "tx"], J[L .. "ty"], J[L .. "tz"])
    local function thigh() limb(x0, y0, x1, y1, 13 * k, c1) end
    local function shin()
      limb(x1, y1, x2, y2, 10 * k, c1)
      limb(x2, y2 + k, x3, y3, 8 * k, J[L .. "sole"] and T.sole or T.boot)
    end
    if J[L .. "fz"] > J[L .. "kz"] then shin() thigh() else thigh() shin() end         -- the part that is further away first
  end
  local function arm(L)
    local x0, y0 = at2(J[L .. "sx"], J[L .. "sy"] - 1, J[L .. "sz"])
    local x1, y1 = at2(J[L .. "ex"], J[L .. "ey"], J[L .. "ez"])
    local x2, y2 = at2(J[L .. "wx"], J[L .. "wy"], J[L .. "wz"])
    local function lower() limb(x1, y1, x2, y2, 8 * k, T.coat) ball(x2, y2, 4.6 * k, T.glove) end
    if J[L .. "wz"] > J[L .. "ez"] then lower() limb(x0, y0, x1, y1, 9.5 * k, T.coat) else limb(x0, y0, x1, y1, 9.5 * k, T.coat) lower() end
  end
  local leftahead = J.lkz > J.rkz                        -- what is further away is drawn first
  if leftahead then leg("l", T.pants2) else leg("r", T.pants) end
  if J.lwz > J.cz and side < .5 then arm("l") end
  if J.rwz > J.cz or side > .5 then arm("r") end
  if leftahead then leg("r", T.pants) else leg("l", T.pants2) end

  -- the jacket is a real solid: five rings with eight corners. Only the sides that face you are drawn
  local sway = sin(p * 2 * pi) * 1.2
  local tx, tz = J.cx / 33, J.cz / 33
  for i = 1, 5 do
    local r = RING[i]
    local yaw = J.yaw * (r[1] / 33 * 1.5 - .5)           -- hips turn one way, shoulders the other
    local c, s = cos(yaw), sin(yaw)
    local ox = tx * r[1] + (i == 1 and sway or 0)
    for j = 1, 8 do
      local a = (j - 1) * pi / 4 + pi / 8
      local u, w = cos(a) * r[2], sin(a) * r[3]
      RX[i][j], RY[i][j] = at2(ox + u * c + w * s, J.hip + r[1] * .97 - u * tx, tz * r[1] + w * c - u * s)
    end
  end
  bar(0, J.hip + 1, 0, J.cx, J.cy - 4, J.cz, 21, T.body)            -- something solid under it, so no gaps show
  for j = 1, 8 do
    local n = j % 8 + 1
    local a = j * pi / 4 - side * 1.35 - J.yaw * .5      -- which way this side faces
    local lit = floor(max(0, min(7, 3.2 - cos(a) * 3.4 - sin(a) * .9)))
    for i = 1, 4 do
      local A, B, C, E = RX[i], RY[i], RX[i + 1], RY[i + 1]
      if (A[n] - A[j]) * (E[j] - B[j]) - (B[n] - B[j]) * (C[j] - A[j]) > 0 then
        local col = T.coat[min(7, max(0, lit + (i == 1 and -1 or i == 4 and 2 or i == 2 and -0 or 0)))]
        tri(A[j], B[j], A[n], B[n], C[n], E[n], col)
        tri(A[j], B[j], C[n], E[n], C[j], E[j], col)
        line(A[j], B[j], C[n], E[n], 1.2, col)
        if i == 1 then line(A[j], B[j], A[n], B[n], 3.4 * k, T.belt[min(7, lit + 2)]) end
      end
    end
  end

  -- the lantern on the belt swings a little later than the body
  local late = sin((p - .12) * 2 * pi)
  local ax, ay, az = 15, J.hip + 1, -2
  local bx, by, bz = ax + 4 + late * 3, ay - 11, az - 2 - abs(late) * 2
  bar(ax, ay, az, bx, by + 4, bz, 2, T.sole)
  local gx, gy = at2(bx, by, bz)
  circle(gx, gy, (8 + 4 * glow) * k, LAMP, .25)
  circle(gx, gy, 4.8 * k, blend(0xA8641C, 0xFFC94A, glow))
  circle(gx - k, gy - k, 2.8 * k, blend(0xE0A040, 0xFFFBE8, glow))

  if J.lwz <= J.cz or side > .5 then arm("l") end
  if J.rwz <= J.cz and side < .5 then arm("r") end
  -- head, scarf and hat
  local a, b = at2(J.hx, J.hy, J.hz)
  ball(a, b, 8.4 * k, T.hair)
  bar(J.nx - 6, J.ny, J.nz, J.nx + 6, J.ny, J.nz, 7.5, T.scarf)
  local px, py, pz = J.nx - 3, J.ny - 1, J.nz - 5
  for i = 1, 3 do                                        -- its end waves behind
    local qx, qy, qz = px - 2.5 + sin(p * 4 * pi - i * 1.1) * 3.2, py - 4.5 + cos(p * 4 * pi - i) * 2, pz - 6
    bar(px, py, pz, qx, qy, qz, 7 - i, T.scarf)
    px, py, pz = qx, qy, qz
  end
  bar(J.hx - 10.5, J.hy + 3.5, J.hz, J.hx + 10.5, J.hy + 3.5, J.hz, 6, T.hat)
  bar(J.hx, J.hy + 6, J.hz, J.hx, J.hy + 8, J.hz, 14, T.hat)
end

-- the star ahead throws the runner's shadow back towards you. It lies on the tile
local function shadow(x, ground, lift, col)
  local function flat(a, b, c)
    local z = D + (c - b * .55 - lift * .16 - 4) / 320       -- up becomes back
    local q = F / z
    return x + a * q / 320, ground + (q - F / D) * (.951 - cam)
  end
  local function bone(a, b, c, d, e, f, w)
    local x0, y0 = flat(a, b, c)
    local x1, y1 = flat(d, e, f)
    line(x0, y0, x1, y1, w, col)
  end
  for i = 1, 2 do
    local L = i == 1 and "l" or "r"
    bone(J[L .. "hx"], J[L .. "hy"], J[L .. "hz"], J[L .. "kx"], J[L .. "ky"], J[L .. "kz"], 11)
    bone(J[L .. "kx"], J[L .. "ky"], J[L .. "kz"], J[L .. "tx"], J[L .. "ty"], J[L .. "tz"], 9)
    bone(J[L .. "sx"], J[L .. "sy"], J[L .. "sz"], J[L .. "ex"], J[L .. "ey"], J[L .. "ez"], 9)
    bone(J[L .. "ex"], J[L .. "ey"], J[L .. "ez"], J[L .. "wx"], J[L .. "wy"], J[L .. "wz"], 8)
  end
  bone(0, J.hip, 0, J.cx, J.cy, J.cz, 25)
  bone(J.hx - 7, J.hy + 2, J.hz, J.hx + 7, J.hy + 2, J.hz, 14)
end

local function runner()
  local ground = HY + (.951 - cam) * F / D + bob
  local yy = ground - y * F / D
  if mode == "over" then return end
  if mode == "fall" then                                 -- arms and legs everywhere
    bones(stride, 1, 0, 0)
    skin(400 + lean * 46, yy, max(.25, 1 - dead * 1.1), 0, stride, .3, dead * 2.4 * (lane % 2 == 0 and 1 or -1))
    return
  end
  bones(stride, fly, dip, lean)
  local t = on or at(lane, dist)
  if t and abs(lane - rot) < .3 and t.z0 < dist - .42 then
    shadow(400 + lean * 46, ground, y * F / D, blend(blend(t.lit and S.glow or t.crumble and blend(S.tile, 0, .3) or S.tile, S.bg, .42), 0x000000, .12))
  elseif t then
    local w = 50 - min(24, y * 60)
    rrect(400 + lean * 46 - w / 2, ground - 6, w, 11, 5, 0x000000, .25)
  end
  skin(400 + lean * 46, yy, 1, 0, stride, on and on.lit and 1 or min(1, light / 100) * .6, lean * .16)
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
  bones(clock / STRIDE, 0, 0, 0)
  skin((clock * 92 + 60) % 920 - 60, 455, .62, 1, clock / STRIDE, .7, 0)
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
  move(dt)
  cam = CAM - max(0, y) * .32
  space()
  tunnel()
  runner()
  sparks(dt)
  if mode == "over" then over() else meter() hints() end
end
