-- SERPENTINE. The classic snake game, seen from the top of the snake's head. For hands OS.
-- Section 1 has the levels: walls are boxes { x, y, width, height } on a field of 30 x 22 squares. Easy to change.

-- 1. LEVELS AND LOOKS ----------------------------------------------
local W, H = 30, 22
-- goal: apples to eat. foes: other snakes. at: where you start { x, y, direction }: 0 east, 1 south, 2 west, 3 north
LEVELS = {
  { name = "Open Meadow",   look = "meadow", goal = 6,  speed = 3.4, foes = 0, at = { 6, 11, 0 },  walls = {} },
  { name = "The Box",       look = "meadow", goal = 8,  speed = 3.5, foes = 0, at = { 6, 11, 0 },  walls = "box" },
  { name = "Twin Rails",    look = "dune",   goal = 9,  speed = 3.7, foes = 0, at = { 4, 11, 0 },  walls = { {5,6,20,1}, {5,15,20,1} } },
  { name = "The Tunnel",    look = "dune",   goal = 10, speed = 3.8, foes = 1, at = { 6, 5, 0 },   walls = { {0,0,8,1}, {0,1,1,5}, {22,0,8,1}, {29,1,1,5}, {0,21,8,1}, {0,16,1,5}, {22,21,8,1}, {29,16,1,5}, {8,9,14,1}, {8,13,14,1} } },
  { name = "Windmill",      look = "snow",   goal = 10, speed = 3.9, foes = 1, at = { 4, 18, 0 },  walls = { {10,0,1,9}, {19,13,1,9}, {0,14,11,1}, {19,7,11,1} } },
  { name = "Stepping Stones", look = "snow", goal = 12, speed = 4.0, foes = 1, at = { 3, 1, 0 },   walls = { {4,4,2,2}, {10,4,2,2}, {18,4,2,2}, {24,4,2,2}, {4,10,2,2}, {10,10,2,2}, {18,10,2,2}, {24,10,2,2}, {4,16,2,2}, {10,16,2,2}, {18,16,2,2}, {24,16,2,2} } },
  { name = "Apartments",    look = "neon",   goal = 12, speed = 4.0, foes = 1, at = { 3, 5, 1 },   walls = { "box", {10,1,1,7}, {20,1,1,5}, {10,14,1,7}, {20,16,1,5}, {1,11,5,1}, {24,11,5,1}, {14,11,2,1} } },
  { name = "Zigzag",        look = "neon",   goal = 12, speed = 4.1, foes = 0, at = { 3, 3, 1 },   walls = { "box", {6,1,1,14}, {12,7,1,14}, {18,1,1,14}, {24,7,1,14} } },
  { name = "Crossfire",     look = "meadow", goal = 14, speed = 4.2, foes = 2, at = { 4, 3, 0 },   walls = { {14,5,2,12}, {7,10,7,2}, {16,10,7,2}, {0,0,4,1}, {26,0,4,1}, {0,21,4,1}, {26,21,4,1} } },
  { name = "The Spiral",    look = "dune",   goal = 14, speed = 4.2, foes = 1, at = { 2, 2, 0 },   walls = { {4,4,22,1}, {25,5,1,13}, {4,17,21,1}, {4,9,1,8}, {9,8,12,1}, {20,9,1,5}, {9,13,11,1} } },
  { name = "Labyrinth",     look = "snow",   goal = 15, speed = 4.2, foes = 2, at = { 2, 2, 1 },   walls = { "box", {5,1,1,6}, {5,11,1,6}, {10,5,1,8}, {10,17,1,4}, {15,1,1,6}, {15,11,1,6}, {20,5,1,8}, {20,17,1,4}, {25,1,1,6}, {25,11,1,6} } },
  { name = "Back to 1998",  look = "lcd",    goal = 18, speed = 4.4, foes = 2, at = { 4, 18, 0 },  walls = { "box", {10,1,1,7}, {19,14,1,7}, {1,14,8,1}, {21,7,8,1}, {13,10,4,2} } },
}
-- sky: top and horizon. floor: two squares. side: the two sides of a wall. top, edge: its top and the line along it
LOOKS = {
  meadow = { sky = {0x2F9BE8,0xC9F0FF}, fog = 0xB4DDB4, floor = {0x66AE48,0x5CA340}, side = {0xB9824E,0x9A6A3E}, top = 0xE8B878, edge = 0xFFE3B0, hill = "hills", sun = 0xFFF7D0, deco = "flower", grass = 1 },
  dune   = { sky = {0x4A5FC0,0xFFD09A}, fog = 0xF6C795, floor = {0xEDB56E,0xE2A75F}, side = {0xC4573F,0xA44536}, top = 0xF08A5C, edge = 0xFFD0A0, hill = "mesa", sun = 0xFFF0C0, deco = "rock", grass = .16, dry = 0xC79A3E },
  snow   = { sky = {0x4C7FD8,0xE6F2FF}, fog = 0xDCE9F8, floor = {0xEEF5FF,0xDDE9F8}, side = {0x5C86C8,0x466CAA}, top = 0xA8CBF6, edge = 0xFFFFFF, hill = "alps", sun = 0xFFFFFF, deco = "rock", grass = .12, dry = 0xE4F0FF },
  neon   = { sky = {0x070620,0x7A2C8C}, fog = 0x3A1E5E, floor = {0x1B1A38,0x232248}, side = {0x2A2F78,0x3A2468}, top = 0x3C3E9C, edge = 0x29E0FF, hill = "city", sun = 0xF1F4FF, deco = "dot", night = true },
  lcd    = { sky = {0xB4C68E,0xC3D49C}, fog = 0xB9CB93, floor = {0xB6C890,0xAABD84}, side = {0x4A5638,0x3C472C}, top = 0x5E6B48, edge = 0x2A331E, hill = nil, sun = nil, deco = "dot", retro = true },
}
FOES = { 0xFF5A4E, 0x4C8DFF }                                   -- colors of the other snakes
KINDS = { { "DOUBLE SCORE", 0xFFC21A, 12 }, { "SLOW MOTION", 0x5A9AFF, 7 }, { "GHOST", 0xEAF4FF, 8 }, { "SHRINK", 0xC45CFF, 0 }, { "EXTRA LIFE", 0xFF4A68, 0 } }

-- 2. BASICS ----------------------------------------------------------
-- how big every picture is: file, width, height, frames in the file, first frame, width of what is drawn
local PICS = {
  apple = { { "apple1", 150, 157, 1, 0, 150 }, { "apple2", 112, 117, 1, 0, 112 }, { "apple3", 82, 86, 2, 0, 82 }, { "apple3", 82, 86, 2, 1, 60 }, { "apple4", 44, 46, 4, 0, 44 }, { "apple4", 44, 46, 4, 1, 32 }, { "apple4", 44, 46, 4, 2, 24 }, { "apple4", 44, 46, 4, 3, 18 } },
  gem = { { "gem1", 104, 108, 5, 0, 104 }, { "gem2", 74, 77, 5, 0, 74 }, { "gem3", 52, 54, 5, 0, 52 }, { "gem4", 36, 37, 5, 0, 36 }, { "gem5", 24, 25, 5, 0, 24 } },
  bug = { { "bug1", 112, 67, 8, 0, 112 }, { "bug2", 78, 47, 8, 0, 78 }, { "bug3", 54, 33, 8, 0, 54 }, { "bug4", 36, 22, 8, 0, 36 }, { "bug5", 24, 14, 8, 0, 24 } },
  head = { { "head1", 116, 67, 8, 0, 116 }, { "head2", 82, 47, 8, 0, 82 }, { "head3", 56, 32, 8, 0, 56 }, { "head4", 38, 22, 8, 0, 38 }, { "head5", 24, 14, 8, 0, 24 } },
  redh = { { "redh1", 80, 46, 8, 0, 80 }, { "redh2", 48, 28, 8, 0, 48 }, { "redh3", 28, 16, 8, 0, 28 } },
  bluh = { { "bluh1", 80, 46, 8, 0, 80 }, { "bluh2", 48, 28, 8, 0, 48 }, { "bluh3", 28, 16, 8, 0, 28 } },
  me = { { "me", 250, 123, 3, 0, 250 } },
  alps = { { "alps", 400, 42, 8, 0, 400 } },
  hills = { { "hills", 400, 42, 8, 0, 400 } },
  mesa = { { "mesa", 400, 38, 8, 0, 400 } },
  city = { { "city", 400, 40, 8, 0, 400 } },
  grass = { { "grass1", 104, 60, 4, 0, 104 }, { "grass2", 80, 46, 4, 0, 80 }, { "grass3", 61, 35, 4, 0, 61 }, { "grass4", 47, 27, 4, 0, 47 }, { "grass5", 36, 21, 4, 0, 36 }, { "grass6", 27, 16, 4, 0, 27 }, { "grass7", 20, 12, 4, 0, 20 } },
  wLogo = { { "wLogo", 435, 65, 1, 0, 435 } },
  wClear = { { "wClear", 378, 54, 1, 0, 378 } },
  wOver = { { "wOver", 336, 54, 1, 0, 336 } },
  wOuch = { { "wOuch", 200, 59, 1, 0, 200 } },
}
FILES = { "alps", "apple1", "apple2", "apple3", "apple4", "bluh1", "bluh2", "bluh3", "bug1", "bug2", "bug3", "bug4", "bug5", "city", "gem1", "gem2", "gem3", "gem4", "gem5", "grass1", "grass2", "grass3", "grass4", "grass5", "grass6", "grass7", "head1", "head2", "head3", "head4", "head5", "hills", "me", "mesa", "redh1", "redh2", "redh3", "wClear", "wLogo", "wOuch", "wOver" }
local rect, rrect, circle, ring, line, tri, text, sprite, draw, tone = rect, rrect, circle, ring, line, tri, text, sprite, draw, tone
local floor, abs, min, max, rnd, sin, cos, pi = floor, abs, min, max, rnd, sin, cos, pi
local WHITE, BLACK, GLASS, SOFT, LIME, GOLD, CORAL, SKY = 0xFFFFFF, 0, 0x0C1826, 0x9FB4C8, 0xA8F03C, 0xFFC93C, 0xFF5A5F, 0x4CC3FF
local LCD, INKY = 0xB4C68E, 0x2A331E
local I, loaded, real, tick = {}, 0, 0, 0
local S = { name = "YOU", steer = 0, sound = 1, music = 1, view = 1, open = 1, stars = {}, best = { {}, {} } }
for i = 1, 12 do S.stars[i] = 0 end
local function store()
  local t = { "1", S.name, S.steer, S.sound, S.music, S.view, S.open, table.concat(S.stars, "") }
  for k = 1, 2 do local r = {} for i, b in ipairs(S.best[k]) do r[i] = b[1] .. ":" .. b[2] .. ":" .. b[3] end t[#t + 1] = table.concat(r, ",") .. ";" end
  save(table.concat(t, "|"))
end
local function restore()
  local t = {} for v in (load() or ""):gmatch("[^|]+") do t[#t + 1] = v end if #t < 10 then return end
  S.name = t[2]:sub(1, 3) S.steer, S.sound, S.music, S.view, S.open = tonumber(t[3]) or 0, tonumber(t[4]) or 1, tonumber(t[5]) or 1, max(1, min(4, tonumber(t[6]) or 1)), max(1, min(#LEVELS, tonumber(t[7]) or 1))
  for i = 1, 12 do S.stars[i] = tonumber(t[8]:sub(i, i)) or 0 end
  for k = 1, 2 do for n, p, l in t[8 + k]:gmatch("(%u+):(%d+):(%d+)") do local b = S.best[k] if #b < 8 then b[#b + 1] = { n, tonumber(p), tonumber(l) } end end end
end
local function snd(a, b, ms, n, v) if S.sound == 1 then tone(a, b, ms, n, min(.9, v * 1.9)) end end
local later = {}
local function after(t, a, b, ms, n, v) if #later < 40 then later[#later + 1] = { t, a, b, ms, n, v } end end
local function notes(t, gap, ms, v, ...) for i, f in ipairs { ... } do after(t + (i - 1) * gap, f, f, ms, 0, v) after(t + (i - 1) * gap, f * 2, f * 2, ms * .6, 0, v * .3) end end
local chain = 1
FX = {
  tap = function() snd(1250, 1500, 28, 0, .12) end,
  turn = function() snd(620, 700, 24, .1, .06) end,
  eat = function() local s = 2 ^ (({ 0, 2, 4, 7, 9 })[chain] / 12) snd(1800, 500, 55, .85, .28) after(.05, 520 * s, 780 * s, 80, 0, .2) after(.11, 1040 * s, 1040 * s, 160, 0, .15) end,
  bug = function() snd(2200, 700, 70, .8, .3) notes(.05, .06, 130, .17, 784, 988, 1175, 1568) end,
  gem = function() notes(0, .07, 190, .15, 659, 880, 1109, 1319) snd(2600, 5200, 260, .9, .08) end,
  hello = function() notes(0, .08, 90, .1, 1175, 1568) end,
  graze = function() snd(300, 180, 60, .9, .14) end,
  crash = function() snd(170, 38, 420, .4, .5) snd(1600, 200, 300, .95, .35) notes(.3, .13, 200, .14, 494, 415, 330) end,
  clear = function() notes(0, .1, 220, .17, 523, 659, 784, 1046) notes(.44, 0, 620, .13, 1046, 1319, 1568) end,
  over = function() notes(0, .2, 320, .16, 440, 370, 311, 220) end,
  sprint = function() snd(300, 1100, 260, .8, .16) end,
  swoop = function() snd(180, 700, 900, .92, .12) end,
}
-- quiet music: a soft bass and a few plucked notes. Every place has its own chords
SONG = { meadow = { 0, 7, 9, 5 }, dune = { 0, 3, 5, 7 }, snow = { 0, 5, 9, 7 }, neon = { 0, 8, 3, 10 }, lcd = { 0, 0, 5, 7 } }
PLUCK = { 0, 12, 7, 12, 16, 12, 7, 19 }
local beat, beatT = 0, 0
local function music(dt, look, speed)
  if S.music == 0 or S.sound == 0 then return end
  beatT = beatT - dt * speed if beatT > 0 then return end beatT = beatT + .19 if beatT < 0 then beatT = 0 end beat = beat + 1
  local root = 110 * 2 ^ (SONG[look][beat // 16 % 4 + 1] / 12) local b = beat % 8
  if b == 0 or b == 5 then tone(root, root, 260, .03, .19) end
  if beat % 2 == 0 or beat % 16 == 11 then local n = PLUCK[(beat * 3 // 2) % 8 + 1] if look == "dune" and n == 16 then n = 15 end local f = root * 2 * 2 ^ (n / 12) tone(f, f, 150, 0, .085) end
  if b == 4 then tone(5000, 3000, 30, .98, .05) end
end
local function ease(t) t = max(0, min(1, t)) return 1 - (1 - t) ^ 3 end
local function pop(t) t = max(0, min(1, t)) local s = t - 1 return 1 + 2.7 * s ^ 3 + 1.7 * s ^ 2 end      -- shoots a little past, then settles
local function near_angle(a) return (a + pi) % (2 * pi) - pi end

-- 3. THE FIELD ---------------------------------------------------------
long, tufts, patch = {}, {}, {}
local G, cells, deco, boxed, L, lv = {}, {}, {}, false, LOOKS.meadow, LEVELS[1]
local eco = 1
local FAR = 18                                                 -- how far you can see, in squares
local shade = {}                                                -- every color, mixed with the haze for each distance
local function hazy(name, c) local t = {} for d = 0, FAR * 3 + 6 do t[d] = blend(c, L.fog, min(.9, (d / 3 / FAR) ^ 1.9)) end shade[name] = t end
local function boxes(l) local t = {} local w = l.walls if w == "box" then w = { "box" } end for _, b in ipairs(w) do if b == "box" then for _, q in ipairs { {0,0,W,1}, {0,H-1,W,1}, {0,1,1,H-2}, {W-1,1,1,H-2} } do t[#t + 1] = q end else t[#t + 1] = b end end return t, w[1] == "box" end
local function solid(x, y)
  x, y = floor(x), floor(y) if boxed and (x < 0 or y < 0 or x >= W or y >= H) then return true end
  return G[y % H * W + x % W]
end
local function rel(d, n) if boxed then return d end return (d + n / 2) % n - n / 2 end        -- the short way round, because open fields have no end
local function field(n)
  lv = LEVELS[n] L = LOOKS[lv.look] G, cells, deco = {}, {}, {} local b b, boxed = boxes(lv) lv.boxes = b
  for _, q in ipairs(b) do for y = q[2], q[2] + q[4] - 1 do for x = q[1], q[1] + q[3] - 1 do G[y * W + x] = true end end end
  local function open(a, c) if boxed and (a < 0 or c < 0 or a >= W or c >= H) then return false end return not solid(a, c) end
  local function chunk(x, y, w, h)                               -- up to two squares in one piece: half the work
    local e, s, o, n = false, false, false, false
    for v = y, y + h - 1 do e = e or open(x + w, v) o = o or open(x - 1, v) end for u = x, x + w - 1 do s = s or open(u, y + h) n = n or open(u, y - 1) end
    cells[#cells + 1] = { x + w / 2, y + h / 2, e, s, o, n, w / 2, h / 2 }
  end
  long, tufts, patch = {}, {}, {}
  for _, q in ipairs(b) do
    local flat, two = q[3] >= q[4], min(q[3], q[4]) == 2 and 2 or 1
    for r = 0, (flat and q[4] or q[3]) - 1, two do for p = 0, (flat and q[3] or q[4]) - 1, 6 do      -- far away one long piece is drawn, near you its short ones
      local n = min(6, (flat and q[3] or q[4]) - p) local x, y = flat and q[1] + p or q[1] + r, flat and q[2] + r or q[2] + p
      cells = {} chunk(x, y, flat and n or two, flat and two or n) local big = cells[1] cells = {}
      for u = 0, n - 1, 2 do local m = min(2, n - u) chunk(flat and x + u or x, flat and y or y + u, flat and m or two, flat and two or m) end
      big.parts = cells long[#long + 1] = big
    end end
  end
  for y = 0, H - 1 do for x = 0, W - 1 do local i = y * W + x patch[i] = (rnd() + sin(x * .9) * .3 + cos(y * 1.1 + x * .4) * .3) > .62
    if L.grass and not G[i] then local t = {} for k = 1, 3 do if rnd() < L.grass * (lv.foes > 1 and .36 or .5) then t[#t + 1] = x + .08 + rnd() * .84 t[#t + 1] = y + .08 + rnd() * .84 end end tufts[i] = t end end end
  for y = 0, H - 1 do for x = 0, W - 1 do if not G[y * W + x] and rnd() < (L.grass == 1 and .07 or .1) then deco[#deco + 1] = { x + .2 + rnd() * .6, y + .2 + rnd() * .6, rnd(3) } end end end
  spots = {} for i = 1, 46 do spots[i] = { rnd() * W, rnd() * H, .3 + rnd() * .5, .7 + rnd() * .9 } end
  shade = {} hazy("top", L.top) hazy("s1", L.side[1]) hazy("s2", L.side[2]) hazy("edge", L.edge) hazy("sq", L.floor[2]) hazy("shadow", blend(L.floor[2], L.night and BLACK or 0x10203A, L.night and .4 or .42)) hazy("d1", dim(L.side[1], .7)) hazy("d2", dim(L.side[2], .7))
end

-- 4. THE SNAKES ----------------------------------------------------------
local STEP, GAP = .12, .36                                       -- the trail is kept every STEP, a ball of the body follows every GAP
local me, foes, apples, bug, gem, gemT, bugT
local mode, sub, clock, endless, level, eaten, score, lives, combo, comboT, hurt, fx, words, view, wait = "load", 0, 0, false, 1, 0, 0, 3, 0, 0, false, {}, {}, 1, 0
local cam = { x = 0, y = 0, a = 0, h = 1, hor = 170, f = 446 }
local want, sprint, shake, jam, gulp = 0, false, 0, 0, 0
MOMENT = .85 moment, bars = 0, 0                                -- slow motion for a great bite, and the black bars of the cinema
local function snake(x, y, a, n, c)
  local s = { x = x, y = y, a = a, n = n, grow = 0, len = 0, i = 0, tx = {}, ty = {}, c = c, bulge = {} }
  for i = 420, 0, -1 do s.i = s.i + 1 s.tx[s.i % 1024], s.ty[s.i % 1024] = x - cos(a) * i * STEP, y - sin(a) * i * STEP end
  return s
end
local function crawl(s, d)                                       -- remember the way of the head
  s.len = s.len + d while s.len >= STEP do s.len = s.len - STEP s.i = s.i + 1 s.tx[s.i % 1024], s.ty[s.i % 1024] = s.x - cos(s.a) * s.len, s.y - sin(s.a) * s.len end
  if s.grow > 0 then local g = min(s.grow, d * 1.6) s.grow = s.grow - g s.n = min(150, s.n + g) end
end
local function ball(s, k)                                        -- where the k-th ball is
  local q = max(0, k * GAP - s.len) / STEP local i = floor(q) q = q - i local a, b = (s.i - i) % 1024, (s.i - i - 1) % 1024
  return s.tx[a] + (s.tx[b] - s.tx[a]) * q, s.ty[a] + (s.ty[b] - s.ty[a]) * q
end
local function touches_body(s, x, y, from, r) for k = from, floor(s.n) do local bx, by = ball(s, k) local dx, dy = rel(bx - x, W), rel(by - y, H) if dx * dx + dy * dy < r * r then return true end end return false end
local function free(far)                                         -- an empty square
  for i = 1, 60 do
    local x, y = rnd(0, W - 1) + .5, rnd(0, H - 1) + .5
    if not solid(x, y) and not (me and touches_body(me, x, y, 0, .7)) then
      local d = me and abs(rel(x - me.x, W)) + abs(rel(y - me.y, H)) or 99 local ok = d > (far or 4)
      for _, a in ipairs(apples or {}) do if abs(a[1] - x) + abs(a[2] - y) < 3 then ok = false end end
      if ok or i > 50 then return x, y end
    end
  end
  return lv.at[1] + .5, lv.at[2] + .5
end
local function begin(keep)                                      -- put the snake on the start of the level
  local at = lv.at me = snake(at[1] + .5, at[2] + .5, at[3] * pi / 2, keep or 6, 0x52C832) me.turn = 0
  want, sprint, jam, gulp, combo, comboT = 0, false, 0, 0, 0, 0
end
local function newlevel(n, demo)
  level = n field(endless and (n - 1) % #LEVELS + 1 or n) fx, words, apples, foes, bug, gem, later = {}, {}, {}, {}, nil, nil, {} gemT, bugT, eaten, hurt = 9, 0, 0, false eco = (#long > 34 or lv.foes > 1 or #long > 4 and lv.foes > 0) and 1.6 or boxed and 1.2 or 0
  begin() apples = {} for i = 1, 2 do local x, y = free() apples[i] = { x, y, real } end
  for i = 1, demo and 1 or lv.foes do local x, y = free(9) foes[i] = snake(floor(x) + .5, floor(y) + .5, rnd(0, 3) * pi / 2, 5, FOES[i]) foes[i].id = i for k = 0, 1023 do foes[i].tx[k], foes[i].ty[k] = foes[i].x, foes[i].y end end
end
local function say(s, c, big) table.insert(words, 1, { s, c or WHITE, 0, big }) words[4] = nil end

-- 5. DRAWING IN 3D ---------------------------------------------------------
-- a point: d is how far in front, s how far to the right, z how high. The camera never tilts, it only looks up or down by moving the horizon
local ca, sa, HOR, F, CH = 1, 0, 170, 446, 1
local calm, YB = 0, 480
local px, py = {}, {}
local vy = {}
local function poly(n, c, up, low)                                    -- fills a shape from top to bottom, walking down its left and right edge. px and py hold its corners
  local a, b, w, x = 9999, -9999, 9999, -9999 for i = 1, n do local y, k = py[i], px[i] vy[i] = y if y < a then a = y end if y > b then b = y end if k < w then w = k end if k > x then x = k end end
  if b < bars or a > YB or x < 0 or w > 800 then return end if b > YB then b = YB end local e = floor(b + .5) if floor(max(a, 0) + .5) >= e then return end
  for i = 2, n do local v, j = vy[i], i - 1 while j > 0 and vy[j] > v do vy[j + 1] = vy[j] j = j - 1 end vy[j + 1] = v end      -- heights of the corners in order
  local tall = b - max(a, 0) local st = tall > 15 and 4 or tall > 5 and 2 or 1
  for i = 1, n - 1 do
    local u, v = vy[i], vy[i + 1]
    if v > 0 and u < e and v - u > .05 then
      local q, l, r, sl, sr = (u + v) * .5, 1e9, -1e9, 0, 0 local x0, y0 = px[n], py[n]
      for k = 1, n do local x1, y1 = px[k], py[k] if (y0 <= q) ~= (y1 <= q) then local s = (x1 - x0) / (y1 - y0) local x = x0 + s * (q - y0) if x < l then l, sl = x, s end if x > r then r, sr = x, s end end x0, y0 = x1, y1 end
      local y, z = floor(max(u, 0) + .5), min(e, floor(v + .5))
      local m = max(abs(sl), abs(sr)) local st = st if m > 3 then st = low and 2 or 1 elseif m > .7 and st > 2 then st = low and 3 or 2 end
      do
        local w, h = up and .6 or 0, st - y % st if y + h > z then h = z - y end
        local a, b, t = l + (y + h * .5 - q) * sl - w, r + (y + h * .5 - q) * sr + w, up and 1 or 0
        if b > a then rect(a, y - t, b - a, h + t, c) end y = y + h
        if y < z then
          local g = (y + st * .5 - q) a, b = l + g * sl - w, r + g * sr + w local da, db, h = sl * st, sr * st, st + t
          for i = y - t, z - st - t, st do rect(a, i, b - a, h, c) a = a + da b = b + db end
          local k = (z - y) % st if k > 0 then local g = z - k * .5 - q a, b = l + g * sl - w, r + g * sr + w if b > a then rect(a, z - k - t, b - a, k + t, c) end end
        end
      end
    end
  end
end
local rims = {}                                                -- the bright lines along a wall, drawn after its top
local function face(da, sa_, db, sb, lo, hi, c, edge, foot)       -- an upright wall between two points on the floor
  if da < .16 then if db < .16 then return end local t = (.16 - da) / (db - da) da, sa_ = .16, sa_ + (sb - sa_) * t elseif db < .16 then local t = (.16 - db) / (da - db) db, sb = .16, sb + (sa_ - sb) * t end
  local ka, kb = F / da, F / db local xa, xb = 400 + sa_ * ka, 400 + sb * kb
  if xa < 0 and xb < 0 or xa > 800 and xb > 800 or abs(xa - xb) < .5 then return end
  local ta, tb, ba, bb = HOR + (CH - hi) * ka, HOR + (CH - hi) * kb, HOR + (CH - lo) * ka, HOR + (CH - lo) * kb
  if abs(ba - bb) < 2 then local x = min(xa, xb) rect(x, min(ta, tb), abs(xb - xa) + .6, max(ba, bb) - min(ta, tb), c)
  else px[1], py[1], px[2], py[2], px[3], py[3], px[4], py[4] = xa, ta, xb, tb, xb, bb, xa, ba poly(4, c) end
  if foot and ba - ta > 9 and abs(xa) < 2600 and abs(xb) < 2600 then local w = min(9, .045 * (ka + kb) * .5) line(xa, ba - w * .4, xb, bb - w * .4, max(3, w), foot) end      -- darker where it meets the ground
  if edge and abs(xa) < 3000 and abs(xb) < 3000 then local n = #rims rims[n + 1], rims[n + 2], rims[n + 3], rims[n + 4], rims[n + 5] = xa, ta, xb, tb, max(1, min(6, .035 * max(ka, kb))) end
end
local cd, cs = {}, {}
local function block(c, dx, dy, dist)                            -- one square of wall
  local d0, s0 = dx * ca + dy * sa, dy * ca - dx * sa
  local hx, hy = c[7], c[8] local ax, bx, ay, by = ca * hx, sa * hx, ca * hy, sa * hy       -- corners: NW, NE, SE, SW
  cd[1], cs[1] = d0 - ax - by, s0 + bx - ay cd[2], cs[2] = d0 + ax - by, s0 - bx - ay cd[3], cs[3] = d0 + ax + by, s0 - bx + ay cd[4], cs[4] = d0 - ax + by, s0 + bx + ay
  local q = min(FAR * 3 + 6, floor(dist * 3)) local hi = .55
  if c[3] and dx < -hx then face(cd[2], cs[2], cd[3], cs[3], 0, hi, shade.s1[q], shade.edge[q], shade.d1[q]) end
  if c[5] and dx > hx then face(cd[4], cs[4], cd[1], cs[1], 0, hi, shade.s1[q], shade.edge[q], shade.d1[q]) end
  if c[4] and dy < -hy then face(cd[3], cs[3], cd[4], cs[4], 0, hi, shade.s2[q], shade.edge[q], shade.d2[q]) end
  if c[6] and dy > hy then face(cd[1], cs[1], cd[2], cs[2], 0, hi, shade.s2[q], shade.edge[q], shade.d2[q]) end
  if CH > hi then                                                -- the top, cut where it would be behind you
    local n, z, j = 0, CH - hi, 4
    for i = 1, 4 do
      local di, dj = cd[i], cd[j]
      if (di < .16) ~= (dj < .16) then local t = (.16 - dj) / (di - dj) n = n + 1 px[n], py[n] = 400 + (cs[j] + (cs[i] - cs[j]) * t) * F / .16, HOR + z * F / .16 end
      if di >= .16 then n = n + 1 px[n], py[n] = 400 + cs[i] * F / di, HOR + z * F / di end
      j = i
    end
    if n > 2 then poly(n, shade.top[q], true) end
  end
  if dist < 7 then for v = 1, 4 do                                 -- the edges that look away from you
    local a, b = v == 1 and 2 or v == 2 and 3 or v == 3 and 4 or 1, v == 1 and 3 or v == 2 and 4 or v == 3 and 1 or 2
    if c[v + 2] and (v == 1 and dx > -hx or v == 2 and dy > -hy or v == 3 and dx < hx or v == 4 and dy < hy) and cd[a] > .3 and cd[b] > .3 then local ka, kb = F / cd[a], F / cd[b] local x0, x1 = 400 + cs[a] * ka, 400 + cs[b] * kb if x0 > -1500 and x0 < 2300 and x1 > -1500 and x1 < 2300 then line(x0, HOR + (CH - hi) * ka, x1, HOR + (CH - hi) * kb, 3, shade.top[q]) end end
  end end
  for i = #rims - 4, 1, -5 do line(rims[i], rims[i + 1], rims[i + 2], rims[i + 3], rims[i + 4], shade.edge[q]) end for i = #rims, 1, -1 do rims[i] = nil end
end
local function pic(name, w, frame, x, y, tint, a)                -- the stored picture that is closest in width. y is its lower edge
  local l, b, bd = PICS[name], nil, 1e9 for i = 1, #l do local q = l[i] local d = q[6] > w and q[6] / w or w / q[6] if d < bd then b, bd = q, d end end
  if x + b[2] / 2 < 0 or x - b[2] / 2 > 800 then return end sprite(I[b[1]], b[4], b[5] + frame, x - b[2] / 2, y - b[3], tint or -1, a or 1)
end
local layer, deco_, band = 0, nil, nil
local function limb(x, y, r, x1, y1, r1, c)                      -- a tapered piece: both ends have exactly the width of their joint
  local a, b = r, r1 if a > b then a, b = b, a end
  if a > 32 then
    local dx, dy = x1 - x, y1 - y local l = (dx * dx + dy * dy) ^ .5 circle(x, y, r, c) circle(x1, y1, r1, c) if l < 3 then return end dx, dy = dx / l, dy / l
    px[1], py[1], px[2], py[2], px[3], py[3], px[4], py[4] = x - dy * r, y + dx * r, x1 - dy * r1, y1 + dx * r1, x1 + dy * r1, y1 - dx * r1, x + dy * r, y - dx * r poly(4, c) return end
  if b >= a * 1.16 then line(x, y, x1, y1, a * 2, c) end
  if b < a * 1.16 then line(x, y, x1, y1, a + b, c) circle(r > r1 and x or x1, r > r1 and y or y1, b, c) return end
  if b > a * 1.03 then
    local bx, by, sx, sy = x1, y1, x, y if r > r1 then bx, by, sx, sy = x, y, x1, y1 end circle(bx, by, b, c)
    local dx, dy = bx - sx, by - sy local l = (dx * dx + dy * dy) ^ .5 if l > b * .3 then dx, dy = -dy / l, dx / l
      tri(sx + dx * a * .9, sy + dy * a * .9, bx + dx * b, by + dy * b, bx, by, c) tri(sx - dx * a * .9, sy - dy * a * .9, bx - dx * b, by - dy * b, bx, by, c) tri(sx + dx * a, sy + dy * a, bx + dx * b, by + dy * b, sx, sy, c) tri(sx - dx * a, sy - dy * a, bx - dx * b, by - dy * b, sx, sy, c) end
  end
end
local function skin(x, gy, r, x1, g1, r1, c, i, o)              -- one piece of a snake, from here to the next joint
  if r < 1.5 or max(x, x1) + r < 0 or min(x, x1) - r > 800 or gy - r * 2 > 480 then return end
  local y, y1, m = gy - r * .92, g1 - r1 * .92, r + r1
  if r < 5 then line(x, y, x1, y1, m, c) return end
  if r > 150 or r1 > 150 then circle(x, y + r * .15, r, dim(c, .5)) circle(x, y - r * .04, r * .95, c) circle(x - r * .06, y - r * .3, r * .56, blend(c, WHITE, .13)) o.big = true deco_(x, y, r, x1, y1, r1, r + r1, c, dim(c, .42), gy) o.big = nil return end      -- right in front of your eyes: simple and quick
  local mark, belly = dim(c, .42), dim(c, .7) if L.retro then mark, belly = blend(c, LCD, .3), dim(c, .7) end
  if r < 9 then line(x, y + r * .15, x1, y1 + r1 * .15, m * .95, belly) line(x, y - r * .05, x1, y1 - r1 * .05, m * .92, c)
  else limb(x, y, r, x1, y1, r1, c) local nx, ny = y - y1, x1 - x local l = (nx * nx + ny * ny) ^ .5 if l > 2 then if ny < -.35 * l or ny < .35 * l and nx < 0 then nx, ny = -nx, -ny end nx, ny = nx / l * .8, ny / l * .8 line(x + nx * r, y + ny * r, x1 + nx * r1, y1 + ny * r1, min(r, r1) * .42, belly) end end
  local a, b = o.w1, o.w2 if a then band(a) end if b then deco_(b[1], b[2], b[3], b[4], b[5], b[6], b[7], b[8], b[9], b[10]) end      -- light one piece later, pattern two pieces later: no joints
  o.w2, o.w1 = a, { x, y, r, x1, y1, r1, m, c, mark, gy, at = layer }
end
band = function(w) local r, r1, c = w[3], w[6], w[8] limb(w[1] - r * .06, w[2] - r * .3, r * .56, w[4] - r1 * .06, w[5] - r1 * .3, r1 * .56, blend(c, WHITE, .13)) end
local function rest(o) local a, b = o.w1, o.w2 if a then band(a) end for i = 1, 2 do local w = i == 1 and b or a if w then deco_(w[1], w[2], w[3], w[4], w[5], w[6], w[7], w[8], w[9], w[10]) end end o.w1, o.w2 = nil, nil end
deco_ = function(x, y, r, x1, y1, r1, m, c, mark, gy)
  local tx, ty = x1 - x, y1 - y
  if r > 9 then
    local mx, my = (x + x1) / 2, (y + y1) / 2 - r * .3 local l = (tx * tx + ty * ty) ^ .5 local ux, uy = 1, 0 if l > 2 then ux, uy = tx / l, ty / l end
    local h, w = min(l * .46, r * .85) + r * .16, r * .62                                 -- a dark diamond on the back with a bright heart
    local wx, wy = -uy * w, ux * w * .8
    tri(mx - ux * h, my - uy * h, mx + wx, my + wy, mx + ux * h, my + uy * h, mark) tri(mx - ux * h, my - uy * h, mx - wx, my - wy, mx + ux * h, my + uy * h, mark)
    if r > 15 then
      local b = blend(c, 0xF4FF9A, .5) h, wx, wy = h * .5, wx * .5, wy * .5 tri(mx - ux * h, my - uy * h, mx + wx, my + wy, mx + ux * h, my + uy * h, b) tri(mx - ux * h, my - uy * h, mx - wx, my - wy, mx + ux * h, my + uy * h, b)
      if r > (view == 3 and 36 or 26) and r < 62 then for v = -1, 1, 2 do for e = view == 3 and 1 or 0, view == 3 and 1 or 2 do                                  -- rows of scales down both sides
        local t = (e + .5) / 3 local q = r * .1 local sx, sy = x + tx * t - uy * r * .74 * v, y + ty * t + ux * r * .62 * v if sy < gy then tri(sx - q, sy, sx, sy - q, sx + q, sy, mark, .75) tri(sx - q, sy, sx, sy + q, sx + q, sy, mark, .75) end end end end
    end
    line(x - r * .3, y - r * .5, x1 - r1 * .3, y1 - r1 * .5, r * .13, WHITE, .4)
  end
end
local bins = {} for i = 0, 64 do bins[i] = {} end
local function bin(dx, dy, t, o, i) local d = floor((dx * dx + dy * dy) ^ .5 * 3.4) if d > 63 then return end local b = bins[d] local n = #b b[n + 1], b[n + 2], b[n + 3], b[n + 4], b[n + 5] = t, o, i or 0, dx, dy end
local function world()
  ca, sa, HOR, F, CH = cos(cam.a), sin(cam.a), floor(cam.hor + (shake > 0 and rnd(-3, 3) * shake or 0)), cam.f, cam.h
  flare = nil
  local cx, cy = cam.x, cam.y local FAR = FAR - eco * 2.5 - (view == 3 and 2.5 or 0)
  -- sky
  local hor = max(0, min(480, HOR))
  local lid = floor(bars) YB = 480 - lid
  if hor > 0 then
    if L.retro then rect(0, 0, 800, hor, L.sky[1]) else if HOR < 200 and lid > 8 then local q = (200 - HOR + lid) / 200 grad(0, lid, 800, max(1, HOR - lid + 1), blend(L.sky[1], L.sky[2], min(1, q)), L.sky[2]) else grad(0, HOR - 200, 800, 201, L.sky[1], L.sky[2]) end if HOR > 200 then rect(0, 0, 800, HOR - 199, L.sky[1]) end end
    if L.sun then
      local x = near_angle(.7 - cam.a) * 446 + 400 if x > -60 and x < 860 then local y = HOR - 118 circle(x, y, 46, blend(L.sky[1], L.sun, .16)) circle(x, y, 36, blend(L.sky[1], L.sun, .4)) circle(x, y, 25, L.sun) flare = not L.night and lv.look ~= 'snow' and { x, y } end
      if L.night then for i = 1, 14 do local x = near_angle(i * 2.4 - cam.a) * 446 + 400 if x > 0 and x < 800 then rect(x, HOR - 60 - i * 37 % 110, 2, 2, 0xC9D2F2) end end
      else for i = 1, 5 do local x, y = near_angle(i * 1.26 + real * .004 - cam.a) * 446 + 400, HOR - 90 - i * 41 % 70 if x > -90 and x < 890 then local c = blend(L.sky[2], WHITE, .6) rect(x - 48, y, 96, 13, c) circle(x - 48, y + 6, 6.5, c) circle(x + 48, y + 6, 6.5, c) circle(x - 14, y, 17, c) circle(x + 16, y + 1, 12, c) end end end
    end
    if L.hill then local l = PICS[L.hill][1] local o = floor(cam.a / (2 * pi) * 2800) local i, y = o // 50, HOR - l[3] + 3 for x = -(o % 50), 799, 50 do sprite(I[L.hill], 8, i % 8, x, y, -1) i = i + 1 end end
  end
  -- floor: haze to color, then the darker squares, row by row
  local top = HOR + floor(CH * F / FAR) if top > 0 and hor < top then rect(0, hor, 800, min(top, 480) - hor, L.fog) end
  local soft = floor(CH * F / 6) grad(0, top, 800, HOR + soft - top + 1, L.fog, L.floor[1]) if HOR + soft < 480 then local y = max(0, HOR + soft) if y < YB then rect(0, y, 800, YB - y, L.floor[1]) end end
  -- where the bodies are, and the shadows they throw. The light comes from the sun in the sky
  local lx, ly = -.76 * .5, -.64 * .5
  local function track(sn, from)
    local rx, ry = sn.rx or {}, sn.ry or {} sn.rx, sn.ry, sn.from = rx, ry, from local n = floor(sn.n)
    for k = from, n do local bx, by = ball(sn, k) rx[k], ry[k] = rel(bx - cx, W), rel(by - cy, H) end sn.last = n
    if L.retro then return end
    local pd, ps local m = sn == me and cam.own and 9.4 or 1                -- riding on the head you see your shadow run ahead or beside you
    for k = from, n, 2 do
      local w = k > n - 5 and .07 + (n - k) * .035 or .24 local dx, dy = rx[k] + lx * .55 * m, ry[k] + ly * .55 * m local d, s = dx * ca + dy * sa, dy * ca - dx * sa
      if d > .2 and d < 9 and abs(s) < d + .6 and k > from and pd then
        local ex, ey = d - pd, s - ps local l = (ex * ex + ey * ey) ^ .5
        if l > .01 and l < 1.5 then ex, ey = ex / l * w, ey / l * w local a, b, c1, d1 = pd - ey - ex * .3, d - ey + ex * .3, d + ey + ex * .3, pd + ey - ex * .3
          if a > .15 and b > .15 and c1 > .15 and d1 > .15 then px[1], py[1], px[2], py[2], px[3], py[3], px[4], py[4] = 400 + (ps + ex - ey * .3) * F / a, HOR + CH * F / a, 400 + (s + ex + ey * .3) * F / b, HOR + CH * F / b, 400 + (s - ex + ey * .3) * F / c1, HOR + CH * F / c1, 400 + (ps - ex - ey * .3) * F / d1, HOR + CH * F / d1 poly(4, shade.shadow[floor(d * 3)], false, true) end end
      end
      pd, ps = d > .15 and d or nil, s
    end
  end
  if me then track(me, cam.own and 0 or 1) end for _, f in ipairs(foes) do if not f.dead then track(f, 1) end end
  local function flat(dx, dy, w, h)                              -- a round shadow on the floor
    local d, s = dx * ca + dy * sa, dy * ca - dx * sa if d > .25 and d < 9 then local k = F / d local y0, y1 = HOR + CH * F / (d + h), HOR + CH * F / max(.2, d - h) rrect(400 + (s - w) * k, y0, 2 * w * k, y1 - y0, (y1 - y0) / 2, shade.shadow[floor(d * 3)]) end
  end
  for i = 1, #spots, (view == 3 and 3 or eco > 1 and 2 or 1) do local q = spots[i] local dx, dy = q[1] - cx, q[2] - cy if not boxed then dx = (dx + 15) % 30 - 15 dy = (dy + 11) % 22 - 11 end
    local d, s = dx * ca + dy * sa, dy * ca - dx * sa if d > .1 and d < 7 and s < d * .92 + 1.2 and -s < d * .92 + 1.2 then local k, h, w = F / d, q[3], q[4] local y0, y1 = HOR + CH * F / (d + h), HOR + CH * F / max(.7, d - h) if y1 > y0 and y0 < 480 then local c = d > 2.5 and blend(shade.sq[12], L.floor[1], min(1, (d - 2.5) / 4.3)) or shade.sq[12] rrect(400 + (s - w) * k, y0, 2 * w * k, y1 - y0, (y1 - y0) / 2, c) end end end
  if not L.retro then
    if me then local m = cam.own and 5.2 or .7 local hx, hy = rel(me.x - cx, W) + lx * m, rel(me.y - cy, H) + ly * m flat(hx, hy, .36, .3) if cam.own then local ux, uy = -sin(me.a) * .27, cos(me.a) * .27 flat(hx + ux, hy + uy, .13, .14) flat(hx - ux, hy - uy, .13, .14) end end for _, f in ipairs(foes) do if not f.dead then flat(rel(f.x - cx, W) + lx * .6, rel(f.y - cy, H) + ly * .6, .36, .28) end end
    for _, a in ipairs(apples) do flat(rel(a[1] - cx, W) + lx * .6, rel(a[2] - cy, H) + ly * .6, .27, .2) end
  end
  -- everything that stands on it, sorted by distance
  local lim = FAR
  for i = 1, #long do
    local g_ = long[i] local x0, y0 = g_[1] - cx, g_[2] - cy if not boxed then x0 = (x0 + 15) % 30 - 15 y0 = (y0 + 11) % 22 - 11 end
    for v = 1, boxed and 1 or 4 do                               -- an open field repeats, so a wall can be seen on both sides
      local dx, dy = x0, y0 if v == 2 or v == 4 then dx = dx > 0 and dx - 30 or dx + 30 end if v > 2 then dy = dy > 0 and dy - 22 or dy + 22 end
      if dx < lim and dx > -lim and dy < lim and dy > -lim then
        local d, s = dx * ca + dy * sa, dy * ca - dx * sa
        if d > -3.2 and s < d * .92 + 4 and -s < d * .92 + 4 and d * d + s * s < lim * lim then
          if d * d + s * s > (eco > 1 and 10 or 24) then bin(dx, dy, 1, g_)
          else
              if eco < 3 and d < 8 and not L.retro and not L.night then                       -- the shadow of a wall is its floor plan, moved away from the sun
                local sx, sy, hx, hy = dx + lx * .9, dy + ly * .9, g_[7], g_[8] local n = 0 local d0, s0 = sx * ca + sy * sa, sy * ca - sx * sa
                for q = 1, 4 do local ux, uy = (q == 1 or q == 4) and -hx or hx, q < 3 and -hy or hy cd[q], cs[q] = d0 + ux * ca + uy * sa, s0 + uy * ca - ux * sa end
                local j_ = 4 for q = 1, 4 do local di, dj = cd[q], cd[j_] if (di < .16) ~= (dj < .16) then local t = (.16 - dj) / (di - dj) n = n + 1 px[n], py[n] = 400 + (cs[j_] + (cs[q] - cs[j_]) * t) * F / .16, HOR + CH * F / .16 end if di >= .16 then n = n + 1 px[n], py[n] = 400 + cs[q] * F / di, HOR + CH * F / di end j_ = q end
                if n > 2 then poly(n, shade.shadow[max(0, floor(d * 3))]) end
              end
            local ox, oy = dx - g_[1], dy - g_[2] for j = 1, #g_.parts do local c = g_.parts[j] local dx, dy = c[1] + ox, c[2] + oy local d, s = dx * ca + dy * sa, dy * ca - dx * sa
            if d > -1.1 and s < d * .92 + 1.35 and -s < d * .92 + 1.35 then bin(dx, dy, 1, c)
            end end end
        end
      end
    end
  end
  -- grass: only the squares in front of you
  if L.grass and (view < 3 or eco < 1 or L.grass == 1) then
    local far, bx, by = 6.4 - eco * .5 - (view == 3 and .5 or 0), floor(cx), floor(cy)
    for y = by - 6, by + 6 do for x = bx - 6, bx + 6 do
      local mx, my = x + .5 - cx, y + .5 - cy local d, s = mx * ca + my * sa, my * ca - mx * sa
      if d > (view == 3 and .9 or .1) and d < far and s < d * .92 + .7 and -s < d * .92 + .7 and not (boxed and (x < 0 or y < 0 or x >= 30 or y >= 22)) then
        local t = tufts[y % 22 * 30 + x % 30]
        if t then local ox, oy = x - x % 30 - cx, y - y % 22 - cy for q = 1, view == 3 and min(3, #t) or #t, 2 do local lim = far - (q - 1) * .6 if d < lim then bin(t[q] + ox, t[q + 1] + oy, 8, t, q) end end end
      end
    end end
  end
  if eco < 3 then for i = 1, #deco do local c = deco[i] local dx, dy = rel(c[1] - cx, W), rel(c[2] - cy, H) local d, s = dx * ca + dy * sa, dy * ca - dx * sa if d > .5 and d < 7 and abs(s) < d then bin(dx, dy, 2, c) end end end
  local function body(sn, from) local rx, ry, k = sn.rx, sn.ry, max(from, sn.from) while k <= sn.last do local dx, dy = rx[k], ry[k] local d, s = dx * ca + dy * sa, dy * ca - dx * sa if d > .5 and d < FAR and abs(s) < d + .4 then bin(dx, dy, 3, sn, k) end k = k + (k + 2 <= sn.last - 6 and 2 or 1) end end
  if me then body(me, cam.own and 2 or 1) if not cam.own then bin(rel(me.x - cx, W), rel(me.y - cy, H), 4, me) end end
  for _, f in ipairs(foes) do if not f.dead then body(f, 1) bin(rel(f.x - cx, W), rel(f.y - cy, H), 4, f) end end
  for _, a in ipairs(apples) do bin(rel(a[1] - cx, W), rel(a[2] - cy, H), 5, a) end
  if bug then bin(rel(bug.x - cx, W), rel(bug.y - cy, H), 6, bug) end
  if gem then bin(rel(gem[1] - cx, W), rel(gem[2] - cy, H), 7, gem) end
  local ghost = fx[3] and me
  for q = 63, 0, -1 do local b = bins[q] layer = q
    for v = 0, #foes do local o = v == 0 and me or foes[v] if o and o.w1 and (o.w1.at > q + 2 or q == 0) then rest(o) end end
    if b[1] then
    for j = 1, #b, 5 do
      local t, o, i, dx, dy = b[j], b[j + 1], b[j + 2], b[j + 3], b[j + 4]
      if t == 1 then block(o, dx, dy, q / 3.4)
      else
        local d, s = dx * ca + dy * sa, dy * ca - dx * sa
        if d > .25 then
          local k = F / d local x, gy = 400 + s * k, HOR + CH * k local haze = d > 6 and max(.3, 1 - (d - 6) / 15) or 1
          if t == 2 then
            if L.deco == "flower" then if o[3] == 1 then line(x, gy, x, gy - .2 * k, max(1, .025 * k), 0x4E9A38) circle(x, gy - .22 * k, .075 * k, o[1] % 1 < .5 and 0xFFF2F6 or 0xFF9AC0) circle(x, gy - .22 * k, .03 * k, GOLD) end
            elseif L.deco == "rock" then local r = .07 * k * o[3] circle(x, gy - r * .3, r, blend(L.floor[2], BLACK, .22)) circle(x - r * .2, gy - r * .5, r * .7, blend(L.floor[1], WHITE, .25))
            else rect(x - .03 * k, gy - .02 * k, .06 * k, max(1, .03 * k), L.edge) end
          elseif t == 3 then
            local n = o.n local r = i > n - 6 and .27 * (.14 + max(0, n - i) * .145) or .27 for z = 1, #o.bulge do local g = o.bulge[z] - i if g > -2.5 and g < 2.5 then r = r + .11 * (1 - abs(g) / 2.5) end end
            local c = L.retro and INKY or o.c if o == me and ghost and floor(real * 6) % 2 == 0 then c = 0xEAF4FF end if haze < 1 then c = blend(c, L.fog, 1 - haze) end
            local x1, g1, k1, u = x, gy, k, nil if i < o.last then local j = i + (i + 2 <= o.last - 6 and 2 or 1) u = o.rx[j] local v = o.ry[j] local e = u * ca + v * sa if e > .5 and abs(u - dx) < 2 and abs(v - dy) < 2 then k1 = F / e x1, g1 = 400 + (v * ca - u * sa) * k1, HOR + CH * k1 end end
            skin(x, gy, r * k, x1, g1, r * k1, c, i, o)
          elseif t == 4 then
            local a = near_angle(o.a - cam.a - s / d * .8) local f = floor(a / (pi / 4) + .5) % 8 
            local hn = o == me and "head" or o.id == 1 and "redh" or "bluh" pic(hn, 1.02 * k, f, x, gy + .02 * k) if L.retro then pic(hn, 1.02 * k, f, x, gy + .02 * k, INKY, .8) end
            if (real * 1.7 + (o.id or 0)) % 1 < .3 and abs(a) > 1.2 then local tx = x + sin(a) * .62 * k line(x + sin(a) * .42 * k, gy - .12 * k, tx, gy - .1 * k, max(1, .03 * k), 0xE02050) end
          elseif t == 5 then
            local z = .08 + abs(sin(real * 2.6 + o[1])) * .12 local age = min(1, (real - o[3]) * 2.5) local w = .62 * k * pop(age)
            if not L.retro then rect(x - .05 * k, gy - 1.7 * k, .1 * k, 1.6 * k, 0xFFF0B0, .22 * haze) end
            if w > 5 then pic("apple", w, 0, x, gy - z * k, L.retro and INKY, L.retro and .92) else circle(x, gy - .3 * k, max(2, w / 2), 0xE8241C) end
          elseif t == 6 then
            local a = near_angle(o.a - cam.a - s / d * .8) local z = abs(sin(real * 16)) * .03 if not L.retro then rrect(x - .42 * k, gy - .06 * k, .84 * k, .12 * k, .06 * k, BLACK, .25) end pic("bug", .95 * k, floor(a / (pi / 4) + .5) % 8, x, gy - z * k + .02 * k, L.retro and INKY, L.retro and .85)
            ring(x, gy - .85 * k, max(3, .12 * k), max(1, .04 * k), 0xFFB43A)
          elseif t == 8 then
            local w = .42 * k if gy < 530 and not (cam.own and gy > 425 and x > 300 and x < 500) then local wx, wy = o[i], o[i + 1] local l = PICS.grass local n = w > 106 and 1 or w > 80 and 2 or w > 61 and 3 or w > 47 and 4 or w > 36 and 5 or w > 27 and 6 or 7 local v = l[n] local h = v[3]
            local f = floor(sin(real * 1.5 + wx * .8 + wy * .5) * 1.6 + 2) if f < 0 then f = 0 elseif f > 3 then f = 3 end      -- wind runs over the field in waves
            local a = min(1, (6.4 - eco * .5 - (view == 3 and .5 or 0) - (i - 1) * .6 - d) * 1.2) if a > .06 then sprite(I[v[1]], 4, f, x - v[2] / 2, gy - h + .03 * k, L.dry or -1, L.dry and a * .8 or a) end end
          elseif t == 7 then
            local z = .2 + sin(real * 3) * .07 local c = KINDS[o[3]][2] ring(x, gy - .02 * k, (.3 + (real % 1) * .25) * k * .7, max(1, .03 * k), c, 1 - real % 1) if not L.retro then rect(x - .3 * k, gy - 1.9 * k, .6 * k, 1.85 * k, c, .16) end
            if o[4] > 3 or floor(real * 8) % 2 == 0 then pic("gem", .6 * k * (.94 + .06 * sin(real * 5)), o[3] - 1, x, gy - z * k, L.retro and INKY, L.retro and .85) end
          end
        end
      end
    end
    for j = #b, 1, -1 do b[j] = nil end
  end end
end

-- 6. PLAYING ------------------------------------------------------------------
local function clearance(x, y, a, far) local c, s = cos(a), sin(a) for d = .35, far, .35 do local qx, qy = x + c * d, y + s * d if solid(qx + s * .22, qy - c * .22) or solid(qx - s * .22, qy + c * .22) then return d end for _, f in ipairs(foes) do if not f.dead and d < 2.2 and touches_body(f, qx, qy, 0, .5) then return d end end if d < 3 and touches_body(me, qx, qy, 5, .5) then return d end end return far end
local LOOK_AT = { 0, .35, -.35, .8, -.8, 1.4, -1.4, 2.2, -2.2 }
local function pilot()                                           -- steers the snake behind the menu
  local goal, gd = 0, 1e9 for _, a in ipairs(apples) do local dx, dy = rel(a[1] - me.x, W), rel(a[2] - me.y, H) if dx * dx + dy * dy < gd then gd = dx * dx + dy * dy goal = math.atan(dy, dx) end end
  local best, pick = -1e9, 0 for _, o in ipairs(LOOK_AT) do local a = me.a + o local v = clearance(me.x, me.y, a, 4) * 1.6 - abs(near_angle(goal - a)) * 1.5 - abs(o) * .3 if v < 0 then v = v * 2 end if v > best then best, pick = v, o end end
  return pick > .15 and 1 or pick < -.15 and -1 or pick / .15
end
local function die(why)
  if mode == "demo" then newlevel(level, true) return end
  mode, sub = "crash", 0 lives = lives - 1 hurt = true shake = 1 fx = {} sprint = false FX.crash() cam.own = false say(why, 0xFFB0A0)
  for i = 1, 3 do burst(400, 380, i == 2 and WHITE or LIME, 12) end
end
local function points(n, x) n = n * (fx[1] and 2 or 1) score = score + n return n end
local function eatapple(i, who)
  local a = apples[i] local x, y = free() apples[i] = { x, y, real }
  if who then who.grow = who.grow + 1 who.bulge[#who.bulge + 1] = 0 return end
  combo = min(5, comboT > 0 and combo + 1 or 1) comboT = 7 chain = combo eaten = eaten + 1 me.grow = me.grow + 2 gulp = 1
  me.bulge[#me.bulge + 1] = 0 local n = points(10 * combo + level * 2) FX.eat() burst(400, 330, 0xFF4A3A, 9) burst(400, 330, 0xFFF0B0, 5)
  say("+" .. n .. (combo > 1 and "   x" .. combo or ""), combo > 2 and GOLD or WHITE) bugT = bugT + 1 if view == 3 and combo >= 3 and moment <= 0 then moment = MOMENT end
  if bugT >= 4 and not bug then bugT = 0 local bx, by = free(5) bug = { x = bx, y = by, a = 0, t = 11, go = 0 } FX.hello() say("BONUS BUG", 0xFFA030, true) end
  if eaten >= lv.goal and not endless and mode == "play" then mode, sub = "clear", 0 cam.own = false FX.clear() bug, gem = nil, nil sprint = false for k = 1, 4 do burst(k * 160, 200, ({ GOLD, LIME, SKY, CORAL })[k], 14) end end
  if endless and eaten % 10 == 0 and mode == "play" then say("FASTER", CORAL, true) end
end
local function foe(f, dt)                                        -- the other snakes walk from square to square and think at every one
  if f.dead then f.dead = f.dead - dt if f.dead <= 0 then local x, y = free(8) local id, c = f.id, f.c for k, v in pairs(snake(x, y, rnd(0, 3) * pi / 2, 5, c)) do f[k] = v end f.id, f.dead = id, nil for k = 0, 1023 do f.tx[k], f.ty[k] = x, y end end return end
  local d = lv.speed * .72 * (fx[2] and .5 or 1) * dt local cxs, sns = floor(cos(f.a) + .5), floor(sin(f.a) + .5)
  local p, q = f.x * cxs + f.y * sns, 0 local c = floor(p - .5) + 1.5 local left = c - p                    -- way to the next middle of a square
  if left > d then f.x, f.y = f.x + cxs * d, f.y + sns * d
  else
    f.x, f.y = floor(f.x + cxs * left) + .5, floor(f.y + sns * left) + .5
    local tx, ty = 0, 0 local best = 1e9 for _, a in ipairs(apples) do local dx, dy = rel(a[1] - f.x, W), rel(a[2] - f.y, H) if abs(dx) + abs(dy) < best then best = abs(dx) + abs(dy) tx, ty = dx, dy end end
    local pick, pv = nil, -1e9
    for o = -1, 1 do local a = f.a + o * pi / 2 local ax, ay = floor(cos(a) + .5), floor(sin(a) + .5) local x, y = f.x + ax, f.y + ay
      local bad = solid(x, y) or touches_body(me, x, y, 0, .75) or touches_body(f, x, y, 1, .6) if not bad then for _, g in ipairs(foes) do if g ~= f and not g.dead and touches_body(g, x, y, 0, .7) then bad = true end end end
      if not bad then local v = ax * (tx > 0 and 1 or tx < 0 and -1 or 0) * min(3, abs(tx)) + ay * (ty > 0 and 1 or ty < 0 and -1 or 0) * min(3, abs(ty)) + (solid(x + ax, y + ay) and -1.5 or 0) + (o == 0 and .6 or 0) + rnd() * .5 if v > pv then pick, pv = a, v end end
    end
    if not pick then f.dead = 6 if mode == "play" then local n = points(100) say("TRAPPED IT  +" .. n, GOLD, true) FX.bug() end return end
    f.a = floor(pick / (pi / 2) + .5) * pi / 2
  end
  crawl(f, d) for i, a in ipairs(apples) do if abs(rel(a[1] - f.x, W)) + abs(rel(a[2] - f.y, H)) < .7 then eatapple(i, f) end end
  for i = #f.bulge, 1, -1 do f.bulge[i] = f.bulge[i] + dt * 11 if f.bulge[i] > f.n then table.remove(f.bulge, i) end end
end
local function play(dt)
  clock = clock + dt local slow = fx[2] and .6 or 1
  for k = 1, 3 do if fx[k] then fx[k] = fx[k] - dt if fx[k] <= 0 then fx[k] = nil snd(700, 350, 200, 0, .12) end end end
  comboT = max(0, comboT - dt) shake = max(0, shake - dt * 2) gulp = max(0, gulp - dt * 4)
  -- steering
  if S.steer == 1 and mode ~= "demo" then                        -- classic: quarter turns
    if want ~= 0 and me.held ~= want then me.turn = want FX.turn() end me.held = want
  else
    local w = mode == "demo" and (tick % 5 == 0 and pilot() or me.w or 0) or want me.w = w
    if want ~= 0 and me.held ~= want and mode ~= "demo" then FX.turn() end me.held = want
    me.v = (me.v or 0) + max(-9 * dt, min(9 * dt, w - (me.v or 0))) me.a = me.a + me.v * dt * 2.6 * (sprint and 1.15 or 1)
  end
  local sp = lv.speed * (endless and 1 + min(.7, eaten * .012) or 1) * slow * (sprint and 1.55 or 1) * (mode == "demo" and .8 or 1) local d = sp * dt
  local c, s = cos(me.a), sin(me.a)
  if S.steer == 1 and mode ~= "demo" then
    local ix, iy = floor(c + .5), floor(s + .5) local p = me.x * ix + me.y * iy local left = floor(p - .5) + 1.5 - p
    if left <= d + 1e-6 or left > .999 then
      local mx, my = me.x + ix * (left > .999 and 0 or left), me.y + iy * (left > .999 and 0 or left)
      if me.turn ~= 0 then me.x, me.y = floor(mx) + .5, floor(my) + .5 me.a = floor(me.a / (pi / 2) + .5) * pi / 2 + me.turn * pi / 2 me.turn = 0 ix, iy = floor(cos(me.a) + .5), floor(sin(me.a) + .5) jam = 0 end
      if solid((left > .999 or left <= d) and floor(mx) + .5 + ix or me.x, (left > .999 or left <= d) and floor(my) + .5 + iy or me.y) and not fx[3] then
        me.x, me.y = floor(mx) + .5, floor(my) + .5 d = 0 jam = jam + dt if jam > .28 then die("INTO THE WALL") return end          -- a moment to still get away, like in the old days
      else jam = 0 end
    end
    me.x, me.y = me.x + ix * d, me.y + iy * d
  else
    local r = .3 local hx, hy = solid(me.x + (c > 0 and r or -r) + c * d, me.y), solid(me.x, me.y + (s > 0 and r or -r) + s * d)
    if fx[3] or not (hx or hy) then
      if not fx[3] and solid(me.x + c * (r + d), me.y + s * (r + d)) then jam = jam + dt * 1.2 d = d * .3 else jam = max(0, jam - dt * 2) end me.x, me.y = me.x + c * d, me.y + s * d
    else                                                         -- along a wall it slides, straight into it is the end
      local head = max(hx and abs(c) or 0, hy and abs(s) or 0)
      if head > .8 or hx and hy then jam = jam + dt d = 0 else
        jam = max(0, jam - dt) if hx then local t = s > 0 and pi / 2 or -pi / 2 me.a = me.a + near_angle(t - me.a) * min(1, dt * 7) me.y = me.y + s * d else local t = c > 0 and 0 or pi me.a = me.a + near_angle(t - me.a) * min(1, dt * 7) me.x = me.x + c * d end
        if tick % 5 == 0 and mode == "play" then FX.graze() burst(want < 0 and 250 or 550, 380, L.edge, 2) end
      end
    end
    if jam > .2 then die("INTO THE WALL") return end
    for q = 0, 3 do local ox, oy = ({ .24, 0, -.24, 0 })[q + 1], ({ 0, .24, 0, -.24 })[q + 1] if not fx[3] and solid(me.x + ox, me.y + oy) then me.x, me.y = me.x - ox * .2, me.y - oy * .2 end end
  end
  crawl(me, d) for i = #me.bulge, 1, -1 do me.bulge[i] = me.bulge[i] + dt * 14 if me.bulge[i] > me.n then table.remove(me.bulge, i) end end
  if not fx[3] and d > 0 and tick % 2 == 0 then              -- every other picture is often enough
    if touches_body(me, me.x, me.y, 4, .3) then die("YOU BIT YOURSELF") return end
    for _, f in ipairs(foes) do if not f.dead and touches_body(f, me.x, me.y, 0, .46) then die("INTO ANOTHER SNAKE") return end end
  end
  if fx[3] and fx[3] < .1 and solid(me.x, me.y) then fx[3] = .1 end           -- never turn solid inside a wall
  for i, a in ipairs(apples) do local dx, dy = rel(a[1] - me.x, W), rel(a[2] - me.y, H) if dx * dx + dy * dy < .42 then eatapple(i) end end
  if mode == "clear" then return end
  for _, f in ipairs(foes) do foe(f, dt) end
  if bug then
    bug.t = bug.t - dt bug.go = bug.go - dt * 1.7 * slow
    if bug.go <= 0 then bug.go = 1 local bx, by, bv = 0, 0, -1e9 for q = 0, 3 do local x, y = bug.x + ({ 1, 0, -1, 0 })[q + 1], bug.y + ({ 0, 1, 0, -1 })[q + 1] if not solid(x, y) then local v = abs(rel(x - me.x, W)) + abs(rel(y - me.y, H)) + rnd() * 2.6 if v > bv then bx, by, bv = x, y, v end end end if bv > -1e9 then bug.tx, bug.ty = bx, by else bug.tx, bug.ty = bug.x, bug.y end bug.x, bug.y = floor(bug.x) + .5, floor(bug.y) + .5 end
    local dx, dy = bug.tx - bug.x, bug.ty - bug.y local l = (dx * dx + dy * dy) ^ .5 if l > .02 then local m = min(l, dt * 1.7 * slow) bug.x, bug.y = bug.x + dx / l * m, bug.y + dy / l * m bug.a = bug.a + near_angle(math.atan(dy, dx) - bug.a) * min(1, dt * 9) end
    local dx, dy = rel(bug.x - me.x, W), rel(bug.y - me.y, H)
    if dx * dx + dy * dy < .6 then local n = points(40 + floor(bug.t) * 10) if view == 3 then moment = MOMENT end FX.bug() say("BUG  +" .. n, 0xFFA030, true) burst(400, 330, 0xFF9A20, 18) me.grow = me.grow + 1 gulp = 1 me.bulge[#me.bulge + 1] = 0 bug = nil elseif bug.t <= 0 then bug = nil end
  end
  if gem then
    gem[4] = gem[4] - dt local dx, dy = rel(gem[1] - me.x, W), rel(gem[2] - me.y, H)
    if dx * dx + dy * dy < .5 then
      local k = gem[3] FX.gem() say(KINDS[k][1], KINDS[k][2], true) burst(400, 330, KINDS[k][2], 18) gem = nil
      if k <= 3 then fx[k] = KINDS[k][3] elseif k == 4 then me.n = max(5, me.n * .55) me.grow = 0 else lives = min(5, lives + 1) end
    elseif gem[4] <= 0 then gem = nil end
  else gemT = gemT - dt if gemT <= 0 and mode == "play" then gemT = 13 + rnd(6) local x, y = free(4) local k = rnd(9) k = k <= 2 and 1 or k <= 4 and 2 or k <= 6 and 3 or k <= 8 and 4 or 5 if k == 5 and lives >= 3 then k = 1 end if k == 4 and me.n < 14 then k = 3 end gem = { x, y, k, 13 } FX.hello() end end
end
local function camera(dt)                                        -- three places for the eye, and long flights between them
  local x, y, a, h, hor, f
  if mode == "demo" then a = real * .16 x, y, h, hor, f = me.x - cos(a) * 3.3 + sin(a) * 1.25, me.y - sin(a) * 3.3 - cos(a) * 1.25, 1.9, 96, 446
  elseif mode == "crash" or mode == "clear" or mode == "ready" and sub < 1.3 then
    local spin = mode == "clear" and sub * .9 or mode == "crash" and sub * .5 or -2.2 * (1.3 - sub) a = me.a + spin
    if mode == "ready" then x, y, h, hor, f = me.x - cos(a) * 5, me.y - sin(a) * 5, 4.4, -40, 446 else x, y, h, hor, f = me.x - cos(a) * 3.1, me.y - sin(a) * 3.1, 2.1, 60, 446 end
  elseif view == 3 then                                          -- cinema: a camera that glides, leans out in turns, and comes close for the best moments
    local near = moment > 0 and min(1, moment * 3, (MOMENT - moment) * 5) or 0 cam.swing = (cam.swing or 0) + ((me.v or 0) * -.55 - (cam.swing or 0)) * min(1, dt * 1.6)
    a = me.a + cam.swing + sin(real * .31) * .34 + near * .75 local r = 3.7 + sin(real * .23) * .4 - near * 1.2 h = 1.78 + sin(real * .27 + 1) * .3 - near * .62
    local ax, ay = me.x + cos(me.a) * .5, me.y + sin(me.a) * .5 x, y = ax - cos(a) * r, ay - sin(a) * r f = sprint and 390 or 452 + near * 70 hor = 286 - f * h / r
  elseif view == 2 then a = me.a x, y, h, hor, f = me.x - cos(a) * 2.7, me.y - sin(a) * 2.7, 2, 78, 430
  else a = me.a x, y, h, hor, f = me.x - cos(a) * .35, me.y - sin(a) * .35, .98, 168, sprint and 372 or fx[2] and 480 or 432 end
  local k = min(1, dt * (mode == "play" and (view == 1 and 14 or 7) or mode == "demo" and 20 or 3.4)) if mode == "play" and view == 3 then k = min(1, dt * 5) end
  if cam.cut then k = 1 cam.cut = nil end
  cam.x, cam.y, cam.h, cam.hor, cam.f = cam.x + rel(x - cam.x, W) * (mode == "play" and view == 1 and 1 or k), cam.y + rel(y - cam.y, H) * (mode == "play" and view == 1 and 1 or k), cam.h + (h - cam.h) * k, cam.hor + (hor - cam.hor) * k, cam.f + (f - cam.f) * min(1, dt * 6)
  cam.a = cam.a + near_angle(a - cam.a) * min(1, k * (S.steer == 1 and .8 or 1.2)) cam.own = mode == "play" and view == 1 and cam.h < 1.12
end

-- 7. ON THE GLASS -----------------------------------------------------------------
local BL, BR, BS = { 76, 402, 62 }, { 724, 402, 62 }, { 740, 276, 40 }
local function panel(x, y, w, h, r) rrect(x, y, w, h, r or 18, GLASS) end
local function heart(x, y, s, c) circle(x - s * .27, y, s * .3, c) circle(x + s * .27, y, s * .3, c) tri(x - s * .53, y + s * .12, x + s * .53, y + s * .12, x, y + s * .62, c) end
local function star(x, y, r, c) circle(x, y, r * .46, c) for i = 0, 4 do local a = i * 1.2566 - pi / 2 tri(x + cos(a) * r, y + sin(a) * r, x + cos(a + .68) * r * .5, y + sin(a + .68) * r * .5, x + cos(a - .68) * r * .5, y + sin(a - .68) * r * .5, c) end end
local function phone(x, y, k, snakes)                             -- the field like on an old phone
  if snakes then local w, h, c = W * k, H * k, 0x16202A rrect(x - 6, y - 6, w + 12, 10, 5, c) rrect(x - 6, y + h - 4, w + 12, 10, 5, c) rect(x - 6, y - 1, 6, h + 2, c) rect(x + w, y - 1, 6, h + 2, c) else rrect(x - 6, y - 6, W * k + 12, H * k + 12, 9, 0x16202A) end rect(x - 1, y - 1, W * k + 2, H * k + 2, LCD)
  for _, b in ipairs(lv.boxes) do rect(x + b[1] * k, y + b[2] * k, b[3] * k - .5, b[4] * k - .5, INKY) end
  if not snakes then return end
  local function dot(px_, py_, c, m) rect(x + floor(px_ % W) * k + (m or 0), y + floor(py_ % H) * k + (m or 0), k - .6 - 2 * (m or 0), k - .6 - 2 * (m or 0), c) end
  if k > 9 then                                                  -- the big phone screen: 60 pictures a second, so the snakes glide
    local function worm(s, c) for i = 0, floor(s.n), s.n > 60 and 2 or 1 do local a, b = ball(s, i) local r = i > s.n - 4 and k * .3 or k * .4 rect(max(x, x + a % W * k - r), max(y, y + b % H * k - r), r * 2, r * 2, c) end end
    for _, f in ipairs(foes) do if not f.dead then worm(f, 0x7A8A5C) end end worm(me, INKY)
  else
  for _, f in ipairs(foes) do if not f.dead then for i = 0, floor(f.n), 2 do local a, b = ball(f, i) dot(a, b, 0x7A8A5C) end end end
  for i = 0, floor(me.n), me.n > 40 and 3 or 2 do local a, b = ball(me, i) dot(a, b, INKY) end end
  local on = floor(real * 4) % 2 == 0
  for _, a in ipairs(apples) do local ax, ay = x + (a[1] % W) * k, y + (a[2] % H) * k circle(ax, ay, on and k * .7 or k * .5, 0xC03020) end
  if bug then local ax, ay = x + (bug.x % W) * k, y + (bug.y % H) * k rect(ax - k * .8, ay - k * .5, k * 1.6, k, on and 0xB06010 or INKY) end
  if gem and on then dot(gem[1], gem[2], 0x3050B0) end
  local hx, hy = x + me.x % W * k, y + me.y % H * k circle(hx, hy, k * .8, INKY) line(hx, hy, hx + cos(me.a) * k * 1.9, hy + sin(me.a) * k * 1.9, 2, INKY)
end
local function arrowbutton(b, d, on)
  local r = b[3] if on then circle(b[1], b[2], r - 1, LIME) end ring(b[1], b[2], r, 4, on and WHITE or GLASS, on and 1 or .55) ring(b[1], b[2], r - 3, 2, WHITE, .9)
  if not on then line(b[1] - d * 10, b[2] - 23, b[1] + d * 13, b[2], 16, GLASS, .55) line(b[1] + d * 13, b[2], b[1] - d * 10, b[2] + 23, 16, GLASS, .55) end
  line(b[1] - d * 10, b[2] - 23, b[1] + d * 13, b[2], 10, on and GLASS or WHITE) line(b[1] + d * 13, b[2], b[1] - d * 10, b[2] + 23, 10, on and GLASS or WHITE)
end
local shown, bump = 0, 0
local function hud(dt)
  local e = ease((sub or 1) * 2) if mode ~= "ready" then e = 1 end local up = (1 - e) * -90
  if shown < score then shown = min(score, shown + max(1, (score - shown) * dt * 9)) bump = 1 end bump = max(0, bump - dt * 5)
  -- score and lives
  if view == 3 then
    text(floor(shown + .5), 92, 5, 26, bump > .2 and GOLD or WHITE) for i = 1, lives do heart(196 + i * 19, 10, 15, CORAL) end
    text((endless and eaten or eaten .. ' / ' .. lv.goal) .. (endless and ' EATEN' or ' APPLES'), 330, 9, 19, WHITE) if comboT > 0 and combo > 1 then text('x' .. combo, 500, 5, 26, GOLD) end
    if not endless then rect(0, 36, 800 * min(1, eaten / lv.goal), 2, LIME) end
  else
  panel(92, 14 + up, 178, 58) text("SCORE", 110, 20 + up, 12, SOFT) text(floor(shown + .5), 110, 33 + up, 28 , bump > .2 and GOLD or WHITE) for i = 1, max(3, lives) do heart(228 - (i > 3 and 0 or 0) + ((i - 1) % 3) * 17 - 8, 30 + up + (i > 3 and 22 or 0), 15, i <= lives and CORAL or 0x2A3A4C) end
  -- the goal
  local gx = 284 panel(gx, 14 + up, 170, 58) pic("apple", 38, 0, gx + 28, 62 + up)
  if endless then text("EATEN", gx + 54, 20 + up, 12, SOFT) text(eaten, gx + 54, 33 + up, 28, WHITE) else
    text(eaten .. " / " .. lv.goal, gx + 54, 18 + up, 25, WHITE) rrect(gx + 54, 54 + up, 100, 7, 3, 0x24344A) if eaten > 0 then rrect(gx + 54, 54 + up, max(7, 100 * eaten / lv.goal), 7, 3, LIME) end end
  if comboT > 0 and combo > 1 then local w = 78 panel(gx + 180, 14 + up, w, 58) mid("x" .. combo, gx + 180 + w / 2, 36 + up, 28, GOLD) rrect(gx + 192, 57 + up, 54, 5, 2, 0x24344A) rrect(gx + 192, 57 + up, max(4, 54 * comboT / 7), 5, 2, GOLD) end
  -- the map
  if view < 4 then phone(634 - up, 22, 5, true) end end
  -- what is working right now
  local n = 0 for k = 1, 3 do if fx[k] then local x, y = 40, 122 + n * 52 circle(x + 4, y, 23, GLASS) ring(x + 4, y, 23, 3, 0x24344A) local q = fx[k] / KINDS[k][3] for i = 0, floor(q * 20) do local a = -pi / 2 + i / 20 * 2 * pi circle(x + 4 + cos(a) * 21.5, y + sin(a) * 21.5, 2.2, KINDS[k][2]) end pic("gem", 24, k - 1, x + 4, y + 13) n = n + 1 end end
  if bug then panel(300, 82, 200, 30, 15) pic("bug", 36, 2, 324, 108) rrect(350, 94, 134, 7, 3, 0x24344A) rrect(350, 94, max(7, 134 * bug.t / 11), 7, 3, 0xFF9A20) end
  -- arrows to an apple you can't see
  if mode == "play" and view < 4 then local bd, bx, by = 1e9 for _, a in ipairs(apples) do local dx, dy = rel(a[1] - me.x, W), rel(a[2] - me.y, H) local d = dx * dx + dy * dy if d < bd then bd, bx, by = d, dx, dy end end
    local a = near_angle(math.atan(by, bx) - cam.a) if abs(a) > .76 then local s = a > 0 and 1 or -1 local x, y, q = 400 + s * 352 + s * sin(real * 7) * 6, 222, 13 circle(x - s * 34, y, 19, GLASS, .7) pic("apple", 28, 0, x - s * 34, y + 14) line(x - s * 6, y - q, x + s * 8, y, 7, CORAL) line(x + s * 8, y, x - s * 6, y + q, 7, CORAL) end end
  -- buttons
  arrowbutton(BL, -1, want < 0) arrowbutton(BR, 1, want > 0)
  local b = BS circle(b[1], b[2], b[3], sprint and GOLD or GLASS) ring(b[1], b[2], b[3], 3, GOLD, .9) for i = 0, 1 do local x = b[1] - 9 + i * 13 line(x - 5, b[2] - 11, x + 6, b[2], 6, sprint and GLASS or GOLD) line(x + 6, b[2], x - 5, b[2] + 11, 6, sprint and GLASS or GOLD) end
  panel(18, 292, 78, 32, 16) mid(({ "HEAD", "CHASE", "CINEMA", "PHONE" })[view], 57, 308, 15, WHITE)
end
local function banners(dt)                                       -- words that jump in and float away
  for i = #words, 1, -1 do local q = words[i] q[3] = q[3] + dt if q[3] > (q[4] and 1.7 or 1.1) then table.remove(words, i) elseif i <= 2 then
    local long, t = q[4] and 1.7 or 1.1, q[3] local a = min(1, (long - t) * 4) local y = (mode == "crash" and 186 or 150) + (i - 1) * 44 + (1 - pop(t * 5)) * 30 - t * 12
    if q[4] then local w = textw(q[1], 28) + 56 w = w * min(1, .3 + t * 6) rrect(400 - w / 2, y - 23, w, 46, 23, GLASS, .82 * a) rect(400 - w / 2 + 22, y + 18, w - 44, 3, q[2], a) if t > .1 then mid(q[1], 400, y - 1, 28, q[2], a) end
    else mid(q[1], 402, y + 2, 28, BLACK, .5 * a) mid(q[1], 400, y, 28, q[2], a) end end end
end
local flies = {} for i = 1, 26 do flies[i] = { rnd(), rnd(), rnd() * 6, .5 + rnd() * .5 } end
air = function(dt)                                               -- what floats in the air. It moves with the camera, so it feels deep
  if L.retro then return end local pan = cam.a * 446
  if flare then local fx_, fy = 400 - flare[1], 240 - flare[2] for i = 1, 4 do local t = ({ .55, .9, 1.35, 1.7 })[i] circle(flare[1] + fx_ * t, flare[2] + fy * t, ({ 9, 20, 7, 26 })[i], ({ 0xFFF2B0, 0xA8F0C0, 0xFFD0A0, 0xBFE0FF })[i], .16) end end
  if lv.look == "snow" then for i = 1, 26 do local q = flies[i] local x, y = (q[1] * 900 - pan * q[4] + sin(real + q[3]) * 14) % 900 - 50, (q[2] * 460 + real * 58 * q[4]) % 460 local s = 2 + q[4] * 3 rrect(x, y, s, s, s / 2, WHITE, .85) end
  elseif L.night then for i = 1, 14 do local q = flies[i] local x, y = (q[1] * 900 - pan * q[4] + sin(real * .7 + q[3]) * 40) % 900 - 50, 150 + q[2] * 230 + sin(real * .9 + q[3] * 2) * 24 local a = .5 + .5 * sin(real * 2 + q[3]) circle(x, y, 5, i % 2 == 0 and L.edge or 0xFF6AD0, a * .3) circle(x, y, 2, WHITE, .3 + a * .6) end
  elseif lv.look == "dune" then for i = 1, 14 do local q = flies[i] local x, y = (q[1] * 900 - pan * q[4] + real * 90 * q[4]) % 900 - 50, 130 + q[2] * 300 + sin(real * 1.3 + q[3]) * 8 rect(x, y, 10 * q[4], 2, 0xFFE9C4, .6) end
  else for i = 1, 10 do local q = flies[i] local x, y = (q[1] * 900 - pan * q[4] + sin(real * .5 + q[3]) * 30) % 900 - 50, 130 + q[2] * 280 + sin(real * .8 + q[3]) * 16 circle(x, y, 1.6, 0xFFFBD8, .75) end      -- pollen
    for i = 1, 3 do local q = flies[i + 12] local x, y = (q[1] * 1100 - pan + sin(real * .6 + q[3]) * 90 + real * 16) % 1100 - 150, 205 + q[2] * 90 + sin(real * 1.7 + q[3]) * 22 local w, c = abs(sin(real * 9 + q[3])) * 9 + 2, ({ 0xFFD23C, 0xFF8AC4, 0x7AB8FF })[i]      -- butterflies
      tri(x, y, x - w, y - 9, x - w * .9, y + 3, c) tri(x, y, x + w, y - 9, x + w * .9, y + 3, c) tri(x, y, x - w * .7, y + 8, x - w * .2, y + 3, dim(c, .8)) tri(x, y, x + w * .7, y + 8, x + w * .2, y + 3, dim(c, .8)) line(x, y - 4, x, y + 5, 2, 0x2A2A30) end
  end
end
local bits = {}
local function blades(dt)                                        -- cut grass, dust or snow beside the head
  local c = L.grass == 1 and { 0x8FD455, 0x5FA83C, 0xC4E070 } or L.retro and { INKY } or { blend(L.floor[1], WHITE, .4), L.floor[2] }
  if mode == "play" and not L.night and #bits < 16 and rnd() < dt * (sprint and 34 or 13) then local s = rnd() < .5 and -1 or 1 bits[#bits + 1] = { 400 + s * rnd(70, 125), 452 - rnd(40), s * rnd(60, 210), -rnd(90, 260), 1, rnd() * 6, c[rnd(#c)], rnd(5, 11) } end
  for i = #bits, 1, -1 do local b = bits[i] b[1], b[2], b[4], b[5], b[6] = b[1] + b[3] * dt, b[2] + b[4] * dt, b[4] + 420 * dt, b[5] - dt * 1.25, b[6] + dt * 9 if b[5] <= 0 then table.remove(bits, i) else local x, y = cos(b[6]) * b[8], sin(b[6]) * b[8] line(b[1] - x, b[2] - y, b[1] + x, b[2] + y, L.grass == 1 and 3 or 5, b[7], min(1, b[5] * 2)) end end
end
local function myhead()                                          -- your own head, right under the camera
  local k = me.v and max(-1, min(1, me.v)) or 0 if S.steer == 1 then k = max(-1, min(1, near_angle(me.a - cam.a) * 2)) end
  local f = k < -.35 and 0 or k > .35 and 2 or 1 local x, y = 400 + k * 16 + sin(real * 2.6) * 2, 480 - 121 + sin(real * 1.9) * 1.6 + gulp * 14 - (sprint and 8 or 0)
  if real % 2.3 < .42 then local t = sin((real % 2.3) / .42 * pi) local tx, ty = x + (f - 1) * 22, y + 8 line(tx, ty, tx + (f - 1) * 8 * t, ty - 44 * t, 6, 0xE8264E) line(tx + (f - 1) * 8 * t, ty - 44 * t, tx - 9 * t + (f - 1) * 10, ty - 62 * t, 4, 0xE8264E) line(tx + (f - 1) * 8 * t, ty - 44 * t, tx + 9 * t + (f - 1) * 10, ty - 62 * t, 4, 0xE8264E) end
  sprite(I.me, 3, f, x - 125, y) if L.retro then sprite(I.me, 3, f, x - 125, y, INKY, .72) elseif fx[3] then sprite(I.me, 3, f, x - 125, y, 0xEAF4FF, .4 + sin(real * 8) * .15) end
end
local function oldphone()                                        -- the whole game like in 1998
  local c = 0x24384C rect(0, 0, 800, 90, c) rect(0, 90, 145, 374, c) rect(655, 90, 145, 374, c) rect(0, 464, 800, 16, c) phone(145, 90, 17, true)
end

-- 8. MENUS ------------------------------------------------------------------------------
local since, card, letters, cur, tab = 0, 1, { 1, 1, 1 }, 1, 1
local function go(m) mode, since, still = m, 0, nil P.sx = -99 end
local function key(x, y, w, h, s, c, tc, size, delay)            -- a round button that slides in and gives a little when pressed
  local e = pop((since - (delay or 0)) * 3.2) if since < (delay or 0) then return false end y = y + (1 - e) * 40
  local on = P.on and inside(P.sx, P.sy, x, y, w, h) and inside(P.x, P.y, x, y, w, h) if on then x, y, w, h = x + 3, y + 3, w - 6, h - 6 end
  local r = min(22, h / 2) rrect(x, y + 5, w, h, r, dim(c, .55)) rrect(x, y, w, h, r, c) rrect(x + r * .6, y + 4, w - r * 1.2, 3, 1, blend(c, WHITE, .45)) mid(s, x + w / 2, y + h / 2, size or 25, tc or GLASS)
  local hit = P.rel and inside(P.sx, P.sy, x, y, w, h) and inside(P.x, P.y, x, y, w, h) if hit then FX.tap() end return hit
end
local function sheet(x, y, w, h) local e = ease(since * 3.5) y = y + (1 - e) * 60 rrect(x, y + 6, w, h, 28, 0x060D16) rrect(x, y, w, h, 28, 0x122236) rrect(x + 24, y + 3, w - 48, 2, 1, 0x35506E) return y end
local function startgame(n, e) endless = e score, shown, lives, clock = 0, 0, 3, 0 newlevel(n) view = S.view moment = 0 go("ready") sub = 0 cam.cut = true FX.swoop() end
local function rank() local b, p = S.best[endless and 2 or 1], 1 for _, q in ipairs(b) do if q[2] >= score then p = p + 1 end end return score > 0 and p <= 8 and p or nil end
local function finish() mode, since = "over", 0 FX.over() stats_rank = rank() if stats_rank then for i = 1, 3 do letters[i] = max(1, min(26, (S.name:byte(i) or 65) - 64)) end cur = 1 end end
local function record()
  if not stats_rank then return end local n = "" for i = 1, 3 do n = n .. string.char(64 + letters[i]) end S.name = n
  table.insert(S.best[endless and 2 or 1], stats_rank, { n, score, level }) S.best[endless and 2 or 1][9] = nil stats_rank = nil store()
end
local function stage(dt) play(dt) camera(dt) world() end
local function frozen(dt) if still ~= mode then stage(dt) rect(0, 0, 800, 480, 0x0A1622, .55) grab() still = mode else paste() end end      -- behind a sheet the picture stands still
local MENU
MENU = {
  demo = function(dt)
    stage(dt) 
    local e = pop(since * 1.8) draw(I.wLogo, 330 - 217 , 40 - (1 - e) * 140) if since > .4 then local w = 356 * ease(since * 2 - .8) rrect(331 - w / 2, 111, w, 28, 14, GLASS) if since > .8 then mid("the classic, through the eyes of the snake", 331, 125, 17, WHITE) end end
    if key(56, 160, 250, 64, "PLAY", LIME, GLASS, 33, .15) then go("levels") end
    if key(56, 240, 250, 54, "ENDLESS", GOLD, GLASS, 25, .23) then go("pick") end
    if key(56, 310, 119, 50, "SCORES", 0x2F6BDA, WHITE, 20, .31) then tab = 1 go("scores") end
    if key(187, 310, 119, 50, "OPTIONS", 0x35506E, WHITE, 20, .36) then go("options") end
    local b = S.best[1][1] if b and since > .6 then rrect(56, 384, 250, 44, 22, GLASS, .7) star(82, 406, 12, GOLD) text("Best  " .. b[1] .. "  " .. b[2], 104, 394, 20, WHITE) end
  end,
  levels = function(dt, pick)
    rect(0, 0, 800, 480, 0x0E1C2C) for i = 0, 7 do local x = (i * 130 + real * 14) % 1040 - 130 circle(x, 60 + i * 53 % 400, 46, 0x122438) end
    text(pick and "Endless: choose a field" or "Choose a level", 96, 24, 28, WHITE) local sum = 0 for i = 1, 12 do sum = sum + S.stars[i] end star(690, 42, 14, GOLD) text(sum .. " / 36", 710, 30, 20, WHITE)
    for i, l in ipairs(LEVELS) do
      local d = (i - 1) * .025 local e = pop((since - d) * 3.4) if since > d then
        local x, y, no = 22 + (i - 1) % 4 * 191, 84 + (i - 1) // 4 * 128 + (1 - e) * 50, i > S.open local on = P.on and inside(P.sx, P.sy, x, y, 183, 120)
        rrect(x, y, 183, 120, 18, on and 0x2A4668 or 0x1A3048) lv = l lv.boxes = lv.boxes or boxes(l) rrect(x + 10, y + 10, 106, 80, 7, no and 0x2A3A3C or LCD) for _, b in ipairs(lv.boxes) do rect(x + 16 + b[1] * 3.13, y + 15 + b[2] * 3.18, b[3] * 3.13, b[4] * 3.18, no and 0x1A2628 or INKY) end
        if no then local cx, cy = x + 63, y + 52 ring(cx, cy - 9, 10, 4, 0x8FA6B8) rrect(cx - 13, cy - 7, 26, 20, 5, 0x8FA6B8) else for k = 1, 3 do star(x + 134 + (k - 1) * 16, y + 76, 9, k <= S.stars[i] and GOLD or 0x2C4560) end for k = 1, l.foes do circle(x + 122 + k * 17, y + 52, 6, FOES[k]) end end
        text(i, x + 126, y + 6, 33, no and 0x4A6078 or WHITE) text(l.name, x + 12, y + 95, 15, no and 0x5A7088 or 0xD6E4F2)
        if P.rel and inside(P.sx, P.sy, x, y, 183, 120) and inside(P.x, P.y, x, y, 183, 120) then if no then snd(220, 160, 120, .1, .15) else FX.tap() startgame(i, pick) return end end
      end end
  end,
  pick = function(dt) MENU.levels(dt, true) end,
  scores = function(dt)
    frozen(dt) local y = sheet(150, 20, 500, 440) mid("SCOREBOARD", 400, y + 34, 28, WHITE)
    for k = 1, 2 do local x = 186 + (k - 1) * 218 rrect(x, y + 60, 210, 40, 20, tab == k and LIME or 0x20364E) mid(k == 1 and "Adventure" or "Endless", x + 105, y + 80, 20, tab == k and GLASS or 0xB8CADC) if P.rel and inside(P.x, P.y, x, y + 60, 210, 40) and tab ~= k then tab = k since = .3 FX.tap() end end
    for i = 1, 8 do local b, q = S.best[tab][i], y + 110 + (i - 1) * 40 local e = ease((since - .1 - i * .04) * 4) if e > 0 then
      local x = 180 + (1 - e) * 60 rrect(x, q, 440, 35, 12, i % 2 == 0 and 0x152A42 or 0x1A3048) local c = i == 1 and GOLD or i == 2 and 0xD6E0EA or i == 3 and 0xE09A5A or 0x2C4560 circle(x + 22, q + 17, 13, c) mid(i, x + 22, q + 17, 15, i < 4 and GLASS or WHITE)
      if b then text(b[1], x + 54, q + 5, 20, WHITE) text("level " .. b[3], x + 170, q + 8, 15, SOFT) text(b[2], x + 424, q + 4, 22, i == 1 and GOLD or WHITE, "right") else text("- - -", x + 54, q + 5, 20, 0x3C5670) end end end
  end,
  options = function(dt)
    frozen(dt) local y = sheet(170, 40, 460, 400) mid("OPTIONS", 400, y + 38, 28, WHITE)
    local rows = { { "Steering", S.steer == 1 and "Classic turns" or "Free", function() S.steer = 1 - S.steer end }, { "Camera", ({ "On the head", "Behind", "Cinema", "Old phone" })[S.view], function() S.view = S.view % 4 + 1 end }, { "Sound", S.sound == 1 and "On" or "Off", function() S.sound = 1 - S.sound end }, { "Music", S.music == 1 and "On" or "Off", function() S.music = 1 - S.music end } }
    for i, r in ipairs(rows) do local q = y + 74 + (i - 1) * 62 rrect(196, q, 408, 52, 16, 0x1A3048) text(r[1], 218, q + 14, 20, 0xD6E4F2) local on = r[2] ~= "Off" rrect(420, q + 7, 172, 38, 19, on and LIME or 0x35506E) mid(r[2], 506, q + 26, 20, on and GLASS or WHITE) if P.rel and inside(P.x, P.y, 196, q, 408, 52) and inside(P.sx, P.sy, 196, q, 408, 52) then r[3]() FX.tap() store() end end
    mid(S.steer == 1 and "One tap is a quarter turn, like on the old phones" or "Hold an arrow to turn, let go to go straight", 400, y + 344, 17, SOFT)
  end,
}
local function hands()
  want, sprint = 0, sprint local t, b = { touches() }, false
  for i = 1, #t, 2 do local x, y = t[i], t[i + 1] if (x - BS[1]) ^ 2 + (y - BS[2]) ^ 2 < 54 ^ 2 then b = true elseif y > 330 then if x < 330 then want = -1 elseif x > 470 then want = 1 end end end
  if b and not sprint then FX.sprint() end sprint = b
end
function Down(x, y) if mode == "play" and inside(x, y, 10, 284, 96, 48) then view = view % 4 + 1 S.view = view cam.swing = 0 FX.tap() end end
function Start() restore() end
function Back()
  if mode == "play" or mode == "ready" then mode, since = "pause", 0 return true end
  if mode == "pause" or mode == "crash" or mode == "clear" or mode == "won" then if endless and score > 0 then finish() else endless = false newlevel(1, true) cam.cut = true go("levels") end return true end
  if mode == "over" then record() endless = false newlevel(rnd(1, min(S.open, 10)), true) cam.cut = true go("demo") return true end
  if mode == "demo" or mode == "load" then return false end
  if mode == "levels" or mode == "pick" then newlevel(1, true) cam.cut = true end go("demo") return true
end
function Frame(dt)
  dt = min(dt, .1) real = real + dt since = since + dt tick = tick + 1
  for i = #later, 1, -1 do local q = later[i] q[1] = q[1] - dt if q[1] <= 0 then snd(q[2], q[3], q[4], q[5], q[6]) table.remove(later, i) end end
  if mode == "load" then
    for i = 1, 2 do local n = FILES[loaded + 1] if n then I[n] = image(n .. ".png") loaded = loaded + 1 end end
    cls(0x0E1C2C) for i = 0, 11 do circle(290 + i * 20, 240 + sin(real * 6 - i * .5) * 14, 11 - i * .4, i / 12 <= loaded / #FILES and LIME or 0x24405A) end
    if loaded == #FILES then newlevel(1, true) cam.cut = true go("demo") end return
  end
  if MENU[mode] then
    local m = mode if m ~= "levels" and m ~= "pick" then local r = mode mode = "demo" local s = since music(dt, lv.look, .8) mode = r end
    if m == "scores" or m == "options" then local r = play play = function(d) mode = "demo" r(d) if mode == "demo" then mode = m end end local c = camera camera = function(d) mode = "demo" c(d) mode = m end MENU[m](dt) play, camera = r, c else MENU[m](dt) end
    sparks(dt) return
  end
  sub = sub + dt
  local time = dt if moment > 0 and mode == "play" then moment = moment - dt dt = dt * .38 else moment = 0 end
  bars = bars + (((view == 3 and mode == "play" or mode == "crash" or mode == "clear" or mode == "ready") and 38 or 0) - bars) * min(1, time * 5)
  if mode == "play" then hands() music(dt, lv.look, sprint and 1.35 or fx[2] and .7 or 1) play(dt)
  elseif mode == "ready" then if sub > 2.1 then mode, sub = "play", 0 FX.hello() end music(dt, lv.look, 1)
  elseif mode == "crash" then shake = max(0, shake - dt * 2) if sub > 2 then if lives <= 0 then finish() else local keep = max(6, floor(me.n * .6)) begin(keep) for _, f in ipairs(foes) do if touches_body(f, me.x + cos(me.a) * 2, me.y + sin(me.a) * 2, 0, 3) then f.dead = 2 end end mode, sub = "ready", .7 cam.own = false end end
  elseif mode == "clear" then if sub > 2.6 then
      local s = hurt and (lives > 1 and 2 or 1) or 3 S.stars[level] = max(S.stars[level], s) if level == S.open and level < #LEVELS then S.open = level + 1 end
      tally = { stars = s, len = floor(me.n) * 5, life = lives * 50, time = max(0, floor(lv.goal * 9 - clock)) * 4 } score = score + tally.len + tally.life + tally.time clock = 0 store() mode, since = "won", 0 end
  end
  if mode ~= "over" and mode ~= "won" and mode ~= "pause" then
    if view == 4 and mode == "play" then oldphone() else camera(time) world() if cam.own then blades(dt) myhead() end air(time) if bars > 1 then rect(0, 0, 800, bars, 0x05080E) rect(0, 480 - bars, 800, bars, 0x05080E) end end
    if mode == "play" or mode == "ready" then hud(dt) end banners(dt) still = nil
  else
    if still ~= mode then if mode == "pause" or mode == "over" or mode == "won" then if view == 4 and mode == "pause" then oldphone() else world() rect(0, 0, 800, bars, 0x05080E) rect(0, 480 - bars, 800, bars, 0x05080E) end end rect(0, 0, 800, 480, 0x07101A, .62) grab() still = mode else paste() end
  end
  if mode == "ready" then
    local e = pop(sub * 2.6) local out = max(0, sub - 1.5) * 3 local y = 170 - (1 - e) * 60 - out * out * 200
    if sub < 1.95 then rrect(200, y, 400, 116, 30, GLASS, .86) mid(endless and "ENDLESS" or "LEVEL " .. level, 400, y + 30, 20, LIME) mid(lv.name, 400, y + 66, 40, WHITE) mid(endless and "How long can you grow?" or "Eat " .. lv.goal .. " apples" .. (lv.foes > 0 and ". You are not alone" or ""), 400, y + 98, 17, SOFT) end
  elseif mode == "crash" then draw(I.wOuch, 300, 90 - (1 - pop(sub * 4)) * 60) 
  elseif mode == "clear" then draw(I.wClear, 211 + (1 - pop(sub * 2.4)) * 500, 90) if tick % 9 == 0 then burst(100 + rnd(600), 60 + rnd(160), ({ GOLD, LIME, SKY, CORAL })[rnd(4)], 8) end
  elseif mode == "pause" then
    local y = sheet(250, 84, 300, 316) mid("PAUSED", 400, y + 40, 33, WHITE)
    if key(285, y + 78, 230, 60, "CONTINUE", LIME, GLASS, 25, .05) then mode, sub = "play", 1 elseif key(285, y + 152, 230, 56, "RESTART", 0x35506E, WHITE, 22, .1) then startgame(level, endless) elseif key(285, y + 222, 230, 56, "LEAVE", 0x35506E, WHITE, 22, .15) then Back() end
  elseif mode == "won" then
    local y = sheet(180, 40, 440, 400) draw(I.wClear, 211, y - 24) for i = 1, 3 do local e = pop((since - .25 - i * .18) * 4) if since > .25 + i * .18 then star(400 + (i - 2) * 74, y + 82, 30 * e, i <= tally.stars and GOLD or 0x2C4560) end if i <= tally.stars and tally["s" .. i] == nil and since > .25 + i * .18 then tally["s" .. i] = 1 notes(0, 0, 200, .16, 523 * 1.26 ^ i) end end
    local rows = { { "Length bonus", tally.len }, { "Lives left", tally.life }, { "Quick finish", tally.time }, { "Score", score } }
    for i, r in ipairs(rows) do local e = ease((since - .7 - i * .15) * 3) if e > 0 then local q = y + 128 + (i - 1) * 40 rrect(212, q, 376, 34, 12, i == 4 and 0x2A4668 or 0x1A3048) text(r[1], 230, q + 6, 17, 0xD6E4F2) text((i < 4 and "+" or "") .. floor(r[2] * e), 572, q + 4, 22, i == 4 and GOLD or WHITE, "right") end end
    if level < #LEVELS then if key(212, y + 306, 376, 66, "NEXT LEVEL", LIME, GLASS, 28, .9) then newlevel(level + 1) shown = score mode, sub = "ready", 0 cam.cut = true FX.swoop() end
    elseif key(212, y + 306, 376, 66, "FINISH", GOLD, GLASS, 28, .9) then finish() end
  elseif mode == "over" then
    local y = sheet(190, 44, 420, 396) draw(I.wOver, 232, y - 22 + (1 - pop(since * 3)) * -80) mid(floor(score * ease(since * 1.2)), 400, y + 76, 60, GOLD) mid("Level " .. level .. ".  Length " .. floor(me.n), 400, y + 122, 17, SOFT)
    if stats_rank then
      mid("Number " .. stats_rank .. " on the scoreboard. Your name?", 400, y + 152, 17, LIME)
      for i = 1, 3 do local x = 400 + (i - 2) * 92 - 38 rrect(x, y + 206, 76, 58, 14, 0x1A3048) mid(string.char(64 + letters[i]), x + 38, y + 235, 40, WHITE)
        for d = -1, 1, 2 do local q = y + 235 + d * 48 tri(x + 22, q - d * 7, x + 54, q - d * 7, x + 38, q + d * 9, SKY) if P.rel and inside(P.x, P.y, x, d < 0 and y + 166 or y + 266, 76, 40) then letters[i] = (letters[i] - 1 - d) % 26 + 1 FX.tap() end end end
      if key(260, y + 316, 280, 60, "SAVE", LIME, GLASS, 28, .5) then record() tab = endless and 2 or 1 endless = false newlevel(1, true) cam.cut = true go("scores") end
    else if key(216, y + 230, 368, 66, "PLAY AGAIN", LIME, GLASS, 28, .4) then startgame(endless and level or level, endless) elseif key(216, y + 312, 368, 56, "MENU", 0x35506E, WHITE, 22, .5) then Back() end end
  end
  sparks(dt)
end
