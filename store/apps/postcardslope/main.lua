-- POSTCARD SLOPES. A one-button downhill ride through five places, for hands OS.
-- You are a mail rider: carry the post down the mountain, flip, grind, glide.
-- Section 1 holds the numbers that are easiest to change. Everything the game can use is in GUIDE.md.

-- 1. YOUR NUMBERS ---------------------------------------------------
local GRAV      = 980       -- gravity. 32 of these units are one metre
local JUMP      = 610       -- how hard a jump pushes off
local SPIN      = 6.8       -- how fast a backflip turns, in radians a second
local FRICTION  = .035      -- snow against board
local DRAG      = .00105    -- air against rider. It grows with the square of the speed
local PLACE_LEN = 900       -- metres until the next place
local DAY       = 170       -- seconds from one sunrise to the next
local SLOW      = .08       -- how slow time gets above a chasm. 1 is normal
local STRICT    = .95       -- how far off the slope a landing may be, in radians, before it is a crash

-- The rider. The pictures are baked from a 3D model with its real materials: see README.md. More riders can be added here later
local RIDERS = { { name = "Snow Rider", from = "Mail rider", say = "Scarf in the wind, shades on", lvl = 1, jump = 1, spin = 1, speed = 1 } }
-- the gear in the depot. price: one for each step
local GEAR = {
  { name = "Wingsuit", say = { "Fill Flow with tricks, then tap in the air", "Glides 2 seconds longer", "Glides 2 more seconds" }, price = { 150, 400, 900 }, c = 0xD8402F },
  { name = "Magnet", say = { "Pulls coins for longer", "Even longer", "Longest" }, price = { 80, 220, 500 }, c = 0x2F73B8 },
  { name = "Updraft", say = { "Falls softly for longer", "Even longer", "Longest" }, price = { 80, 220, 500 }, c = 0x8E6BBF },
  { name = "Ice Rush", say = { "Smashes rocks for longer", "Even longer", "Longest" }, price = { 100, 260, 600 }, c = 0x1F9E8F },
  { name = "Spare board", say = { "Survive one crash in every run", "Survive two", "Survive three" }, price = { 300, 800, 1600 }, c = 0xE8A33D },
}

-- 2. THE GOALS ------------------------------------------------------
-- 60 levels with three goals each. A letter for the kind and a number for how much
local KIND = {
  d = "Ride %d m in one run", c = "Collect %d coins in one run", f = "Land %d backflips in one run", F = "Turn %d backflips in one jump",
  g = "Grind %d m in one run", x = "Clear %d chasms in one run", X = "Backflip over %d chasms in one run", k = "Catch %d kites in one run",
  s = "Reach %d km/h", p = "Make %d perfect landings in one run", b = "Score %d with one combo", t = "Score %d in one run",
  l = "Chain %d tricks in one combo", w = "Fly %d m with the wingsuit", r = "Smash %d rocks in one run", m = "Use %d power-ups in one run",
  n = "Ride %d m at night in one run", q = "Ride %d m in bad weather in one run", h = "Jump over %d rocks or animals in one run", v = "See %d places in one run",
  a = "Stay in the air %d seconds in one run", j = "Backflip off %d rails in one run",
  S = "Ride %d m in Scotland in total", A = "Ride %d m in the Alps in total", L = "Ride %d m in London in total", H = "Ride %d m in Chittagong in total", Y = "Ride %d m in New York in total",
  D = "Ride %d m in total", C = "Collect %d coins in total", B = "Land %d backflips in total", G = "Grind %d m in total", K = "Catch %d kites in total", Z = "Clear %d chasms in total",
}
local TOTAL = { D = "d", C = "c", B = "f", G = "g", K = "k", Z = "x", S = "S", A = "A", L = "L", H = "H", Y = "Y" }          -- these keep counting from run to run
local LEVELS = {
  "d300 c15 f1",      "x1 h3 d600",       "g20 c30 B4",       "k1 p2 D2500",      "s58 X1 d900",      "g45 h6 C150",      "f4 m1 x3",         "v2 t1500 l2",      "n150 p4 K4",       "F2 d1300 G250",
  "b300 A500 c60",    "q200 x5 B20",      "j1 s62 D9000",     "k2 h10 t3000",     "X2 L500 g90",      "w80 f7 C500",      "d1800 r1 a25",     "p7 l3 Z20",        "H600 c90 n300",    "b600 m3 a30",
  "v3 g130 K12",      "Y500 h14 f10",     "w160 x8 s66",      "t6000 q400 B50",   "S800 X3 p10",      "d2400 j2 k3",      "l4 r3 C1200",      "a45 c130 G1200",   "b1000 A900 n450",  "w260 f14 D25000",
  "g180 x10 m5",      "s70 L850 h20",     "t9000 k4 Z60",     "v4 p14 X4",        "H1000 q600 c170",  "d3200 l5 B110",    "j3 r5 w380",       "Y900 a65 b1500",   "f19 g230 K30",     "n650 x13 C2600",
  "t13000 h27 s73",   "F3 S1200 m7",      "d4000 p19 G3000",  "X6 k5 w520",       "c220 q850 l6",     "A1400 b2200 r8",   "v5 j4 D60000",     "L1300 a90 f25",    "x17 g300 B220",    "t18000 n900 s76",
  "H1500 h35 K60",    "w700 m9 p25",      "d5200 X8 C5000",   "Y1400 l7 b3000",   "j6 q1200 c290",    "r11 k7 Z180",      "f33 a120 g400",    "S1800 t26000 x22", "w950 b4000 p32",   "d7000 l8 D120000",
}

-- 3. THE PLACES -----------------------------------------------------
-- top, face, deep: the ground. far, mid: the hills behind. sky: a color that is mixed into the air
local PLACES = {
  { name = "Scotland",   sub = "Lochs, castles and heather", key = "S", top = 0xF4F1F6, face = 0xD3D6E6, deep = 0xA9B1CE, far = 0x8A93B5, mid = 0x6B6A94, sky = 0xB9B4D6, wet = "rain", root = 196, tune = { 0, 4, 7, 9, 7, 4, 2, 4, 0, 7, 12, 9, 7, 4, 2, 0 } },
  { name = "The Alps",   sub = "Peaks, chalets and cable cars", key = "A", top = 0xFFFFFF, face = 0xCFE2F2, deep = 0x9EBFDE, far = 0x8FB0CE, mid = 0x5F89AF, sky = 0xA6D8F5, wet = "snow", root = 220, tune = { 0, 7, 4, 12, 7, 4, 11, 7, 5, 9, 12, 9, 4, 7, 2, 7 } },
  { name = "London",     sub = "Rooftops, bridges and drizzle", key = "L", top = 0xF1F3F5, face = 0xCDD5DD, deep = 0x9EAABA, far = 0x9AA6B5, mid = 0x66758A, sky = 0xC3CCD6, wet = "rain", root = 175, tune = { 0, 3, 7, 10, 7, 3, 5, 7, 8, 7, 5, 3, 2, 3, 7, 0 } },
  { name = "Chittagong", sub = "Tea hills, palms and tin roofs", key = "H", top = 0xA6CC66, face = 0x6FA552, deep = 0x3F7A4C, far = 0x86B59E, mid = 0x4C8F6D, sky = 0xF6DDA4, wet = "rain", root = 233, tune = { 0, 2, 4, 7, 9, 7, 4, 2, 0, 4, 7, 12, 9, 7, 4, 7 } },
  { name = "New York",   sub = "Skyline, bridges and steam", key = "Y", top = 0xF3F1F2, face = 0xCFCEDB, deep = 0xA3A2BB, far = 0x9C9FBC, mid = 0x62668C, sky = 0xE6BFC6, wet = "snow", root = 208, tune = { 0, 10, 7, 3, 5, 7, 10, 12, 10, 7, 5, 3, 0, 3, 5, 7 } },
}
-- the day: time, sky at the top, sky at the horizon, haze, light on everything, how strong that light is
local SKY = {
  { 0,   0x5467A6, 0xF8BE9C, 0xD2A9B4, 0x9A6FA0, .24 }, { .12, 0x3C8CCF, 0xCBE8F2, 0xB4D3E4, 0xFFFFFF, 0 },
  { .44, 0x4790CB, 0xE0ECE6, 0xBDD4DD, 0xFFFFFF, 0 },   { .56, 0x5E66A8, 0xFFB56B, 0xE3A58C, 0xE8824C, .26 },
  { .66, 0x2E2C62, 0xDB6679, 0x87567F, 0x43306E, .5 },  { .74, 0x0B1230, 0x2C4374, 0x2A3D69, 0x101C46, .6 },
  { .93, 0x0D1536, 0x30487A, 0x2D416E, 0x121F4A, .58 }, { 1,   0x5467A6, 0xF8BE9C, 0xD2A9B4, 0x9A6FA0, .24 },
}

-- 4. SMALL THINGS ---------------------------------------------------
local PAPER, NAVY, RED, AIR, GREY = 0xF7F0E3, 0x1C2A44, 0xD8402F, 0x2F5F96, 0x7C8496
local floor, abs, min, max, rnd, sin, cos, atan, sqrt, pi = math.floor, math.abs, math.min, math.max, math.random, math.sin, math.cos, math.atan, math.sqrt, math.pi
local rect, rrect, grad, circle, ring, line, tri, text = rect, rrect, grad, circle, ring, line, tri, text
local function mixc(a, b, t)
  if t <= 0 then return a elseif t >= 1 then return b end
  local r, g, l = a >> 16, a >> 8 & 255, a & 255
  return floor(r + ((b >> 16) - r) * t) << 16 | floor(g + ((b >> 8 & 255) - g) * t) << 8 | floor(l + ((b & 255) - l) * t)
end
local function ease(t) return t <= 0 and 0 or t >= 1 and 1 or t * t * (3 - 2 * t) end
local function toward(v, to, k) return v + (to - v) * min(1, k) end
local function wrap(a) return (a + pi) % (2 * pi) - pi end

-- 5. WHAT THE GAME REMEMBERS ----------------------------------------
local S = { level = 1, stamps = 0, best = 0, rider = 1, place = 1, cine = 1, sound = 1, runs = 0, far = 0, gear = { 0, 0, 0, 0, 0 }, prog = { 0, 0, 0 }, done = { 0, 0, 0 } }
local function keep()
  local t = { 1, S.level, S.stamps, S.best, S.rider, S.place, S.cine, S.sound, S.runs, S.far }
  for i = 1, 5 do t[#t + 1] = S.gear[i] end
  for i = 1, 3 do t[#t + 1] = floor(S.prog[i]) t[#t + 1] = S.done[i] end
  save(table.concat(t, ","))
end
local function recall()
  local t = {}
  for n in (load() or ""):gmatch("%-?%d+") do t[#t + 1] = math.tointeger(tonumber(n)) or 0 end
  if #t < 21 then return end
  S.level, S.stamps, S.best, S.rider, S.place = max(1, min(61, t[2])), t[3], t[4], max(1, min(6, t[5])), max(1, min(5, t[6]))
  S.cine, S.sound, S.runs, S.far = t[7], t[8], t[9], t[10]
  for i = 1, 5 do S.gear[i] = max(0, min(3, t[10 + i])) end
  for i = 1, 3 do S.prog[i], S.done[i] = t[14 + i * 2], t[15 + i * 2] end
end
local function snd(...) if S.sound == 1 then tone(...) end end

local st, clock = "menu", 0                  -- which screen, and seconds since the start
local goals = {}                             -- the three goals of this level
local function readGoals()
  goals = {}
  if S.level > #LEVELS then return end
  for k, n in LEVELS[S.level]:gmatch("(%a)(%d+)") do goals[#goals + 1] = { k = k, n = math.tointeger(tonumber(n)), s = KIND[k]:format(math.tointeger(tonumber(n))) } end
  for _, g in ipairs(goals) do if g.n == 1 then g.s = g.s:gsub("backflips", "backflip"):gsub("chasms", "chasm"):gsub("kites", "kite"):gsub("rails", "rail"):gsub("rocks", "rock"):gsub("power%-ups", "power-up") end end
end

-- 6. THE MOUNTAIN ---------------------------------------------------
-- H is the height of the snow, one number every 16 units. It is made from slopes that flow into each other
local H, gi, gy, gs = {}, 0, 0, .25
local chasms, rocks, rails, stamps, kites, boxes, trees = {}, {}, {}, {}, {}, {}, {}
beasts, birds, nextBeast, nextBird = {}, {}, 0, 0             -- animals that run on the slope, and birds that fly up
local last, treeAt, tail, nextBox, nextKite = "", 0, 0, 0, 0
local function put(s) gi = gi + 1 gy = gy + s * 16 H[gi] = gy end
local function seg(len, to)
  local n, a = max(1, len // 16), gs
  for i = 1, n do put(a + (to - a) * (1 - cos(pi * i / n)) / 2) end
  gs = to
end
local function hs(x) local i = (x // 16) | 0 local a = H[i] or 0 return a + ((H[i + 1] or a) - a) * (x / 16 - i) end
local function slope(x)
  local i = ((x - 8) // 16) | 0
  local a, b, c = H[i] or 0, H[i + 1] or 0, H[i + 2] or 0
  local f = (x - 8) / 16 - i
  return ((b - a) * (1 - f) + (c - b) * f) / 16
end
local function chasmAt(x) for i = 1, #chasms do local c = chasms[i] if x > c.x0 and x < c.x1 then return c end end end
local function stampRow(x, n, base, arc) for j = 0, n - 1 do local q = x + j * 34 stamps[#stamps + 1] = { q, hs(q) - base - 12 - arc * sin(pi * j / max(1, n - 1)) } end end
local function rail(x0, x1, up, kind)
  rails[#rails + 1] = { x0 = x0, x1 = x1, y0 = hs(x0) - up, y1 = hs(x1) - up - 6, sag = kind == "wire" and 12 or 0, kind = kind }
  local r = rails[#rails]
  for j = 1, floor((x1 - x0) / 90) do local q = x0 + j * 90 - 30 local t = (q - x0) / (x1 - x0) stamps[#stamps + 1] = { q, r.y0 + (r.y1 - r.y0) * t + r.sag * 4 * t * (1 - t) - 34 } end
end
local FEATURE = {
  roll = function() seg(rnd(220, 340), .44 + rnd() * .14) seg(rnd(60, 200), gs) local x = gi * 16 seg(rnd(200, 300), rnd() * .1 - .06) seg(170, .27) stampRow(x + 60, rnd(4, 8), 26, 0) end,
  steep = function() seg(280, .52) local x = gi * 16 seg(rnd(300, 620), .52) stampRow(x, 8, 26, 0) seg(320, .22) end,
  rocks = function(hard)
    seg(360, .25) for _ = 1, rnd(1, 1 + floor(hard * 2.4)) do seg(620, .24 + rnd() * .05) local x = gi * 16 seg(380, gs) rocks[#rocks + 1] = { x = x, s = .9 + rnd() * .35 } if rnd() < .7 then stampRow(x - 150, 9, 40, 118) end end
  end,
  chasm = function(hard)
    seg(360, .27) seg(980, .27) seg(260, -.24)      -- a long, even run-up, so nobody flies into it by accident
    local x0, w, y0 = gi * 16, floor((390 + hard * 150 + rnd(0, 40)) / 16) * 16, gy
    local n, drop = w // 16, 95 + rnd(0, 30)
    for i = 1, n do gi = gi + 1 gy = y0 + drop * i / n H[gi] = gy end
    local c = { x0 = x0, x1 = x0 + w, y = y0, w = w, l = {}, r = {} } chasms[#chasms + 1] = c
    for _, q in ipairs { c.l, c.r } do local o = 16 for k = 1, 8 do q[k] = { o, 40 + rnd(0, 46) } o = max(-22, min(30, o + rnd(-30, 22))) end end      -- the broken edge of the ice
    gs = .38 seg(560, .42) for j = 0, 9 do local t = j / 9 stamps[#stamps + 1] = { x0 + w * t, y0 + drop * t - 120 - 120 * sin(pi * t) } end seg(260, .24)
  end,
  wire = function() seg(200, .27) seg(120, .27) local x, l = gi * 16, rnd(800, 1900) seg(l + 200, .27) rail(x, x + l, 104, "wire") end,
  roof = function() seg(200, .2) seg(100, .2) local x, l = gi * 16, rnd(420, 640) seg(l + 220, .2) rail(x, x + l, 98, "roof") if rnd() < .5 then local a = gi * 16 l = rnd(400, 560) seg(l + 240, .2) rail(a, a + l, 98, "roof") end end,
}
local ORDER = { "roll", "roll", "steep", "rocks", "rocks", "chasm", "chasm", "wire", "wire", "roof" }
local function feature()
  local x0, m, f = gi * 16, gi / 2
  repeat f = ORDER[rnd(#ORDER)] until f ~= last or f == "roll"
  if m < 60 then f = "roll" elseif m < 170 and (f == "chasm" or f == "rocks") then f = "wire" end
  last = f FEATURE[f](min(1, m / 4500))
  local x1 = gi * 16
  if x1 > nextBox and f ~= "chasm" then nextBox = x1 + rnd(5200, 9000) boxes[#boxes + 1] = { x = x1 - 60, y = hs(x1 - 60) - 74, k = rnd(1, 3) } end
  if x1 > nextKite then nextKite = x1 + rnd(4200, 8200) kites[#kites + 1] = { x = x1 - 20, y = hs(x1 - 20) - 58, p = rnd() * 6, c = ({ RED, 0xE8A33D, 0x2F73B8 })[rnd(3)] } end
  if x1 > nextBeast and m > 100 and f ~= "chasm" then nextBeast = x1 + rnd(2600, 5200) local n = rnd(1, 3) for j = 1, n do beasts[#beasts + 1] = { x = x1 - 40 - j * rnd(46, 70), v = 0, top = rnd(250, 330), ph = rnd() * 6, s = .85 + rnd() * .3, h = 0, z = rnd(-10, 14) } end end
  if x1 > nextBird then nextBird = x1 + rnd(1800, 4200) local n = rnd(3, 6) for j = 1, n do birds[#birds + 1] = { x = x1 - 30 - j * rnd(14, 30), z = rnd(0, 46), p = rnd() * 6 } end end
  while treeAt < x1 - 40 do
    treeAt = max(treeAt, x0) + rnd(70, 250) local ok = not chasmAt(treeAt) and not chasmAt(treeAt + 70) and not chasmAt(treeAt - 70)
    for i = 1, #rails do local r = rails[i] if r.kind == "roof" and treeAt > r.x0 - 50 and treeAt < r.x1 + 50 then ok = false end end
    if ok then trees[#trees + 1] = { x = treeAt, z = rnd(38, 58), s = .8 + rnd() * .6, k = rnd(1, 4) } end
  end
end
local function trim(l, x) while l[1] and (l[1].x1 or l[1].x or l[1][1]) < x do table.remove(l, 1) end end
local function grow(x)
  while gi * 16 < x + 1900 do feature() end
  local cut = x - 1100
  if cut > tail * 16 + 400 then
    local to = (cut // 16) | 0 for i = tail, to - 1 do H[i] = nil end tail = to
    trim(chasms, cut) trim(rocks, cut) trim(rails, cut) trim(stamps, cut) trim(kites, cut) trim(boxes, cut) trim(trees, cut) trim(beasts, cut) trim(birds, cut)
  end
end

-- 7. LIGHT, WEATHER AND PLACE ---------------------------------------
local day, col, memo, hazy, wake = .1, {}, {}, {}, 0      -- wake: when the colors are mixed again
local weather, wleft, wamt, flash, bow, bolt, shoot = "clear", 20, 0, 0, 0, nil, nil
local pa, pb, pmix, shown, sign = 1, 1, 0, 1, 0       -- place now, place next, how far between them
local function tc(c) local m = memo[c] if not m then m = mixc(c, col.amb, col.k) memo[c] = m end return m end                       -- a color in this light
local function tf(c) local m = hazy[c] if not m then m = mixc(mixc(c, col.amb, col.k), col.haze, .42) hazy[c] = m end return m end   -- and far away
local lamp = {}
local function tr(c) local m = lamp[c] if not m then m = mixc(c, col.amb, col.k * .5) lamp[c] = m end return m end                -- riders stay easy to see at night
local function light()
  local i = 1 while SKY[i + 1][1] < day do i = i + 1 end
  local a, b = SKY[i], SKY[i + 1] local t = (day - a[1]) / (b[1] - a[1]) local p, q = PLACES[pa], PLACES[pb]
  local amb, k, haze = mixc(a[5], b[5], t), a[6] + (b[6] - a[6]) * t, mixc(a[4], b[4], t)
  local tint = mixc(mixc(p.sky, q.sky, pmix), amb, min(1, k * 1.5))
  local s1, s2 = mixc(mixc(a[2], b[2], t), tint, .16), mixc(mixc(a[3], b[3], t), tint, .26) haze = mixc(haze, tint, .25)
  local grim, fog = (weather == "rain" or weather == "storm") and wamt * .55 or weather == "blizzard" and wamt * .6 or 0, weather == "fog" and wamt or weather == "blizzard" and wamt * .7 or weather == "snow" and wamt * .3 or 0
  local dull = mixc(0x8D97A8, amb, k) s1 = mixc(s1, dull, grim) s2 = mixc(s2, dull, grim * .8)
  s1 = mixc(s1, haze, fog * .8) s2 = mixc(s2, haze, fog * .7) haze = mixc(haze, dull, grim * .7)
  if flash > 0 then s1 = mixc(s1, 0xF2F4FF, flash * .38) s2 = mixc(s2, 0xF2F4FF, flash * .38) end
  col.amb, col.k, col.haze, col.s1, col.s2 = amb, k, haze, s1, s2
  local function g(n, f, h) return mixc(mixc(mixc(p[n], q[n], pmix), amb, k * f), haze, h) end
  col.far, col.mid, col.top, col.face, col.deep = g("far", .85, .42 + fog * .5), g("mid", .9, .14 + fog * .6), g("top", .78, fog * .3), g("face", .9, fog * .2), g("deep", 1, fog * .1)
  col.cap = mixc(col.top, col.far, .3) col.water = mixc(s2, col.mid, .22)
  col.ice, col.ice2, col.wall = mixc(mixc(0x3E6FA3, amb, k), col.deep, .2), mixc(0x173456, amb, k), mixc(mixc(0x7FB0D8, amb, k), col.deep, .3)
  memo, hazy, lamp = {}, {}, {}
end
local WX = { snow = { "clear", "snow", "snow", "blizzard", "fog", "clear" }, rain = { "clear", "rain", "storm", "fog", "clear", "clear" } }
local function sky(dt)
  day = (day + dt / DAY) % 1
  wleft = wleft - dt
  if wleft < 5 then wamt = max(0, wamt - dt / 5) else wamt = min(1, wamt + dt / 5) end
  if wleft <= 0 then
    if (weather == "rain" or weather == "storm") and day > .08 and day < .55 then bow = 14 end
    local l = WX[PLACES[pa].wet] weather = l[rnd(#l)] wleft = weather == "clear" and rnd(16, 30) or rnd(20, 32) wamt = 0
  end
  bow = max(0, bow - dt)
  if flash > 0 then flash = max(0, flash - dt * 4) wake = 0 end
  if weather == "storm" and wamt > .6 and rnd() < dt * .22 then
    flash = 1 wake = 0 local x, y = rnd(320, 760), 0 bolt = { t = .22, x, y }
    for _ = 1, 7 do x = x + rnd(-26, 26) y = y + rnd(22, 40) bolt[#bolt + 1] = x bolt[#bolt + 1] = y end
    snd(90, 32, 900, 1, .4)
  end
  if bolt then bolt.t = bolt.t - dt if bolt.t < 0 then bolt = nil end end
  if shoot then shoot[4] = shoot[4] - dt if shoot[4] < 0 then shoot = nil end
  elseif day > .74 and day < .95 and weather == "clear" and rnd() < dt * .16 then shoot = { rnd(250, 780), rnd(20, 90), rnd(130, 220), .7 } end
  wake = wake - dt if wake <= 0 then wake = .2 light() end
end

-- 8. THE CAMERA -----------------------------------------------------
-- Everything has x (along the slope), y (down) and z (away from us). The camera can swing around the rider
local CX, CY, OX, OY, ZOOM, CC, CS, PT, FL, CD = 0, 0, 270, 300, .85, 1, 0, .24, 1000, 1176
local cam = { zoom = .85, yaw = 0, pitch = .24, x = 0, y = 0, ox = 270, oy = 300 }
local cine = { on = false, w = 0, t = 0, gap = 0 }           -- the slow motion above a chasm
local function aim(x, y, zoom, yaw, pitch, ox, oy) CX, CY, ZOOM, PT, OX, OY = x, y, zoom, pitch, ox, oy CC, CS = cos(yaw), -sin(yaw) CD = FL / zoom end
local function pj(x, y, z)
  local dx = x - CX local r = dx * CS + z * CC local d = CD + r if d < 50 then d = 50 end
  local k = FL / d return OX + (dx * CC - z * CS) * k, OY + (y - CY - r * PT) * k, k
end

-- 9. DRAWING THE WORLD ----------------------------------------------
local ZF, ZB = -24, 62                                        -- the near and the far edge of the piste
local FT, BT, MT, AT, KT = {}, {}, {}, {}, {}                       -- heights on the screen every 16 pixels: near edge, far edge, hills, mountains
local function edge(out, z)
  if CS == 0 then                                             -- the usual view, straight from the side: much less to work out
    local d = CD + z local k = FL / d local x, w, y0 = (CX - OX / k) / 16, 1 / k, OY - (CY + z * PT) * k local H = H
    for i = 0, 51 do local n = x // 1 | 0 local a = H[n] or 0 out[i] = y0 + (a + ((H[n + 1] or a) - a) * (x - n)) * k x = x + w end
    return
  end
  for i = 0, 51 do
    local u = (i * 16 - OX) / FL local q = CC - u * CS if q < .08 then q = .08 end
    local dx = (u * (CD + z * CC) + z * CS) / q local r = dx * CS + z * CC local d = CD + r if d < 50 then d = 50 end
    out[i] = OY + (hs(dx + CX) - CY - r * PT) * FL / d
  end
end
local RID = {}                                                -- hills of every place, 256 heights that repeat
local function ridges()
  local function wave(l) local t = {} for i = 0, 255 do local v = 0 for _, w in ipairs(l) do v = v + w[2] * sin(i * w[1] * pi / 128 + w[3]) end t[i] = v end return t end
  local function peaks(n, lo, hi, seed, rough)
    local t, p = {}, {} local s = seed local function r() s = (s * 1103 + 377) % 9973 return s / 9973 end
    for i = 0, n - 1 do p[i] = { (i + .15 + r() * .7) * 256 / n, lo + r() * (hi - lo), 1.7 + r() * 1.5 } end
    for i = 0, 255 do local v = -40 for j = 0, n - 1 do local d = abs((i - p[j][1] + 128) % 256 - 128) v = max(v, p[j][2] - d * 8 / p[j][3] * 1.5) end t[i] = v + (r() - .5) * rough end return t
  end
  RID[1] = { wave { { 2, 26, 0 }, { 5, 14, 1 }, { 11, 5, 2 } }, wave { { 3, 18, 2 }, { 7, 8, .5 } } }
  RID[2] = { peaks(7, 60, 150, 17, 5), peaks(9, 5, 50, 71, 4) }
  RID[3] = { wave { { 1, 4, 0 }, { 3, 3, 1 } }, wave { { 2, 5, 0 }, { 5, 3, 2 } } }
  RID[4] = { wave { { 3, 20, 1 }, { 8, 9, 0 }, { 13, 4, 2 } }, wave { { 4, 14, 0 }, { 9, 9, 1 } } }
  RID[5] = { wave { { 1, 3, 2 }, { 4, 2, 1 } }, wave { { 2, 4, 1 }, { 6, 3, 0 } } }
  -- blocks of houses, as steps in the hills
  for _, q in ipairs { { 3, 1, 14, 46 }, { 5, 1, 24, 96 }, { 3, 2, 4, 20 }, { 5, 2, 6, 30 } } do
    local t, i, s = RID[q[1]][q[2]], 0, 31 * q[1] + q[2] while i < 256 do s = (s * 1103 + 377) % 9973 local w, h = 2 + s % 4, q[3] + s % (q[4] - q[3]) for j = i, min(255, i + w - 1) do t[j] = floor(t[i]) + h end i = i + w end t.step = {} i = 0 while i < 256 do local j = i while j < 255 and t[j + 1] == t[i] do j = j + 1 end t.step[#t.step + 1] = { i * 8, (j - i + 1) * 8, t[i] } i = j + 1 end
  end
end
-- in a change of place the old hills sink away, and the new ones rise
local function hills(out, layer, scroll, base, scale)
  local t, m = RID[pmix < .5 and pa or pb][layer], ease(abs(pmix * 2 - 1)) * scale local s, q = scroll / 8, 2 / scale
  if t.step then for i = 0, 51 do out[i] = base - t[floor(s + i * q) & 255] * m end return end
  for i = 0, 51 do local p = s + i * q local n = floor(p) local a = t[n & 255] out[i] = base - (a + (t[n + 1 & 255] - a) * (p - n)) * m end
end
local function fillTo(top, low, c)                            -- from one line of heights down to the next. A line on the edge makes it smooth
  for i = 0, 49 do
    local a, b, l, e = top[i], top[i + 1], low[i], low[i + 1] if e > l then l = e end l = l + 2 if l > 480 then l = 480 end
    if a < l or b < l then
      local x, d = i * 16, b - a
      if d < 1 and d > -1 then rect(x, a, 16, l - a, c)
      else
        if d < 9 and d > -9 then local m = a + d * .5 local u, v = max(a, m), max(m, b) rect(x, u, 8, l - u, c) rect(x + 8, v, 8, l - v, c)
        else for j = 0, 3 do local y = a + d * (j * .25 + .125) rect(x + j * 4, y, 4, l - y, c) end end
        d = abs(d) line(x, a + 2, x + 16, b + 2, max(4.5, d * .28), c)
      end
    end
  end
end
local function blocks(layer, scroll, base, scale, low, c)     -- a row of houses
  local m = ease(abs(pmix * 2 - 1)) * scale local w = 2048 * scale
  for _, b in ipairs(RID[pmix < .5 and pa or pb][layer].step) do local x = (b[1] * scale - scroll * scale) % w if x > 800 then x = x - w end local r = x + b[2] * scale
    if r > 0 then local i, j = max(0, floor(x / 16)), min(50, floor(r / 16) + 1) local l = max(low[i], low[j], low[(i + j) // 2]) + 2 local y = base - b[3] * m if y < l then rect(x, y, b[2] * scale + 1, min(l, 480) - y, c) end end end
end
-- the sights. x is the middle, y the ground, s the size
local function box(x, y, w, h, c) rect(x - w / 2, y - h, w, h, c) end
local function lamps(x, y, w, h, dx, dy) if col.k > .3 then local c = 0xFFD98A for j = 0, floor(h / dy) - 1 do for i = 0, floor(w / dx) - 1 do if (i * 7 + j * 5 + floor(w)) % 4 < 2 then rect(x - w / 2 + 4 + i * dx, y - h + 6 + j * dy, 3, 4, c) end end end end end
local SIGHTS = {
  { -- Scotland
    { 260, function(x, y, s, c, d) tri(x - 120 * s, y + 20, x - 40 * s, y - 62 * s, x + 130 * s, y + 20, d) box(x - 10 * s, y - 40 * s, 86 * s, 26 * s, c) box(x - 44 * s, y - 40 * s, 20 * s, 46 * s, c) box(x + 26 * s, y - 40 * s, 24 * s, 38 * s, c) box(x + 4 * s, y - 40 * s, 14 * s, 54 * s, c)
        for i = -5, 3 do box(x + i * 9 * s, y - 65 * s, 4 * s, 5 * s, c) end line(x + 4 * s, y - 92 * s, x + 4 * s, y - 112 * s, 2, c) rect(x + 5 * s, y - 112 * s, 13 * s, 7 * s, tf(0x2E62A8)) line(x + 5 * s, y - 112 * s, x + 18 * s, y - 105 * s, 1.5, 0xE8ECF5) lamps(x - 10 * s, y - 40 * s, 80 * s, 24 * s, 13, 11) end },
    { 760, function(x, y, s, c, d) for i = -4, 4 do box(x + i * 34 * s, y + 10, 8 * s, 62 * s, c) for j = -1, 1, 2 do tri(x + i * 34 * s, y - 52 * s, x + i * 34 * s + j * 18 * s, y - 52 * s, x + i * 34 * s, y - 24 * s, c) end end rect(x - 150 * s, y - 60 * s, 300 * s, 10 * s, c)
        local q = x - 150 * s + (clock * 16) % 210 * s for i = 0, 3 do rrect(q + i * 21 * s, y - 72 * s, 19 * s, 12 * s, 2, i == 3 and tf(0x2B2F3A) or tf(0x9A3B34)) end rect(q + 76 * s, y - 80 * s, 5 * s, 10 * s, tf(0x2B2F3A)) for i = 1, 4 do circle(q + (76 - i * 15) * s, y - (84 + i * 5) * s, (3 + i * 1.6) * s, 0xFFFFFF, .5 - i * .09) end end },
    { 1240, function(x, y, s, c) for i = 0, 4 do rrect(x + (i - 2) * 26 * s, y - (34 + i * 13 % 16) * s, 13 * s, 80 * s, 4, c) end rrect(x - 56 * s, y - 50 * s, 52 * s, 9 * s, 3, c) end },
  },
  { -- the Alps
    { 220, function(x, y, s, c) local r = tf(0xB5523B) box(x, y + 10, 16 * s, 66 * s, c) tri(x - 12 * s, y - 55 * s, x, y - 104 * s, x + 12 * s, y - 55 * s, r) for i = 0, 3 do local q = x + (i - 1.8) * 40 * s if i ~= 2 then box(q, y + 10, 30 * s, 28 * s, c) tri(q - 21 * s, y - 16 * s, q, y - 34 * s, q + 21 * s, y - 16 * s, r) end end lamps(x - 40 * s, y + 6, 100 * s, 20 * s, 15, 12) end },
    { 800, function(x, y, s, c, d) line(x - 210 * s, y - 20 * s, x + 210 * s, y - 150 * s, 2, d) for i = -1, 1 do local q = i * 210 * s box(x + q, y + 20, 7 * s, (45 + i * 65 + 25) * s, d) end
        for i = 0, 2 do local t = (clock * .02 + i / 3) % 1 local a, b = x + (t * 420 - 210) * s, y - (20 + t * 130) * s line(a, b, a, b + 10 * s, 2, d) rrect(a - 10 * s, b + 9 * s, 20 * s, 15 * s, 4, i == 1 and tf(0x2F73B8) or tf(RED)) rect(a - 7 * s, b + 12 * s, 14 * s, 5 * s, tf(0xDCEBF5)) end end },
  },
  { -- London
    { 180, function(x, y, s, c, d) box(x, y + 20, 26 * s, 150 * s, c) box(x, y - 104 * s, 32 * s, 34 * s, c) tri(x - 15 * s, y - 137 * s, x, y - 184 * s, x + 15 * s, y - 137 * s, tf(0x4D6158)) circle(x, y - 121 * s, 12 * s, tf(0xF7EFD2)) line(x, y - 121 * s, x, y - 129 * s, 1.6, NAVY) line(x, y - 121 * s, x + 6 * s, y - 118 * s, 1.6, NAVY)
        for i = -1, 1 do line(x + i * 7 * s, y - 98 * s, x + i * 7 * s, y, 1.5, d) end box(x + 92 * s, y + 20, 150 * s, 52 * s, c) for i = 0, 8 do box(x + (24 + i * 17) * s, y - 30 * s, 5 * s, 14 * s, c) end lamps(x + 92 * s, y + 10, 140 * s, 36 * s, 14, 12) end },
    { 640, function(x, y, s, c, d) ring(x, y - 72 * s, 74 * s, 4 * s, c) for i = 0, 7 do local a = clock * .05 + i * pi / 8 local q, w = cos(a) * 71 * s, sin(a) * 71 * s line(x - q, y - 72 * s - w, x + q, y - 72 * s + w, 1, c) circle(x + q, y - 72 * s + w, 4 * s, tf(0xE9F2F8)) circle(x - q, y - 72 * s - w, 4 * s, tf(0xE9F2F8)) end line(x, y - 72 * s, x - 34 * s, y + 20, 5 * s, d) line(x, y - 72 * s, x + 34 * s, y + 20, 5 * s, d) end },
    { 980, function(x, y, s, c, d) tri(x - 27 * s, y + 20, x, y - 200 * s, x + 27 * s, y + 20, c) line(x - 3 * s, y - 160 * s, x + 7 * s, y + 10, 2, d) rrect(x + 58 * s, y - 112 * s, 36 * s, 150 * s, 18 * s, c) for i = 0, 5 do line(x + 60 * s, y - (84 - i * 18) * s, x + 92 * s, y - (72 - i * 18) * s, 1.5, d) end lamps(x + 76 * s, y, 28 * s, 90 * s, 9, 13) end },
    { 1330, function(x, y, s, c, d) for i = -1, 1, 2 do local q = x + i * 58 * s box(q, y + 24, 30 * s, 118 * s, c) tri(q - 16 * s, y - 93 * s, q, y - 126 * s, q + 16 * s, y - 93 * s, d) box(q - 13 * s, y - 90 * s, 5 * s, 14 * s, c) box(q + 13 * s, y - 90 * s, 5 * s, 14 * s, c) box(q, y - 44 * s, 10 * s, 20 * s, d) line(q + i * 12 * s, y - 62 * s, q + i * 100 * s, y - 14 * s, 3, tf(0x5E93BF)) end
        rect(x - 46 * s, y - 72 * s, 92 * s, 6 * s, tf(0x5E93BF)) rect(x - 46 * s, y - 58 * s, 92 * s, 4 * s, tf(0x5E93BF)) rect(x - 160 * s, y - 12 * s, 320 * s, 8 * s, c) end },
  },
  { -- Chittagong
    { 200, function(x, y, s, c, d) for i = 0, 2 do local q = x + (i - 1) * 74 * s local w = tf(({ 0xC98B52, 0xB7683F, 0x9C6B4A })[i + 1]) for j = -1, 1 do box(q + j * 19 * s, y + 16, 3 * s, 30 * s, d) end box(q, y - 14 * s, 48 * s, 24 * s, w) box(q - 6 * s, y - 14 * s, 9 * s, 15 * s, col.k > .3 and 0xFFCF7A or d) tri(q - 32 * s, y - 36 * s, q, y - 60 * s, q + 32 * s, y - 36 * s, tf(({ 0xB9C3C9, 0xC25A3E, 0x9FB4BE })[i + 1])) end end },
    { 620, function(x, y, s, c, d) for i = 0, 3 do local q, h = x + (i - 1.5) * 38 * s, (74 + i * 23 % 30) * s local sw = sin(clock * 1.1 + i) * 3 line(q, y + 16, q + 8 * s, y - h, 4 * s, tf(0x6B5440)) for j = 0, 5 do local a = pi * (j / 5) line(q + 8 * s, y - h, q + 8 * s + cos(a) * 25 * s + sw, y - h - sin(a) * 9 * s + 6 * s, 4 * s, tf(j % 2 == 0 and 0x2F7F4B or 0x43995A)) end end end },
    { 1050, function(x, y, s, c, d) for i = 0, 2 do local q, w = x + (i - 1) * 104 * s + sin(clock * .12 + i) * 24, y + (i % 2) * 6 local h = tf(0x4A3328) line(q - 25 * s, w, q + 25 * s, w, 7 * s, h) line(q - 25 * s, w, q - 36 * s, w - 11 * s, 4 * s, h) line(q + 25 * s, w, q + 36 * s, w - 9 * s, 4 * s, h) rrect(q - 13 * s, w - 14 * s, 26 * s, 12 * s, 6 * s, tf(0xC9A05E)) if i ~= 1 then line(q + 17 * s, w, q + 17 * s, w - 46 * s, 2, h) tri(q + 15 * s, w - 45 * s, q + 15 * s, w - 10 * s, q - 14 * s, w - 16 * s, tf(i == 0 and 0xC8443A or 0xE8A33D)) end end end },
  },
  { -- New York
    { 200, function(x, y, s, c, d) box(x, y + 20, 58 * s, 130 * s + 20, c) box(x, y - 108 * s, 42 * s, 42 * s, c) box(x, y - 148 * s, 26 * s, 22 * s, c) box(x, y - 169 * s, 12 * s, 14 * s, c) line(x, y - 180 * s, x, y - 218 * s, 3, c) for i = -2, 2 do line(x + i * 9 * s, y - 100 * s, x + i * 9 * s, y, 1.5, d) end lamps(x, y, 54 * s, 104 * s, 9, 12) if col.k > .3 then box(x, y - 150 * s, 26 * s, 18 * s, 0xE9695A) end end },
    { 560, function(x, y, s, c, d) box(x, y + 20, 40 * s, 156 * s, c) for i = 0, 3 do circle(x, y - (136 + i * 8) * s, (19 - i * 4.4) * s, i % 2 == 0 and tf(0xC9D2DC) or d) end line(x, y - 160 * s, x, y - 206 * s, 3, tf(0xC9D2DC)) box(x + 70 * s, y + 20, 48 * s, 118 * s, c) box(x + 62 * s, y - 98 * s, 18 * s, 16 * s, tf(0x7A5542)) tri(x + 51 * s, y - 113 * s, x + 62 * s, y - 123 * s, x + 73 * s, y - 113 * s, tf(0x5B4036)) lamps(x + 70 * s, y, 44 * s, 90 * s, 9, 12) lamps(x, y, 36 * s, 120 * s, 9, 13) end },
    { 940, function(x, y, s, c, d) local w = tf(0xB08D78) rect(x - 190 * s, y - 16 * s, 380 * s, 6 * s, d) for i = -1, 1, 2 do local q = x + i * 82 * s for j = -1, 1 do box(q + j * 13 * s, y + 24, 8 * s, 126 * s, w) end box(q, y - 88 * s, 36 * s, 16 * s, w) box(q, y - 22 * s, 36 * s, 8 * s, w) local p, r = q + i * 108 * s, y - 14 * s line(q, y - 102 * s, p, r, 2, d) end
        local px, py = x - 82 * s, y - 102 * s for j = 1, 8 do local t = j / 8 local a, b = x + (t * 164 - 82) * s, y - (102 - 76 * 4 * t * (1 - t)) * s line(px, py, a, b, 2, d) line(a, b, a, y - 14 * s, 1, d) px, py = a, b end end },
    { 1360, function(x, y, s, c, d) local g = tf(0x6FA58F) box(x, y + 16, 34 * s, 42 * s, tf(0xA99A88)) tri(x - 13 * s, y - 24 * s, x, y - 84 * s, x + 13 * s, y - 24 * s, g) circle(x, y - 82 * s, 5 * s, g) line(x + 2 * s, y - 70 * s, x + 13 * s, y - 100 * s, 4 * s, g) circle(x + 13 * s, y - 104 * s, 4 * s, 0xFFC94D) for i = -2, 2 do line(x, y - 85 * s, x + i * 4 * s, y - 94 * s, 1.5, g) end end },
  },
}
skyAt, skyLow, skyDeep = 0, 0, 0
local star = {} for i = 1, 46 do star[i] = { (i * 197) % 800, (i * 83) % 230, i % 3 == 0 and 3 or 2 } end
local BOW = { 0xE4574C, 0xF2A03D, 0xF6DD55, 0x67B96A, 0x4B86D0 }
-- light that shines past its edge
local function glow(x, y, c, a, big) glows = glows + 1 if a > .03 and glows < 6 and x > -40 and x < 840 then draw(IM.glow, x - 56, y - 56, c, min(1, a)) if big then draw(IM.glow, x - 56, y - 56, c, min(1, a * .6)) end end end
local function backdrop()
  local w, a = cine.w, cam.yaw
  local grow_, push = 1 + max(0, ZOOM - .85) * .16, a * 330 local lift = (OY - 300) * .2 + (cam.pitch - .24) * 120 + min(60, max(0, hs(CX) - CY - 60) * .22)      -- high up, the land sinks away
  hills(MT, 2, CX * .13 + push * 1.3, 352 + lift, grow_) hills(AT, 1, CX * .05 + push, 322 + lift, grow_)
  -- The sky costs the most, so it is kept with grab() and brought back with paste(). It is painted again about once a second
  local dark = max(0, (col.k - .42) / .16) if weather ~= "clear" then dark = dark * (1 - wamt) end
  if clock >= skyAt or flash > 0 then
    skyAt = clock + (pmix > 0 and .7 or 1.3) skyLow, skyDeep = col.s2, col.deep
    grad(0, 0, 800, 344, col.s1, skyLow)
    for i = 0, 49 do local y = 344 + i * 2.4 rect(i * 16, 344, 16, y - 344, skyLow) rect(i * 16, y, 16, 480 - y, skyDeep) end      -- low down it is always inside the mountain
    if dark > 0 then for i = 1, 46 do local s = star[i] rect(s[1], s[2], s[3], s[3], 0xFFF6DC, dark * (.5 + i % 5 * .1)) end end
    grab()
  else paste() end
  for i = 0, 49 do local v, l = AT[i], 344 + i * 2.4 if MT[i] < v then v = MT[i] end if BT[i] < v then v = BT[i] end if v > l - 4 then rect(i * 16, l, 16, v - l + 20, skyLow) end end
  if day > .74 and day < .97 then local t = (day - .74) / .23 local x, y = 180 + t * 560 - push * .3, 190 - sin(t * pi) * 110 glow(x, y, 0xBFD0FF, .55) circle(x, y, 23, 0xF4EFD9) circle(x + 9, y - 5, 19, mixc(col.s1, col.s2, y / 330))
  elseif day < .64 then local t = day / .64 local x, y = 140 + t * 600 - push * .3, 300 - sin(t * pi) * 230 local c = mixc(0xFFF4CC, 0xFF9A5A, max(0, abs(t - .5) * 3 - .6)) if weather == "clear" or wamt < .5 then glow(x, y, c, .9, true) circle(x, y, 27, 0xFFFBE8) sunX = x end end
  if bow > 0 then local q = min(1, bow / 3, (14 - bow) / 2) * .4 for i = 1, 5 do ring(520 - push * .2, 400, 312 - i * 8, 8, BOW[i], q) end end
  if shoot then local t = 1 - shoot[4] / .7 local x, y = shoot[1] - shoot[3] * t, shoot[2] + shoot[3] * .45 * t line(x, y, x + 46 * (1 - t) + 8, y - 21 * (1 - t) - 4, 2.5, 0xFFFFFF, 1 - t) end
  if bolt then for i = 1, #bolt - 3, 2 do line(bolt[i], bolt[i + 1], bolt[i + 2], bolt[i + 3], 3.5, 0xF4F6FF) end end
  -- mountains, with snow on the high ones
  local tb = RID[pmix < .5 and pa or pb] if tb[1].step then blocks(1, CX * .05 + push, 322 + lift, grow_, MT, col.far) else
    if (pmix < .5 and pa or pb) == 2 then                      -- snow caps: first white, then the bare rock below it
      for i = 0, 50 do local h = (268 + lift - AT[i]) * .5 KT[i] = AT[i] + (h > 0 and h + (i * 7 % 3 - 1) * min(8, h * .4) or 0) end
      fillTo(AT, KT, col.cap) fillTo(KT, MT, col.far)
    else fillTo(AT, MT, col.far) end
  end
  -- the sights stand between the mountains and the hills. In a change of place they sink, and the next ones rise
  local id, sink = pmix < .5 and pa or pb, ease(abs(pmix * 2 - 1))   if sink > .5 then                                          -- a lake, and everything behind it upside down in the water
    local y = 334 + lift local f = 0 while f < 50 and BT[f] < y and BT[f + 1] < y do f = f + 1 end local x0 = f * 16
    rect(x0, y, 800 - x0, 46, col.water) local c, bend = mixc(col.water, col.far, .55), sin(clock * 1.3) * 2
    if tb[1].step then local w = 2048 * grow_ for _, b in ipairs(tb[1].step) do local x = (b[1] * grow_ - (CX * .05 + push) * grow_) % w if x > 800 then x = x - w end local r = x + b[2] * grow_ if r > x0 then x = max(x, x0) local h = min(44, b[3] * .42) rect(x + bend, y, r - x, h, c) if col.k > .3 and b[1] % 3 == 0 then rect(x + 5, y + 3, 3, h * .7, 0xFFD98A, .45) end end end
    else for i = f, 49 do local h = min(44, (y - AT[i]) * .42) if h > 0 then rect(i * 16 + (i % 3 - 1) * bend, y, 16, h, c) end end end
    if day < .64 and weather == "clear" then for i = 0, 5 do local w = 34 - i * 4 + sin(clock * 3 + i * 2) * 8 rect(sunX - w, y + 4 + i * 7, w * 2, 2.5, 0xFFF3CF, .75) end end
    for i = 0, 6 do local x = (i * 137 + clock * 5 - CX * .09 - push) % 860 - 40 if x > x0 then rect(x, y + 5 + i * 11 % 34, 26 + i * 7 % 20, 1.6, col.s2, .8) end end
  end
  sightLow = min(480, 344 + lift + 50 * grow_ + (1 - sink) * 260)
  local c, d = mixc(col.mid, col.haze, .22), mixc(col.mid, col.far, .75)
  for _, s in ipairs(SIGHTS[id]) do local x = (s[1] - CX * .085 - push * 1.15) % 1560 - 300 if x > -230 and x < 1010 then s[2](x, 344 + lift + (1 - sink) * 260, grow_, c, d) if col.k > .3 then glow(x, 318 + lift, 0xFFC27A, (col.k - .3) * 1.5 * sink) end end end
  if tb[2].step then blocks(2, CX * .13 + push * 1.3, 352 + lift, grow_, BT, col.mid) else fillTo(MT, BT, col.mid) end
end
local gapA, gapB = {}, {}
local function ground()
  local n = 0
  for i = 1, #chasms do local c = chasms[i]
    if c.x1 > CX - 1000 and c.x0 < CX + 1100 then
      local a, _, k = pj(c.x0 - 30, c.y, ZF) local b = pj(c.x1 + 30, hs(c.x1), ZF)
      if b > 0 and a < 800 then n = n + 1 gapA[n], gapB[n] = max(a, -9), min(b, 809)
        -- the far wall. It gets lost in mist further down
        local i0, i1 = max(0, floor(a / 16)), min(49, floor((b + 40) / 16)) local mist = mixc(col.haze, col.ice, .3)
        for i = i0, i1 do local x, y, e = i * 16, BT[i], BT[i + 1] if y < 480 then local t = max(y, e) grad(x, t, 16, max(20, 470 - t), col.ice, mist) line(x, y + 3, x + 16, e + 3, 6, col.wall) end end
        for m = 0, 2 do local px, py for j = 0, 9 do local w = c.x0 + c.w * j / 9 local q, y = pj(w, hs(w) + 26 + m * 38 + (j * 7 + m * 5) % 4 * 6, ZB) if px and q > 0 and px < 800 then line(px, py, q, y, (3 - m * .6) * k, m == 1 and col.wall or col.ice2, .75 - m * .15) end px, py = q, y end end      -- layers of old snow
        for j = 1, 6 do local w = c.x0 + c.w * (j - .4) / 6 local px, py = pj(w, hs(w) + 4, ZB) for m = 1, 4 do local q, y = pj(w + ((j * 5 + m * 7) % 5 - 2) * 9, hs(w) + m * (34 + j * 11 % 17), ZB) if px > 0 and px < 800 then line(px, py, q, y, (4.4 - m * .8) * k, col.ice2, .8 - m * .13) line(px + 3 * k, py, q + 3 * k, y, 1.3 * k, col.wall, .6) end px, py = q, y end end      -- cracks
        if cam.yaw > .05 then local q, y1 = pj(c.x0, c.y, ZB) local _, y0 = pj(c.x0, c.y, ZF) for x = a, min(q, 800), 6 do local t = (x - a) / max(1, q - a) rect(x, y0 + (y1 - y0) * t, 6, 480, mixc(col.wall, col.ice2, t * .7)) end end
      end
    end
  end
  -- the piste itself: a strip that goes away from us, then the cut side of the slope
  local top, face, deep, band, lit = col.top, col.face, skyDeep, 44 * ZOOM, mixc(col.top, 0xFFFFFF, .35)
  for i = 0, 49 do
    local x, y, z, b, e = i * 16, FT[i], FT[i + 1], BT[i], BT[i + 1] local x1, hit = x + 16, false
    for j = 1, n do if x1 > gapA[j] and x < gapB[j] then hit = j end end
    if b < 480 or e < 480 then
      local d, g = e - b, z - y
      if not hit then
        if d < 1 and d > -1 then rect(x, b, 16, y - b + 5, top) else local m = b + d * .5 local u, v = max(b, m), max(m, e) rect(x, u, 8, y + g * .5 - u + 1, top) rect(x + 8, v, 8, z - v + 1, top) local w = abs(d) w, d = max(4.5, w * .5), 2 + w * .16 line(x, b + d, x1, e + d, w, top) end
        if y < 480 or z < 480 then
          if g < 9 and g > -9 then rect(x, y + g * .25, 8, band, face) rect(x + 8, y + g * .75, 8, band, face) else for j = 0, 7 do rect(x + j * 2, y + g * (j * .125 + .06), 2, band + 4, face) end end
          local v, l = y + g * .5 + band, max(sightLow, 345 + i * 2.4) if v < 480 then if v < l then rect(x, v, 16, l - v, deep) end line(x, y + band, x1, z + band, max(7, abs(g) * .5), face) end
          line(x, y + 1, x1, z + 1, 3.8, lit)
        end
      else                                                     -- here a chasm begins or ends
        local p, q = gapA[hit], gapB[hit]
        for s = 0, 1 do local l, r = s == 0 and x or max(x, q), s == 0 and min(x1, p) or x1 if r > l then local t = ((l + r) / 2 - x) / 16 local u, v = b + d * t, y + g * t rect(l, u, r - l, v - u + 1, top) rect(l, v, r - l, band, face) if v + band < 480 then rect(l, v + band, r - l, 480 - v - band, deep) end line(l + 1, v + 1, r - 1, v + 1, 3.6, lit) end end
      end
    end
  end
end
-- the broken edges of a chasm: every facet gets light from where the sun stands
local DEPTH = { 0, 22, 58, 100, 150, 208, 280, 370 }
local function cliffs()
  local lx, ly = cos(day / .64 * pi) * -.75, -.65 local rock = tc((pmix < .5 and pa or pb) == 4 and 0x8D5E42 or 0x66738C) local hi, lo = mixc(rock, 0xFFFFFF, .3), mixc(rock, col.ice2, .62)
  for i = 1, #chasms do local c = chasms[i]
    for side = -1, 1, 2 do local ex, ey = side < 0 and c.x0 or c.x1, side < 0 and c.y or hs(c.x1) local q = side < 0 and c.l or c.r local sx = pj(ex, ey, ZF)
      if sx > -90 and sx < 890 then
        local px, py, ix, iy, kk
        for j = 1, 8 do
          local d = DEPTH[j] local x, y, k = pj(ex - side * q[j][1], ey + d, ZF) local w = ex + side * q[j][2] local u, v = pj(w, hs(w) + d + (j % 2) * 9, ZF) kk = k
          if px and py < 480 then
            local nx, ny = (y - py) * -side, (x - px) * side local n = sqrt(nx * nx + ny * ny) + .01 local f = max(0, min(1, .5 + .6 * (nx * lx + ny * ly) / n - j * .05)) local c1 = mixc(lo, hi, f)
            tri(px, py, x, y, ix, iy, c1) tri(x, y, u, v, ix, iy, mixc(c1, lo, .4)) line(px, py, x, y, 1.6, c1)
            if j % 3 == 0 then line(ix, iy, x, y, 1.6 * k, hi, .5) end
          end
          px, py, ix, iy = x, y, u, v
        end
        local x, y, k = pj(ex - side * (q[1][1] + 3), ey - 1, ZF) local h = ex + side * 34 local m, n = pj(h, hs(h), ZF) local e, f = pj(ex + side * 90, hs(ex + side * 90), ZF) line(e, f + 2 * k, m, n + 2 * k, 8 * k, col.top) line(m, n + 2 * k, x, y + 2 * k, 8 * k, col.top) circle(x + side * 5 * k, y + 5 * k, 6 * k, col.top)      -- snow hangs over the edge
        for j = 0, 3 do local a = x + side * (4 + j * 13) * k tri(a - 3 * k, y + 5 * k, a + 3 * k, y + 5 * k, a, y + (16 + j * 7 % 13) * k, mixc(col.wall, 0xFFFFFF, .5)) end
      end
    end
  end
end
local TREE = {
  function(x, y, k, v) if v < 3 then line(x, y, x + 5 * k, y - 62 * k, 5 * k, tc(0x7A4B38)) for i = 0, 3 do circle(x + (i % 2 * 18 - 6) * k, y - (48 + i * 9) * k, (13 - i) * k, tc(i % 2 == 0 and 0x2F5B4C or 0x3D6E58)) end else for i = 0, 4 do circle(x + (i - 2) * 8 * k, y - (3 + i * 3 % 5) * k, 6 * k, tc(i % 2 == 0 and 0x8E5B8C or 0x6F7F5A)) end end end,
  function(x, y, k) rect(x - 2.5 * k, y - 12 * k, 5 * k, 14 * k, tc(0x5E4335)) for i = 0, 2 do local w, b = (23 - i * 5) * k, y - (8 + i * 18) * k tri(x - w, b, x, b - 32 * k, x + w, b, tc(0x2B5F5A)) tri(x - w * .5, b - 16 * k, x, b - 32 * k, x + w * .5, b - 16 * k, tc(0xF2F7FA)) end end,
  function(x, y, k, v) if v < 3 then local c = tc(0x26303A) line(x, y, x, y - 62 * k, 3.4 * k, c) rect(x - 5 * k, y - 6 * k, 10 * k, 6 * k, c) line(x - 8 * k, y - 54 * k, x + 8 * k, y - 54 * k, 2 * k, c) if col.k > .3 then glow(x, y - 68 * k, 0xFFD98A, .7) end rrect(x - 5 * k, y - 75 * k, 10 * k, 13 * k, 3 * k, col.k > .2 and 0xFFE3A3 or tc(0xE6EDF2)) line(x - 6 * k, y - 76 * k, x + 6 * k, y - 76 * k, 3 * k, c)
    else local c = tc(0x5B4A44) line(x, y, x, y - 34 * k, 6 * k, c) for i = -2, 2 do line(x, y - 30 * k, x + i * 12 * k, y - (62 - abs(i) * 7) * k, 2.6 * k, c) circle(x + i * 11 * k, y - (60 - abs(i) * 7) * k, 9 * k, tc(0x9C7B4E), .8) end end end,
  function(x, y, k, v) local w = sin(clock * 1.4 + x * .01) * 2 * k if v < 4 then local t = tc(0x7D634A) line(x, y, x + 5 * k, y - 36 * k, 5.5 * k, t) line(x + 5 * k, y - 36 * k, x + 14 * k, y - 76 * k, 4.5 * k, t) for j = 0, 6 do local a = pi * j / 6 local ex, ey = x + 14 * k + cos(a) * 31 * k + w, y - 76 * k - sin(a) * 12 * k local c = tc(j % 2 == 0 and 0x2E7D46 or 0x4FA55B) line(x + 14 * k, y - 77 * k, ex, ey, 4.5 * k, c) line(ex, ey, ex + cos(a) * 9 * k, ey + 13 * k, 3.4 * k, c) end circle(x + 11 * k, y - 71 * k, 4 * k, tc(0x8A6B3C)) circle(x + 18 * k, y - 71 * k, 4 * k, tc(0xA3854A))
    else for i = -2, 2 do line(x, y, x + i * 11 * k + w, y - (42 - abs(i) * 9) * k, 8 * k, tc(i % 2 == 0 and 0x57A84F or 0x3F8F4B)) end end end,
  function(x, y, k, v) if v < 3 then local c = tc(0x2F3B3A) line(x, y, x, y - 72 * k, 3.4 * k, c) line(x, y - 72 * k, x + 17 * k, y - 78 * k, 3 * k, c) if col.k > .3 then glow(x + 18 * k, y - 73 * k, 0xFFD98A, .7) end line(x + 13 * k, y - 76 * k, x + 24 * k, y - 76 * k, 5 * k, col.k > .2 and 0xFFE3A3 or tc(0xD9E0E4)) if v == 1 then rect(x + 2 * k, y - 60 * k, 21 * k, 9 * k, tc(0x2E7D55)) end
    else local c = tc(0x4F4A55) line(x, y, x, y - 30 * k, 5 * k, c) for i = -2, 2 do line(x, y - 26 * k, x + i * 11 * k, y - (58 - abs(i) * 8) * k, 2.2 * k, c) line(x + i * 6 * k, y - (43 - abs(i) * 4) * k, x + i * 6 * k + 6 * k, y - 60 * k, 1.6 * k, c) end end end,
}
local ROCK = {
  function(x, y, k) local a, b = tc(0x5D6474), tc(0x8A92A3) circle(x - 5 * k, y - 8 * k, 12 * k, a) circle(x + 8 * k, y - 6 * k, 9 * k, a) circle(x - 6 * k, y - 11 * k, 8 * k, b) circle(x - 6 * k, y - 17 * k, 5 * k, tc(0xF4F6FA)) end,
  function(x, y, k) local a = tc(0x6B4A38) line(x - 13 * k, y - 8 * k, x + 13 * k, y - 8 * k, 15 * k, a) circle(x + 14 * k, y - 8 * k, 7.5 * k, tc(0xD9B48A)) ring(x + 14 * k, y - 8 * k, 5 * k, 1.5 * k, a) line(x - 12 * k, y - 15 * k, x + 9 * k, y - 15 * k, 4 * k, tc(0xF7FAFD)) end,
  function(x, y, k) local a = tc(0xC5322C) rect(x - 9 * k, y - 30 * k, 18 * k, 31 * k, a) line(x - 7 * k, y - 32 * k, x + 7 * k, y - 32 * k, 6 * k, a) rect(x - 6 * k, y - 25 * k, 12 * k, 2.5 * k, tc(0x23262F)) rect(x - 5 * k, y - 19 * k, 10 * k, 7 * k, tc(0xF5EFE2)) rect(x - 10 * k, y - 4 * k, 20 * k, 5 * k, tc(0x23262F)) rect(x - 8 * k, y - 30 * k, 2.5 * k, 26 * k, tc(0xE2655A)) end,
  function(x, y, k) for i = -1, 1 do local q = x + i * 11 * k local c = tc(i == 0 and 0xB8603A or 0xCB7B4B) circle(q, y - 9 * k, 9 * k, c) line(q - 4 * k, y - 18 * k, q + 4 * k, y - 18 * k, 4 * k, c) line(q - 7 * k, y - 10 * k, q + 7 * k, y - 10 * k, 1.6 * k, tc(0xF1D9A6)) end end,
  function(x, y, k) local a = tc(0xD8402F) rect(x - 7 * k, y - 22 * k, 14 * k, 23 * k, a) circle(x, y - 22 * k, 7 * k, a) line(x - 11 * k, y - 15 * k, x + 11 * k, y - 15 * k, 6 * k, tc(0xE8A33D)) rect(x - 10 * k, y - 4 * k, 20 * k, 5 * k, tc(0x9C2C22)) circle(x, y - 29 * k, 3 * k, tc(0xE8A33D)) end,
}
local ROOF = {                                                 -- wall, roof, window, chimney
  { 0xA9A39C, 0x5A5F6E, 0xF6D98E, 1 }, { 0x9A6440, 0x5E3B2B, 0xFFE0A0, 1 }, { 0xA8584A, 0x474D5C, 0xF6E3B0, 2 }, { 0xCF9A5C, 0xA9B6BE, 0x4A3328, 0 }, { 0x8C4F43, 0x3E3A48, 0xF8D98A, 3 } }
local function railY(r, x) local t = (x - r.x0) / (r.x1 - r.x0) return r.y0 + (r.y1 - r.y0) * t + r.sag * 4 * t * (1 - t) end
local function drawRail(r, id)
  local x0, y0, k = pj(r.x0, r.y0, 6) local x1, y1, k1 = pj(r.x1, r.y1, 6) if x1 < -40 or x0 > 840 then return end
  if r.kind == "wire" then
    local c, wire = tc(0x3B3038), tc(0x2A2630)
    for _, q in ipairs { r.x0 - 4, (r.x0 + r.x1) / 2, r.x1 + 4 } do local x, y, z = pj(q, hs(q), 14) if x > -20 and x < 820 then line(x, y + 4, x, y - 128 * z, 5 * z, c) line(x - 9 * z, y - 121 * z, x + 9 * z, y - 121 * z, 3 * z, c) end end
    local px, py = x0, y0 for j = 1, 10 do local q = r.x0 + (r.x1 - r.x0) * j / 10 local a, b, z = pj(q, railY(r, q), 6) if a > -60 and px < 860 then line(px, py, a, b, 2.6 * z, wire)
        local fx, fy = (px + a) / 2, (py + b) / 2 + 9 * z line(fx, fy - 9 * z, fx, fy, 1.2, wire) if col.k > .22 and j % 2 == 0 then glow(fx, fy + 6 * z, 0xFFB45A, .55) end rrect(fx - 6 * z, fy, 12 * z, 13 * z, 5 * z, col.k > .2 and 0xFFC56E or tc(j % 2 == 0 and 0xE8A33D or 0xD8402F)) rect(fx - 3 * z, fy - 1.5 * z, 6 * z, 2.5 * z, wire) end px, py = a, b end
  else
    local d = ROOF[id] local wall, roof = tc(d[1]), tc(d[2])
    for x = max(0, x0), min(800, x1), 4 do local y = y0 + (y1 - y0) * (x - x0) / (x1 - x0) local f = x / 16 local n = f // 1 | 0 local u = FT[n] if u then u = u + ((FT[n + 1] or u) - u) * (f - n) if u > 480 then u = 480 end if u > y + 6 * k then rect(x, y + 6 * k, min(4, x1 - x), u - y - 6 * k, wall) end end end
    local n = max(2, floor((r.x1 - r.x0) / 62)) for j = 0, n - 1 do local q = r.x0 + (j + .5) * (r.x1 - r.x0) / n local a, b, z = pj(q, railY(r, q) + 22, 5) if a > -20 and a < 820 then local w = col.k > .22 and d[3] or tc(0x54677D) if j == n // 2 then rect(a - 8 * z, b, 16 * z, 48 * z, tc(0x3A2A26)) circle(a + 4 * z, b + 24 * z, 1.6 * z, 0xE8B04A) else rrect(a - 9 * z, b, 18 * z, 22 * z, 2, tc(0xF1EBDD)) rect(a - 7 * z, b + 2 * z, 14 * z, 18 * z, w) rect(a - 1, b + 2 * z, 2, 18 * z, tc(0xF1EBDD)) end end end
    if d[4] > 0 then local q = r.x1 - 36 local a, b, z = pj(q, railY(r, q), 22) if d[4] == 3 then for i = -1, 1, 2 do line(a + i * 9 * z, b, a + i * 9 * z, b - 18 * z, 3 * z, roof) end rect(a - 14 * z, b - 42 * z, 28 * z, 26 * z, tc(0x7A5542)) tri(a - 17 * z, b - 41 * z, a, b - 56 * z, a + 17 * z, b - 41 * z, tc(0x5B4036)) else for i = 1, d[4] do rect(a - i * 13 * z, b - 22 * z, 10 * z, 24 * z, wall) rect(a - i * 13 * z - 1, b - 24 * z, 12 * z, 5 * z, roof) end circle(a - 6 * z, b - (32 + clock * 9 % 14) * z, 6 * z, 0xFFFFFF, .3) end end
    line(x0 - 8 * k, y0 + 3 * k, x1 + 8 * k1, y1 + 3 * k, 9 * k, roof) if id ~= 4 then line(x0 - 8 * k, y0, x1 + 8 * k1, y1, 4 * k, tc(0xF6F8FB)) else for j = 1, n * 3 do local t = j / (n * 3 + 1) local a, b = x0 + (x1 - x0) * t, y0 + (y1 - y0) * t line(a, b, a, b + 6 * k, 1.5, wall) end end
  end
end

local T, combo, score, flow, boost, toast, zen, spare, dead, power, safe = {}, { n = 0, p = 0 }, 0, 0, 0, {}, false, 0, 0, { 0, 0, 0 }, 0
local hold, holdT, buffer, coyote, auto, wing, say, sayT, bits, trail = false, 0, 0, 0, true, 0, "", 0, {}, {}
shake, coinPop, lines_ = 0, 0, 0
local startX, lastPlace, over, newBest = 0, 0, nil, false
local bn = 0

-- 10. THE RIDER -----------------------------------------------------
-- Baked pictures of the 3D model. The board can't turn a picture, so there is one for every angle. The scarf and the hair are worked out live
R = {}                                                        -- the one who is riding now
local function strand(l, ax, ay, len, wx, wy, dt)             -- cloth: every knot has speed, weight and wind, and keeps its distance to the one before
  l[1][1], l[1][2] = ax, ay if dt < .0004 then return end
  local n = #l local air = min(1, 7 * dt)
  for i = 2, n do local q = l[i] local f = sin(clock * 15 - i * 1.1) * 420 + sin(clock * 6.3 + i) * 260
    q[3] = q[3] + (wx - q[3]) * air q[4] = q[4] + (wy - q[4]) * air + (330 + f) * dt q[5], q[6] = q[1], q[2] q[1], q[2] = q[1] + q[3] * dt, q[2] + q[4] * dt end
  for i = 2, n do local p, q = l[i - 1], l[i] local dx, dy = q[1] - p[1], q[2] - p[2] if i > 2 then local o = l[i - 2] dx, dy = dx + (p[1] - o[1] - dx) * .3, dy + (p[2] - o[2] - dy) * .3 end local d = len / (sqrt(dx * dx + dy * dy) + .01) q[1], q[2] = p[1] + dx * d, p[2] + dy * d
    local m = 1 / dt q[3], q[4] = max(-1400, min(1400, (q[1] - q[5]) * m)), max(-900, min(900, (q[2] - q[6]) * m)) end
end
local function knots(x, y, n, len) local l = {} for i = 1, n do l[i] = { x - i * len, y, 0, 0, x, y } end return l end
TEAL, GOLD = 0x1C7C9C, 0xE8C22A
function scarf(l, w, sx)                                       -- sx: from world to screen, or nil when it already is on the screen
  local px, py for i = 1, #l do local x, y = l[i][1], l[i][2] if sx then x, y = pj(x, y, 0) end
    if px then local c = tr((i // (#l > 9 and 2 or 1)) % 2 == 0 and TEAL or GOLD) line(px, py, x, y, w, c) if w > 12 then line(px, py - w * .27, x, y - w * .27, w * .18, 0xFFFFFF, .16) line(px, py + w * .3, x, y + w * .3, w * .16, 0x0A2030, .2) end end px, py = x, y end
end
shotA, shotB, shotT = nil, nil, 0
function shaded(img, n, i, x, y, a) sprite(img, n, i, x, y, -1, a) if col.k > .12 then sprite(img, n, i, x, y, col.amb, (a or 1) * col.k * .52) end end
function hair(x, y, s, wind)                                   -- loose tips on top of the hair, always moving
  for i = 0, 10 do local f = i / 10 local a, b = x + (112 + f * 50) * s, y + (HY - f * 4 + (i % 2) * 3) * s local w = sin(clock * 9 + i * 1.3) + sin(clock * 4.1 + i) * .8
    local c, d = a - (4 + w * 2) * s, b - (6 + w * 1.6) * s line(a, b + 3 * s, c, d, 3.4 * s, 0x15161A) line(c, d, c - (5 + w * 2.4) * s, d - (1.5 + w) * s, 1.8 * s, 0x202228) end
end
HY = 90
function drawShot(kind, x, y, dt, yaw, a)                      -- the close pictures: the whole body, or the face
  if kind == 1 then
    if not shotA then shotA = knots(x + 98, y + 74, 12, 9) end strand(shotA, x + 98, y + 74, 9, -430, 10, dt) scarf(shotA, 14) shaded(IM.body, 1, 0, x, y, a)
  else
    if not shotB then shotB = knots(x + 96, y + 208, 14, 17) end strand(shotB, x + 96, y + 208, 17, -640, -60, dt) scarf(shotB, 33) for i = -1, 1 do local p, q = shotB[14], shotB[13] line(p[1], p[2] + i * 10, p[1] + (p[1] - q[1]) * .9, p[2] + i * 13 + (p[2] - q[2]) * .7, 5, tr(GOLD)) end
    local p = max(0, min(1.999, yaw)) local i = floor(p) local f = max(0, min(1, (p - i - .3) / .4)) if f < 1 then shaded(IM.face, 3, i, x, y, a) end if f > .02 then if f < 1 then sprite(IM.face, 3, i + 1, x, y, -1, f) else shaded(IM.face, 3, i + 1, x, y) end end hair(x - p * 8, y, 1, 1)
  end
end
function drawRider(r)
  local x, y = pj(r.x, r.y, r.z)
  if dead > 0 and r.why ~= "fell" then                         -- the fall: over and over, then he lies in the snow. The board flies off
    local i = r.lie and (dead > 1.25 and 7 or 6) or floor(r.tum or 0) % 6 shaded(IM.fall, 8, i, x - 45, y - (r.lie and 57 or 70))
    if r.bx then local a, b = pj(r.bx, r.by, 0) local c, s = cos(r.ba) * 36, sin(r.ba) * 36 line(a - c, b + s, a + c, b - s, 6, tr(0xD9A72C)) line(a - c * .6, b + s * .6 - 2, a + c * .6, b - s * .6 - 2, 2, tr(0xF6E3A8)) end
    return
  end
  scarf(r.cloth, 6.5, true)
  if r.fly then local s, c = sin(r.A), cos(r.A) for j = -1, 1, 2 do tri(x + 26 * c, y - 40 - 26 * s, x - 38 * c, y - 30 + 38 * s, x - 10, y - 40 - j * 30, tr(j < 0 and RED or 0xA32F24)) end end
  if r.air then shaded(IM.spin, 24, floor(r.A / (2 * pi) * 24 + .5) % 24, x - 43, y - 74)
  else local i = max(0, min(10, floor((math.deg(wrap(r.A)) + 40) / 6 + .5))) if r.c > .56 then i = i + 11 end shaded(IM.ride, 22, i, x - 38, y - 75) end
end
local function cloth(r, dt)
  local s, c = sin(r.A), cos(r.A) local h, f, o = r.air and 24 or 56 - r.c * 12, 5, r.air and 37 or 0
  strand(r.cloth, r.x + f * c - h * s, r.y - o - f * s - h * c, 7.5, 40, 0, dt)
end
local function newRider(x, y)
  return { x = x, y = y, v = 330, vx = 330, vy = 0, A = -.25, w = 0, z = 0, ph = 0, roll = 0, turn = 0, c = .4, cv = 0, grab = 0, rot = 0, flips = 0, t = 0, cloth = knots(x, y - 50, 8, 7.5) }
end
-- Animals of every place. They run downhill too, and they get in the way
local BEAST = {                                                -- body, belly, length, height, neck, horns, tail
  { 0x9A5F38, 0xD9B48A, 30, 27, 17, "antler", 4 }, { 0x7D6A58, 0xCDBBA3, 25, 20, 11, "curve", 4 }, { 0xD8682B, 0xF4E8DA, 25, 13, 6, "ear", 19 }, { 0x2E2A2C, 0x57504F, 23, 17, 9, "short", 6 }, { 0x6E7686, 0xE9ECF1, 27, 18, 9, "ear", 14 } }
function drawBeast(b, id)
  local gx = hs(b.x) local x, y, k = pj(b.x, gx - b.h, b.z) if x < -70 or x > 870 then return end k = k * b.s
  local B = BEAST[id] local body, light, dark = tc(B[1]), tc(B[2]), mixc(tc(B[1]), 0, .3) local L, H = B[3] * k, B[4] * k local run = min(1, b.v / 200) local sl = -atan(slope(b.x)) * .8 + (b.h > 2 and .15 or sin(b.ph * 2) * .09 * run) if b.roll then sl = sl + b.roll end
  local c, s = cos(sl), sin(sl) local function at(u, v) return x + u * c - v * s, y - u * s - v * c end
  line(x - L * .7, y + b.h * k, x + L * .7, y + b.h * k, 4 * k, 0x1B2550, .2)
  for i = 0, 3 do local fx = (i < 2 and -.42 or .42) * L + (i % 2) * 3 * k local p = b.ph * 2 + (i < 2 and 0 or 2.2) + (i % 2) * .7 local sw = sin(p) * .75 * run + (b.h > 2 and (i < 2 and -.9 or .9) or 0) local up = max(0, cos(p)) * .35 * run
    local a, d = at(fx, H) local e, f = at(fx + sin(sw) * H * .5, H * (.5 + up * .3)) local g, h = at(fx + sin(sw * 1.5) * H * .8, H * up) line(a, d, e, f, 4.6 * k, i % 2 == 0 and dark or body) line(e, f, g, h, 3 * k, i % 2 == 0 and dark or body) end
  local a, d = at(-L * .45, H * 1.12) local e, f = at(L * .42, H * 1.16) line(a, d, e, f, 11.5 * k, body) local g, h = at(-L * .3, H * .97) local m, n = at(L * .34, H * .98) line(g, h, m, n, 5 * k, light) line(a, d - 3 * k, e, f - 3 * k, 2.4 * k, 0xFFFFFF, .16)
  local T = B[7] local tx, ty = at(-L * .5 - T * k, H * 1.2 + sin(b.ph * 2) * 3 * k + (T > 10 and 2 or 3) * k) line(a, d, tx, ty, (T > 10 and 6.5 or 3.6) * k, body) if T > 10 then circle(tx, ty, 3.4 * k, light) end
  local nx, ny = at(L * .5 + B[5] * .55 * k, H * 1.2 + B[5] * k) line(e, f, nx, ny, 6.4 * k, body) local hx, hy = at(L * .5 + (B[5] * .55 + 9) * k, H * 1.2 + (B[5] - 2) * k) line(nx, ny, hx, hy, 5.4 * k, body) circle(hx, hy, 2.2 * k, dark) circle(nx + 2.4 * k, ny - 1.2 * k, 1.1 * k, 0x14100E)
  local o = B[6] local horn = tc(0xE4D6BE)
  if o == "antler" then for j = -1, 1, 2 do local p, q = nx - 5 * k + j * 3 * k, ny - 13 * k line(nx - k, ny - 2 * k, p, q, 1.8 * k, horn) line(p, q, p + 5 * k, q - 5 * k, 1.5 * k, horn) line(p, q, p - 5 * k, q - 4 * k, 1.5 * k, horn) end
  elseif o == "curve" then local p, q = nx - 3 * k, ny - 11 * k line(nx, ny - 2 * k, p, q, 2.8 * k, horn) line(p, q, p - 8 * k, q - 1 * k, 2.4 * k, horn) line(p - 8 * k, q - k, p - 11 * k, q + 5 * k, 1.8 * k, horn)
  elseif o == "short" then line(nx, ny - 2 * k, nx - 5 * k, ny - 8 * k, 2 * k, horn) line(nx - 2 * k, ny, nx - 8 * k, ny + 3 * k, 2.6 * k, dark)
  else tri(nx - 4 * k, ny - k, nx - 2.5 * k, ny - 9 * k, nx + 1.5 * k, ny - 2 * k, dark) end
end
function herd(g)                                               -- what the animals and the birds do
  local r = R
  for i = 1, #beasts do local b = beasts[i] local d = b.x - r.x
    if b.v > 0 or d < 640 then
      if b.v == 0 then snd(300, 200, 90, .5, .08) end b.v = toward(b.v, b.top, g * 1.6) b.x = b.x + b.v * g b.ph = b.ph + g * (4 + b.v / 40)
      local c = chasmAt(b.x + 26) if c and not b.over then b.over, b.x0 = c, b.x end      -- animals jump too
      if b.over then local t = (b.x - b.x0) / (b.over.w + 60) b.v = max(b.v, 330) b.h = 150 * sin(pi * min(1, t)) if t >= 1 then b.over, b.h = nil, 0 end
      else b.hop = (b.hop or rnd() * 2) - g if b.hop < 0 then b.hop = 1.2 + rnd() * 2 b.hv = 190 end if b.hv then b.h = b.h + b.hv * g b.hv = b.hv - 900 * g if b.h <= 0 then b.h, b.hv = 0, nil end end end
      if b.hit then b.hit = b.hit - g b.roll = (b.roll or 0) + 9 * g if b.hit < 0 then b.hit, b.roll = nil, nil b.done = true end end
      if g > 0 and rnd() < g * 14 and b.h < 2 then puff(b.x - 12, hs(b.x), b.z, b.v * .4, -rnd(20, 80), 2) end
      if not b.done and not b.hit and dead == 0 and not auto then
        local high = r.y < hs(b.x) - 40 * b.s
        if abs(d) < 24 and not r.rail and not high and safe <= 0 then
          b.hit = .7 b.hv = 260 snd(330, 140, 200, .5, .3)
          if power[3] > 0 or zen then else
            local lost = min(5, T.c or 0) T.c = (T.c or 0) - lost for _ = 1, lost * 2 do puff(r.x, r.y - 30, 0, rnd(-60, 330), -rnd(120, 330), 4, 0xFFC933) end shake = .35 boost = 0 combo.n, combo.p = 0, 0 r.cv = 7
            if clock - (r.bump or -9) < 3 then crash("animal") else r.bump = clock if r.air then r.vx = r.vx * .75 else r.v = r.v * .58 end safe = max(safe, .8) say, sayT = lost > 0 and "Bumped! -" .. lost .. " coins" or "Bumped!", 1.2 end
          end
        elseif d < -20 and not b.past then b.past = true if r.air then count("h") trick("Clean leap", 30) end end
      end
    end
  end
  for i = 1, #birds do local b = birds[i] if b.t then b.t = b.t + g elseif b.x - r.x < 260 then b.t = 0 if i % 3 == 0 then snd(1900, 2500, 60, .2, .06) end end end
end
function drawBirds() for i = 1, #birds do local b = birds[i] local t = b.t or 0 if t < 3 then local x, y, k = pj(b.x + t * 240 + t * t * 40, hs(b.x) - 3 - t * (90 + i % 4 * 22) - t * t * 22, b.z) if x > -20 and x < 820 and y > -20 then local c = tc(0x2B303C) if t == 0 then line(x - 3 * k, y - 3 * k, x + 3 * k, y - 4 * k, 4 * k, c) circle(x + 5 * k, y - 7 * k, 2 * k, c) else local f = sin(clock * 21 + b.p) * 7 * k line(x, y, x - 7 * k, y - f, 2.2 * k, c) line(x, y, x + 7 * k, y - f, 2.2 * k, c) line(x - 3 * k, y + k, x + 4 * k, y, 3 * k, c) end end end end end

-- 11. THE RUN -------------------------------------------------------
function puff(x, y, z, vx, vy, s, c) if bn < 46 then bn = bn + 1 bits[bn] = { x, y, z, vx, vy, 1, s, c } end end
function tell(s) toast[#toast + 1] = { s = s, t = 2.6 } snd(660, 990, 120, 0, .2) end
function metres() return max(0, (R.x - startX) / 32) end
function count(k, n) T[k] = (T[k] or 0) + (n or 1) end
function best(k, n) if n > (T[k] or 0) then T[k] = n end end
function goalNow(i) local g = goals[i] local base = TOTAL[g.k] if base then return S.prog[i] + (T[base] or 0) end return T[g.k] or 0 end
function checkGoals()
  if auto or zen then return end
  for i, g in ipairs(goals) do if S.done[i] == 0 and goalNow(i) >= g.n then S.done[i] = 1 tell(g.s) end end
end
function trick(name, p) combo.n = combo.n + 1 combo.p = combo.p + p say, sayT = name, 1.4 best("l", combo.n) end
function bank()
  if combo.n > 0 then
    local p = floor(combo.p * combo.n * 1) score = score + p best("b", p) flow = min(1, flow + combo.n * .17)
    say, sayT = (boost > .3 and "Boost!  +" or "+") .. p, 1.3 snd(520, 1040, 140, 0, .22) combo.n, combo.p = 0, 0
  end
end
function world(place)                                    -- a fresh mountain
  H, gi, gy, gs = {}, -90, 0, .25 for i = -90, -90 do H[i] = 0 end
  chasms, rocks, rails, stamps, kites, boxes, trees = {}, {}, {}, {}, {}, {}, {} beasts, birds, nextBeast, nextBird, shake = {}, {}, 4200, 1500, 0
  last, treeAt, tail, nextBox, nextKite = "", -1400, -90, 3600, 2600
  seg(2000, .27) grow(0) startX = 0 R = newRider(0, hs(0)) R.v = 330
  T, combo, score, flow, boost, power, bits, trail, bn = {}, { n = 0, p = 0 }, 0, 0, 0, { 0, 0, 0 }, {}, {}, 0
  dead, over, wing, safe, hold, buffer, sayT, lastPlace = 0, nil, 0, 0, false, 0, 0, 0
  cine.on, cine.w, cine.t = false, 0, 0 pa, pb, pmix = place, place, 0 shown = place sign = 3.5 spare = S.gear[5]
  cam.x, cam.y = 0, R.y - 20 weather, wleft, wamt = "clear", rnd(14, 24), 0 bow = 0 light() skyAt = 0
end
function begin(z) zen = z auto = false toast = {} day = ({ .06, .14, .3, .46, .52 })[rnd(5)] world(S.place) st = "run" snd(330, 660, 260, 0, .25) end
function leap(k)
  local r = R local th = atan(r.rail and (r.rail.y1 - r.rail.y0) / (r.rail.x1 - r.rail.x0) or slope(r.x)) local j = JUMP * RIDERS[1].jump * (k or 1)
  if r.air then r.vy = min(r.vy, 0) - j else r.vx, r.vy = r.v * cos(th) + j * max(0, sin(th)) * .35, r.v * sin(th) - j * cos(th) end
  r.air, r.rail, r.leapt, r.rot, r.flips, r.cv, r.offRail, r.t = true, nil, true, 0, 0, -5, r.rail and true or false, 0 coyote = 0 buffer = 0
  for _ = 1, 6 do puff(r.x - 14, r.y, r.z, r.vx * .5 + rnd(-60, 40), -rnd(30, 150), 2 + rnd() * 2.4) end snd(260, 520, 130, .15, .22)
end
function crash(why)
  local r = R if dead > 0 or safe > 0 then return end
  if spare > 0 and not auto and not zen and why ~= "fell" then spare = spare - 1 safe = 1.6 tell("Spare board used") r.A = -atan(slope(r.x)) r.w = 0 combo.n, combo.p = 0, 0 snd(300, 500, 200, .4, .3) return end
  dead = .01 r.why = why combo.n, combo.p = 0, 0 cine.on = false wing = 0 r.fly = false r.rail = nil hold = false shake = .5
  if why ~= "fell" then r.vx = max(r.vx * .8, r.v * .7, 200) r.air = true r.vy = -330 r.tum = 0 r.bx, r.by, r.bvx, r.bvy, r.ba = r.x, r.y - 8, r.vx * 1.25, -430, r.A
    for _ = 1, 26 do puff(r.x, r.y - 6, r.z + rnd(-14, 14), rnd(-120, 320), -rnd(40, 340), 3 + rnd() * 5) end snd(190, 50, 340, .8, .45) else snd(700, 90, 900, .1, .3) end
end
function landed(sl)
  local r = R local a = -atan(sl) local off = abs(wrap(r.A - a)) local easy = r.fly or auto or zen or power[2] > 0
  local impact = max(0, r.vy * cos(a) + r.vx * sin(a)) local flips, long = r.flips, r.t r.fly = false wing = 0
  if off > STRICT and not easy then r.air = false r.v = r.vx crash(off > 2 and "head" or "slip") if dead > 0 then return end end
  local c, s = cos(-a), sin(-a) r.v = max(220, r.vx * c + r.vy * s) r.air, r.leapt = false, false r.w = 0 r.A = a + wrap(r.A - a) * .4 r.cv = r.cv + min(11, impact * .017)
  -- a clean landing gives a push, and every backflip makes it stronger
  if off < STRICT * .62 and long > .55 then
    local p = .45 + flips * .55 boost = min(3, boost + p) r.v = r.v + 34 + flips * 42 lines_ = .5 say, sayT = "Boost!", 1 snd(240, 900, 260, .25, .28)
    for _ = 1, 8 + flips * 4 do puff(r.x - 10, r.y, r.z + rnd(-10, 10), r.v * .3 + rnd(-90, 60), -rnd(40, 220), 3 + rnd() * 3, 0xBFE6FF) end
  elseif off > STRICT * .75 and not easy then r.v = r.v * .78 say, sayT = "Shaky landing", 1 end
  if flips > 0 then if off < .3 then best("p", (T.p or 0) + 1) combo.p = combo.p + 15 tell("Perfect landing") end count("f", flips) best("F", flips) if r.offRail then count("j") end if r.over then count("X") end end
  if r.over then count("x") r.over = false end
  r.flips, r.t = 0, 0 if impact > 420 then shake = .22 end
  for _ = 1, min(16, 3 + floor(impact / 40)) do puff(r.x + rnd(-10, 14), r.y, r.z + rnd(-12, 12), r.v * .6 + rnd(-90, 120), -rnd(20, 60 + floor(impact * .3)), 2 + rnd() * 3.8) end
  snd(150, 80, 110, .7, min(.35, .08 + impact / 1600)) coyote = .09
end
function step(dt)                                        -- physics, 100 or more times a second
  local r, L = R, RIDERS[1] local rush = power[3] > 0
  if r.air then
    r.t = (r.t or 0) + dt local g = GRAV * (L.soft or 1) if power[2] > 0 then g = g * .6 end
    if r.fly then
      wing = wing - dt local want = hold and -70 or 150 r.vy = toward(r.vy, want, dt * 3.4) r.vx = toward(r.vx, 560, dt * 1.2) r.A = toward(r.A, hold and .25 or -.35, dt * 6) count("w", r.vx * dt / 32) if wing <= 0 then r.fly = false end
    else
      r.vy = r.vy + g * dt r.vx = r.vx - DRAG * .22 * r.vx * r.vx * dt
      if dead == 0 then
        if hold and holdT > .13 then r.w = toward(r.w, SPIN * L.spin, dt * 11) r.spun = true
        else                                                   -- let go: the body stretches and turns slower, then finds the slope again
          local gap = wrap(-atan(slope(r.x + r.vx * .25)) - r.A) if abs(gap) < 1.25 then r.w = r.w + (gap * 30 - r.w * 9.5) * dt else r.w = toward(r.w, 2.6, dt * 4) end
        end
      end
      r.A = r.A + r.w * dt r.rot = r.rot + r.w * dt
      if dead == 0 and r.rot > 5.3 + (r.flips or 0) * 2 * pi then r.flips = (r.flips or 0) + 1 local n = r.flips trick(n == 1 and "Backflip" or n == 2 and "Double backflip" or n == 3 and "Triple backflip" or n .. "x backflip", 20 + n * 40) snd(440 + n * 120, 880 + n * 160, 110, 0, .22) end
    end
    count("a", dt) local ox, oy = r.x, r.y r.x, r.y = r.x + r.vx * dt, r.y + r.vy * dt
    if dead == 0 and r.vy > 0 then for i = 1, #rails do local q = rails[i] if r.x > q.x0 and r.x < q.x1 and oy <= railY(q, max(q.x0, ox)) + 5 and r.y >= railY(q, r.x) then
      local s = (q.y1 - q.y0) / (q.x1 - q.x0) if abs(wrap(r.A + atan(s))) < 1.2 or auto or zen then
        r.rail, r.air, r.fly = q, false, false r.v = r.vx * cos(atan(s)) + r.vy * sin(atan(s)) * .5 r.y = railY(q, r.x) if r.flips and r.flips > 0 then count("f", r.flips) best("F", r.flips) if r.offRail then count("j") end r.flips = 0 end if r.over then count("x") r.over = false end
        r.cv = r.cv + 3 trick(q.kind == "wire" and "Wire ride" or "Roof ride", 25) snd(900, 1300, 90, .2, .2) return end end end end
    local c = chasmAt(r.x) local h = hs(r.x)
    if c then if dead == 0 and r.y > h + 26 then crash("fell") end
    elseif r.y >= h then
      if dead > 0 then if r.why ~= "fell" then if r.vy > 90 and dead > .1 then shake = .2 snd(130, 60, 120, .8, .25) for _ = 1, 7 do puff(r.x, h, r.z, r.vx * .5 + rnd(-90, 90), -rnd(40, 200), 3 + rnd() * 3) end end r.y = h r.vy = r.vy > 90 and -r.vy * .36 or 0 r.vx = r.vx * (r.lie and .955 or .9) if dead > .75 then r.lie = true r.vy = 0 end if rnd() < .4 and r.vx > 60 then puff(r.x, r.y, r.z, r.vx * .6, -rnd(20, 120), 3) end end
      elseif r.y > h + 26 and chasmAt(ox) then crash("fell") else r.y = h landed(slope(r.x)) end
    end
  else
    local sl if r.rail then local q = r.rail sl = (q.y1 - q.y0) / (q.x1 - q.x0) + q.sag * 4 * (1 - 2 * (r.x - q.x0) / (q.x1 - q.x0)) / (q.x1 - q.x0) else sl = slope(r.x) end
    local th = atan(sl) local c, s = cos(th), sin(th)
    local a = GRAV * s - (r.rail and .008 or FRICTION) * GRAV * c - DRAG / (L.speed * L.speed) * r.v * r.v
    if boost > 0 then a = a + 330 end if rush then a = a + 230 end if r.rail then a = a + 70 * (L.rail or 1) end if r.v < 330 then a = a + 300 end for i = 1, #chasms do local q = chasms[i].x0 - r.x if q > 0 and q < 620 and r.v < 470 then a = a + 620 end end      -- the run-up to a chasm always gives enough speed to clear it
    r.v = r.v + a * dt local d = r.v * dt r.x = r.x + d * c local want = -th
    if r.rail then
      local q = r.rail count("g", d / 32) combo.p = combo.p + d / 32 * 1.5 if rnd() < dt * 30 then puff(r.x - 6, r.y, 0, r.v * .5 + rnd(-40, 40), -rnd(20, 110), 1.6, 0xFFD36B) end
      if r.x >= q.x1 then r.rail, r.air, r.leapt, r.rot, r.flips, r.offRail = nil, true, false, 0, 0, true r.vx, r.vy = r.v * c, r.v * s coyote = .1 else r.y = railY(q, r.x) end
    else
      local gap = chasmAt(r.x)
      -- the snow falls away faster than the rider can fall: into the air
      if gap or (slope(r.x + 10) - slope(r.x - 10)) / 20 * r.v * r.v * c * c > GRAV * 1.12 then r.air, r.leapt, r.rot, r.flips, r.offRail = true, false, 0, 0, false r.vx, r.vy = r.v * c, r.v * s coyote = .1 if gap then r.y = gap.y end
      else r.y = hs(r.x) if coyote <= 0 then bank() end end
      -- long turns from edge to edge
      r.ph = r.ph + dt * (1 + r.v / 520)
    end
    r.A = r.A + wrap(want - r.A) * min(1, dt * 14)
  end
  coyote = coyote - dt
  if dead > 0 and r.bx then r.tum = (r.tum or 0) + (4 + r.vx / 60) * dt r.bvy = r.bvy + GRAV * dt r.bx, r.by, r.ba = r.bx + r.bvx * dt, r.by + r.bvy * dt, r.ba - 9 * dt local h = hs(r.bx) if r.by > h - 3 then r.by = h - 3 r.bvy = -r.bvy * .4 r.bvx = r.bvx * .8 end end
  if not r.air and buffer > 0 and dead == 0 then leap() end
end
function newPlace(m)
  local n = floor(m / PLACE_LEN) local f = m / PLACE_LEN - n local z = (S.place - 1 + n) % 5 + 1
  pa, pb = z, z % 5 + 1 pmix = f > .9 and ease((f - .9) * 10) or 0
  if n > lastPlace then lastPlace = n sign = 3.5 shown = z snd(392, 784, 400, 0, .2) end best("v", n + 1)
  local k = PLACES[z].key T[k] = T[k] or 0 return k
end
function pilot()                                         -- rides by itself behind the menu
  local r = R if r.air then local t, y, vy, x = 0, r.y, r.vy, r.x while t < 1.6 and y < hs(x) do t = t + .06 vy = vy + GRAV * .06 y = y + vy * .06 x = x + r.vx * .06 end hold = (r.spun and r.rot < 4.9 and r.rot > .4) or (not r.spun and t > 1.2 and r.leapt) holdT = 1
  else hold = false r.spun = false for i = 1, #rocks do local d = rocks[i].x - r.x if d > 0 and d < r.v * .5 then leap() return end end for i = 1, #chasms do local d = chasms[i].x0 - r.x if d > 0 and d < r.v * .05 then leap() return end end for i = 1, #rails do local d = rails[i].x0 - r.x if d > 0 and d < r.v * .5 and not r.rail then leap() return end end end
end
function finishRun()
  local m = floor(metres()) score = score + m + (T.c or 0) * 5 best("t", score) checkGoals()
  newBest = m > S.best S.best = max(S.best, m) S.runs = S.runs + 1 S.far = S.far + m S.stamps = S.stamps + (T.c or 0)
  over = { why = R.why, m = m, score = score, stamps = T.c or 0, place = shown, up = false, goals = {}, t = 0 }
  for i, g in ipairs(goals) do over.goals[i] = { s = g.s, done = S.done[i] == 1, f = min(1, goalNow(i) / g.n) } if TOTAL[g.k] and S.done[i] == 0 then S.prog[i] = min(g.n, S.prog[i] + (T[TOTAL[g.k]] or 0)) end end
  if #goals == 3 and S.done[1] + S.done[2] + S.done[3] == 3 then
    over.up, over.gift = true, 40 + S.level * 5 S.level = S.level + 1 S.stamps = S.stamps + over.gift S.prog, S.done = { 0, 0, 0 }, { 0, 0, 0 } readGoals()
    
  end
  keep() st = "over" T = {}
end
function play(dt)
  local r = R
  -- the close-up: time slows down, the camera swings round to the face, then everything goes back
  local slow = 1
  if cine.on then
    cine.t = cine.t + dt local c = cine.c if not r.air or r.fly or dead > 0 or r.x > c.x0 + c.w * .6 or cine.t > 3.3 or r.vy > 300 then cine.on = false end
  elseif S.cine == 1 and r.air and r.leapt and dead == 0 and not r.fly and r.vy < 60 then
    for i = 1, #chasms do local c = chasms[i] if not c.seen and r.x > c.x0 - 30 and r.x < c.x0 + c.w * .4 then c.seen = true cine.on, cine.t, cine.c, cine.gap = true, 0, c, c.w / 32 snd(420, 120, 700, .1, .22) end end
  end
  cine.w = cine.on and min(1, cine.w + dt * 2.8) or max(0, cine.w - dt * 2.8) slow = 1 + (SLOW - 1) * ease(cine.w)
  if auto then pilot() end
  local g = dt * slow
  if hold then holdT = holdT + g end buffer = buffer - g boost = max(0, boost - g) safe = max(0, safe - g) if not r.fly then flow = max(0, flow - g * .006) end
  for i = 1, 3 do power[i] = max(0, power[i] - g) end
  if g > 0 then local n = max(1, math.ceil(g * 90)) for _ = 1, n do step(g / n) end end
  for i = 1, #chasms do local c = chasms[i] if r.air and r.x > c.x0 and r.x < c.x1 then r.over = true end end
  grow(r.x) cloth(r, g) herd(g) shake = max(0, shake - dt) coinPop = max(0, coinPop - dt * 4) lines_ = max(0, lines_ - dt)
  -- how the body moves: knees are springs, turns lean into the slope
  local want = r.air and (r.grab > .3 and .95 or .3) or (r.rail and .45 or .35 + min(.35, r.v / 2400)) local f = (want - r.c) * 150 - r.cv * 17 r.cv = r.cv + f * min(.03, g) r.c = max(0, min(1.05, r.c + r.cv * g))
  r.grab = toward(r.grab, r.air and abs(r.w) > 2.4 and dead == 0 and 1 or 0, g * 9)
  local z0 = r.z if r.air or r.rail then r.z = toward(r.z, 0, g * 3) r.roll = toward(r.roll, 0, g * 5) r.turn = toward(r.turn, 0, g * 5) else r.z = toward(r.z, sin(r.ph) * 13, g * 4) r.roll = toward(r.roll, -cos(r.ph) * .3, g * 5) r.turn = toward(r.turn, cos(r.ph) * .2, g * 5) end
  if not r.air and not r.rail and g > 0 and dead == 0 then
    if rnd() < g * (18 + abs(r.roll) * 60) then puff(r.x - 16, r.y - 1, r.z, r.v * .55 + rnd(-40, 40), -rnd(20, 110), 1.6 + rnd() * 2.2) end
    local t = trail[#trail] if not t or r.x - t[1] > 22 then trail[#trail + 1] = { r.x, r.z } if #trail > 22 then table.remove(trail, 1) end end
  elseif trail[1] and (r.air or r.rail) then local t = trail[#trail] if t[2] and r.x - t[1] > 60 then trail[#trail + 1] = { r.x } if #trail > 22 then table.remove(trail, 1) end end end
  local i = 1 while i <= bn do local b = bits[i] b[1], b[2] = b[1] + b[4] * g, b[2] + b[5] * g b[5] = b[5] + 620 * g b[6] = b[6] - g * 1.9 if b[6] <= 0 then bits[i] = bits[bn] bits[bn] = nil bn = bn - 1 else i = i + 1 end end
  -- things on the way
  local cx, cy = r.x, r.y - 38
  if dead == 0 then
    local mag = power[1] > 0 and 210 or 0
    for j = #stamps, 1, -1 do local s = stamps[j] local dx, dy = s[1] - cx, s[2] - cy if dx < 260 and dx > -120 then local d = dx * dx + dy * dy if d < 2300 then table.remove(stamps, j) count("c") coinPop = 1 for _ = 1, 3 do puff(s[1], s[2], 0, r.vx * .6 + rnd(-80, 80), -rnd(20, 150), 2.2, 0xFFE38A) end best("m", 0) snd(1180 + (T.c % 6) * 90, 1500 + (T.c % 6) * 90, 55, 0, .14) elseif mag > 0 and d < mag * mag then local k = min(1, g * 9) s[1], s[2] = s[1] - dx * k, s[2] - dy * k end end end
    for j = 1, #rocks do local k = rocks[j] local d = k.x - r.x if not k.gone and d < 200 and d > -60 then
      if abs(d) < 17 * k.s and r.y > hs(k.x) - 22 * k.s and not r.rail then if power[3] > 0 or safe > 0 or auto then k.gone = true count("r") for _ = 1, 12 do puff(k.x, r.y - 10, 0, r.v + rnd(-60, 200), -rnd(60, 280), 3 + rnd() * 3, 0x7C8496) end snd(170, 60, 180, .9, .35) else k.gone = true crash("rock") break end
      elseif d < -16 and not k.past then k.past = true if r.air then count("h") end end end end
    for j = #kites, 1, -1 do local k = kites[j] if abs(k.x - cx) < 34 and abs(k.y - cy) < 46 then table.remove(kites, j) count("k") trick("Kite caught", 40) T.c = (T.c or 0) + 5 snd(700, 1500, 220, 0, .25) if not r.air then coyote = .05 end end end
    for j = #boxes, 1, -1 do local k = boxes[j] if abs(k.x - cx) < 34 and abs(k.y - cy) < 52 then table.remove(boxes, j) count("m") power[k.k] = 6 + S.gear[k.k + 1] * 3 say, sayT = GEAR[k.k + 1].name, 1.4 snd(500, 1000, 260, 0, .28) end end
    best("s", floor((r.air and r.vx or r.v) / 32 * 3.6))
    local m = metres() local k = newPlace(m) local d = m - (T.d or 0) if d > 0 then T.d = m T[k] = T[k] + d if day > .7 and day < .96 then count("n", d) end if weather ~= "clear" and wamt > .4 then count("q", d) end end
    if not auto then best("t", floor(score + m + (T.c or 0) * 5)) end
  else
    dead = dead + dt
    if auto then if dead > 1.2 then world(S.place) end
    elseif zen then if dead > 1.1 then local x = r.x + 60 for j = 1, #chasms do local c = chasms[j] if x > c.x0 - 400 and x < c.x1 + 60 then x = c.x1 + 60 end end grow(x) local n = newRider(x, hs(x)) n.v = 330 n.vx = 330 R = n dead = 0 safe = 2 end
    elseif dead > 1.7 then finishRun() end
  end
  sky(dt * (.25 + .75 * slow)) sign = max(0, sign - dt) sayT = max(0, sayT - dt)
end

-- 12. SOUND OF THE PLACE --------------------------------------------
local beat, note = 0, 0
function music(dt)
  beat = beat - dt if beat > 0 then return end
  beat = cine.w > .2 and .9 or .46 note = note + 1 local p = PLACES[pa] local n = p.tune[(note - 1) % 16 + 1] local f = p.root * 2 ^ (n / 12)
  if (note * 5 + note // 16) % 7 < 5 then snd(f * 2, f * 2, 420, 0, .07) end
  if note % 8 == 1 then snd(f / 2, f / 2, 1500, 0, .09) end
  if note % 4 == 0 and st == "run" then snd(420, 260, 1100, 1, weather == "blizzard" and .09 or .022 + min(.03, R.v / 26000)) end
end

-- 13. PUTTING THE PICTURE TOGETHER ----------------------------------
local fall = {} for i = 1, 46 do fall[i] = { rnd() * 800, rnd() * 480, .6 + rnd() * .8 } end
function weatherOver(dt)
  if weather == "clear" or weather == "fog" or wamt < .05 then return end
  local n = floor(46 * wamt) local w = cine.w
  local vx, vy = -R.v * .55, 130 if weather == "blizzard" then vx, vy = -900, 210 elseif weather ~= "snow" then vx, vy = -R.v * .7, 820 n = floor(n * .8) end
  local k = dt * (1 - .8 * w) local rain = weather == "rain" or weather == "storm"
  for i = 1, n do local f = fall[i] f[1] = (f[1] + vx * f[3] * k) % 800 f[2] = (f[2] + vy * f[3] * k) % 480
    if rain then line(f[1], f[2], f[1] - vx * .018, f[2] - 15 * f[3], 1.4, 0xDCE8F5, .5) elseif weather == "blizzard" then line(f[1], f[2], f[1] + 17 * f[3], f[2] - 4, 2.2 * f[3], 0xFFFFFF, .75) else circle(f[1], f[2], 2.3 * f[3] * (1 + w), 0xFFFFFF, .85) end end
end
function coinAt(x, y, k, i)                                    -- a coin that turns, with light on its edge
  local t = abs(cos(clock * 3.1 + i * .5)) local w, h = max(2.2, 9.5 * k * t), 9.5 * k
  if k < 1.6 then circle(x, y, 15 * k, 0xFFD65A, .2) end rrect(x - w - 1.6 * k, y - h, w * 2 + 1.6 * k, h * 2, w, 0xA8690F) rrect(x - w, y - h, w * 2, h * 2, w, 0xFFC933) if t > .35 then rrect(x - w * .64, y - h * .64, w * 1.28, h * 1.28, w * .64, 0xE79E1B) rect(x - w * .16, y - h * .36, w * .32, h * .72, 0xFFE9A0) end line(x - w * .5, y - h * .62, x + w * .1, y - h * .8, 1.4 * k, 0xFFF7D8)
end
function instances(a, b)                                       -- small things all over the slope. None of them is stored: the number of a place decides what grows there
  local id = pmix < .5 and pa or pb local g1, g2, sh = tc(id == 4 and 0x4C8B3F or 0x8C8F86), tc(id == 4 and 0x7DB54E or 0xB9B3A2), mixc(col.top, col.face, .6)
  for i = floor(a / 58), floor(b / 58) do local h = (i * 40503 + 977) % 65536 local x = i * 58 + h % 41 if not chasmAt(x) and not chasmAt(x + 30) and not chasmAt(x - 30) then
    local t = h // 64 % 8 local sx, sy, k = pj(x, hs(x), h % 70 - 18)
    if sx > -40 and sx < 840 and sy < 490 then
      if t < 2 then for j = -1, 1 do line(sx + j * 2 * k, sy + k, sx + j * 5 * k, sy - (7 + h % 5) * k, 1.6 * k, j == 0 and g2 or g1) end
      elseif t < 4 then local sl = slope(x) * 24 * k line(sx - 24 * k, sy - sl, sx + 24 * k, sy + sl, 2.6 * k, sh, .8)
      elseif t == 4 then circle(sx, sy - 2 * k, 4 * k, g1) circle(sx - k, sy - 3 * k, 2.4 * k, g2)
      elseif id ~= 4 or t == 7 then local q = sin(clock * 3 + h) if q > .4 then local w = 4 * k * q line(sx - w, sy, sx + w, sy, 1.2, 0xFFFFFF) line(sx, sy - w, sx, sy + w, 1.2, 0xFFFFFF) end end
    end end end
end
function scene(dt)
  glows = 0 local r = R edge(FT, ZF) edge(BT, ZB) backdrop() ground()
  local a, b = CX - 400 / ZOOM - 60, CX + 640 / ZOOM + 60 instances(a, b)
  for i = 1, #trees do local t = trees[i] if t.x > a and t.x < b then local x, y, k = pj(t.x, hs(t.x), t.z) if x > -60 and x < 860 and k < 6 then TREE[pmix < .5 and pa or pb](x, y + 2, k * t.s, t.k) end end end
  for i = 1, #chasms do local c = chasms[i] for s = 0, 2 do local q = c.x0 - 30 - s * 170 local x, y, k = pj(q, hs(q), 40) if x > -40 and x < 840 then line(x, y, x, y - 46 * k, 3 * k, tc(0x2F3440)) local on = (clock * 2.4 + s * .33) % 1 < .5 if on then glow(x, y - 50 * k, 0xFF4B3A, .8) end circle(x, y - 50 * k, 5 * k, on and 0xFF8A70 or tc(0x9C2C22)) end end end      -- red lights warn of a chasm
  for i = 1, #rails do drawRail(rails[i], pmix < .5 and pa or pb) end
  local px, py for i = 1, #trail do local t = trail[i] if t[2] then local x, y, k = pj(t[1], hs(t[1]), t[2]) if px and x > -30 then line(px, py, x, y, 4.5 * k * (.4 + i / #trail * .6), col.face) end px, py = x, y else px = nil end end
  for i = 1, #rocks do local t = rocks[i] if not t.gone and t.x > a and t.x < b then local x, y, k = pj(t.x, hs(t.x), 0) if x > -40 and x < 840 then ROCK[pmix < .5 and pa or pb](x, y + 2, k * t.s) end end end
  if close_ < 2 then for i = 1, #stamps do local s = stamps[i] if s[1] > a and s[1] < b then local x, y, k = pj(s[1], s[2] + sin(clock * 3 + s[1] * .02) * 2, 0) if x > -20 and x < 820 and y > -20 and y < 490 then coinAt(x, y, k, (s[1] // 34) | 0) end end end end
  for i = 1, #kites do local q = kites[i] local x, y, k = pj(q.x, q.y + sin(clock * 2 + q.p) * 5, 0) if x > -60 and x < 850 then local c = tc(q.c) tri(x - 13 * k, y, x, y - 18 * k, x + 13 * k, y, c) tri(x - 13 * k, y, x, y + 22 * k, x + 13 * k, y, mixc(c, 0xFFFFFF, .25)) local u, v = x, y + 22 * k for j = 1, 4 do local m, n = x - j * 7 * k, y + (22 + j * 5 + sin(clock * 6 + j) * 3) * k line(u, v, m, n, 1.8 * k, c) u, v = m, n end end end
  for i = 1, #boxes do local q = boxes[i] local x, y, k = pj(q.x, q.y + sin(clock * 2) * 4, 0) if x > -60 and x < 850 then local c = GEAR[q.k + 1].c circle(x, y - 24 * k, 17 * k, c) circle(x - 5 * k, y - 29 * k, 6 * k, 0xFFFFFF, .3) for s = -1, 1, 2 do line(x + s * 11 * k, y - 12 * k, x + s * 6 * k, y + 4 * k, 1.4 * k, PAPER) end rrect(x - 9 * k, y + 3 * k, 18 * k, 14 * k, 2 * k, 0xC89A62) rect(x - 1.5 * k, y + 3 * k, 3 * k, 14 * k, c) end end
  cliffs() local id = pmix < .5 and pa or pb for i = 1, #beasts do drawBeast(beasts[i], id) end drawBirds()
  -- a soft shadow, the rider, and flying snow
  if not (r.why == "fell" and dead > .9) then
    if not chasmAt(r.x) then local x, y, k = pj(r.x, hs(r.x), r.z) local h = max(0, hs(r.x) - r.y) local s = max(.2, 1 - h / 260) local sl = slope(r.x) line(x - 20 * k * s, y - 20 * k * s * sl, x + 20 * k * s, y + 20 * k * s * sl, 6 * k * s, 0x1B2550, .24 * s) end
    if (power[3] > 0 or boost > 0) and cine.w < .3 and dead == 0 then local x, y = pj(r.x, r.y - 20, 0) glow(x - 14, y, power[3] > 0 and 0x7FE3FF or 0xFFD27A, .5 + min(.4, boost * .3)) for i = 1, 5 do local h = (i * 37 + clock * 900) % 130 line(x - 40 - h, y - 34 + i * 13 + h * .1, x - 76 - h, y - 30 + i * 13 + h * .16, 2.4, 0xFFFFFF, .65 - h / 260) end end
    if power[2] > 0 or power[1] > 0 then local x, y, k = pj(r.x, r.y - 26, 0) ring(x, y - 12, 62 * k, 2.4 * k, power[1] > 0 and 0x7FB6EE or 0xC9AEEB, .7) end
    if close_ < 1 then drawRider(r) end
  end
  for i = 1, bn do local q = bits[i] local x, y, k = pj(q[1], q[2], q[3]) if x > -10 and x < 810 and y < 480 then circle(x, y, q[7] * k * (.4 + q[6] * .6), q[8] and q[8] or col.top, q[6]) end end
  if close_ >= 1 then                                         -- the close-up pictures stand in front of the world
    if st == "photo" then if close_ == 1 then drawShot(1, 290, 150, dt) else drawShot(2, 270, 106, dt, (photo.yaw + .95)) end
    else local t = cine.t - .3 if close_ == 1 then drawShot(1, 300 - t * 26, 128 - t * 8, dt) else t = shotT drawShot(2, 292 - t * 22, 134, dt, .15 + t * 1.15) end end
  end
  weatherOver(dt)
end
close_ = 0                                                    -- 0: the ride, 1: the whole body, 2: the face
function follow(dt)                                            -- where the camera wants to be
  local r, w = R, ease(cine.w)
  if cine.on and cine.w > .72 then if cine.t < 1.15 then close_ = 1 shotT = 0 else close_ = 2 shotT = shotT + dt end elseif cine.w > .72 then close_ = max(1, close_) shotT = shotT + dt else close_ = 0 shotA, shotB = nil, nil end
  local h = max(-40, hs(r.x) - r.y) local lookY = r.y - 34 + min(96, h * .32) if r.why == "fell" and dead > 0 then lookY = cam.y end
  cam.y = toward(cam.y, lookY, dt * (r.air and 9 or 16)) cam.ox = toward(cam.ox, st == "menu" and 400 or 250 - min(40, boost * 26), dt * 2.4)
  cam.yaw, cam.pitch = w * (close_ == 2 and .8 or .42), .24 - w * .16
  local z = close_ == 2 and 3.6 or .85 * (2.5 / .85) ^ w local jx, jy = 0, 0 if shake > 0 then jx, jy = sin(clock * 71) * shake * 16, cos(clock * 83) * shake * 14 end
  aim(r.x + 8 * w, cam.y + (r.y - 52 - cam.y) * w, z, cam.yaw, cam.pitch, cam.ox + (410 - cam.ox) * w + jx, 300 + (236 - 300) * w + jy)
end

-- 14. SCREENS -------------------------------------------------------
function stripe(x, y, w, h) local n = floor(w / 26) local s = w / n for i = 0, n - 1 do rect(x + i * s, y, s * .62, h, i % 2 == 0 and RED or AIR) end end
function sheet(t) rrect(24, 92, 752, 372, 18, PAPER) stripe(44, 92, 712, 6) text(t, 100, 26, 40, 0xFFFFFF) rrect(622, 24, 154, 46, 23, PAPER) coinAt(650, 47, 1.2, 0) text(S.stamps, 758, 34, 22, NAVY, "right") end
function tab(x, y, w, h, s, c, tcol, size) return button(x, y, w, h, s, c or NAVY, tcol or 0xFFFFFF, size or 20, 14) end
function pauseMark(x, y) rrect(x, y, 56, 56, 16, 0x14203A, .5) rect(x + 19, y + 17, 6, 22, 0xFFFFFF) rect(x + 31, y + 17, 6, 22, 0xFFFFFF) end
function still(a)                                             -- the ride stands still and dark behind a card. Painted once, then only brought back
  if held ~= st then held = st skyAt = 0 follow(0) scene(0) rect(0, 0, 800, 480, 0x0E1730, a) grab() skyAt = 0 else paste() end
end
function mark(x, y, c) line(x - 6, y, x - 1, y + 5, 3.5, c) line(x - 1, y + 5, x + 8, y - 6, 3.5, c) end
function goalRows(x, y, w, list)
  for i, g in ipairs(list) do local v = y + (i - 1) * 44 circle(x + 14, v + 14, 13, g.done and 0x2FA866 or 0xE3D8C4) if g.done then mark(x + 13, v + 14, 0xFFFFFF) end text(g.s, x + 38, v + 2, 20, g.done and GREY or NAVY) if not g.done then rrect(x + 38, v + 29, w - 38, 5, 2, 0xE3D8C4) if g.f > .01 then rrect(x + 38, v + 29, max(5, (w - 38) * g.f), 5, 2, RED) end end end
end
function goalList() local l = {} for i, g in ipairs(goals) do l[i] = { s = g.s, done = S.done[i] == 1, f = min(1, goalNow(i) / g.n) } end return l end
function hud(dt)
  local w = cine.w
  if w > .01 then local h = 46 * ease(w) rect(0, 0, 800, h, 0x070A14) rect(0, 480 - h, 800, h + 1, 0x070A14) if w > .5 then text(("%.1f m across"):format(cine.gap), 770, 480 - h + 10, 20, 0xFFFFFF, "right", (w - .5) * 2) end end
  if sayT > 0 and not zen then local a = min(1, sayT * 3) mid(say, 402, 95 + (1 - a) * 8, 33, 0x14203A, a * .45) mid(say, 400, 92 + (1 - a) * 8, 33, 0xFFFFFF, a) if combo.n > 1 then mid(floor(combo.p) .. " x " .. combo.n, 400, 124, 22, 0xFFE3A3, a) end end
  if sign > 0 and w < .1 then local a = min(1, sign, (3.5 - sign) * 2) local p = PLACES[shown] text(p.name, 40, 372, 48, 0xFFFFFF, "left", a) text(p.sub, 42, 428, 20, 0xFFFFFF, "left", a) end
  if toast[1] then local t = toast[1] t.t = t.t - dt local e = ease(min(1, t.t * 3, (2.6 - t.t) * 4)) local n = textw(t.s, 20) + 70 rrect(400 - n / 2, -46 + e * 60, n, 42, 21, PAPER) circle(400 - n / 2 + 22, -25 + e * 60, 12, 0x2FA866) mark(400 - n / 2 + 21, -25 + e * 60, 0xFFFFFF) text(t.s, 400 - n / 2 + 46, -36 + e * 60, 20, NAVY) if t.t <= 0 then table.remove(toast, 1) end end
  if w > .4 then return end
  pauseMark(730, 14)
  if zen then return end
  text(floor(metres()) .. " m", 712, 12, 33, 0xFFFFFF, "right") text(T.c or 0, 712, 50, 28, coinPop > .4 and 0xFFE38A or 0xFFFFFF, "right") coinAt(712 - textw(T.c or 0, 28) - 20, 66, 1.05 + coinPop * .35, 0) 
  if S.gear[1] > 0 then rrect(100, 32, 130, 12, 6, 0x14203A, .5) if R.fly or flow > .04 then rrect(100, 32, max(12, 130 * min(1, R.fly and wing / (1 + S.gear[1] * 2) or flow)), 12, 6, flow >= 1 and (clock % .5 < .25 and 0xFFFFFF or 0xFFC94D) or 0xFFC94D) end text(R.fly and "Gliding" or flow >= 1 and "Tap in the air to glide" or "Flow", 100, 48, 15, 0xFFFFFF) end
  local n = 0 for i = 1, 3 do if power[i] > 0 then local x = 122 + n * 54 n = n + 1 circle(x, 98, 20, GEAR[i + 1].c) ring(x, 98, 24, 3, 0xFFFFFF, .9) mid(floor(power[i]) + 1, x, 98, 20, 0xFFFFFF) end end
end
photo = { yaw = .5, pitch = .1, zoom = 1, hide = false, w = 1 }
local pick, spin = 1, 0
local SCREENS = {}
function SCREENS.menu(dt)
  play(dt) follow(dt) scene(dt)
  if cine.w > .05 then local h = 30 * ease(cine.w) rect(0, 0, 800, h, 0x070A14) end
  text("Postcard Slopes", 402, 40, 60, 0x14203A, "center", .35) text("Postcard Slopes", 400, 37, 60, 0xFFFFFF, "center") stripe(300, 112, 200, 5)
  local go
  if tab(24, 398, 252, 62, "Play", RED, 0xFFFFFF, 33) then begin(false) return end
  if tab(288, 398, 114, 62, "Rider", PAPER, NAVY) then go = "riders" pick = 1 end if tab(412, 398, 114, 62, "Goals", PAPER, NAVY) then go = "goals" end if tab(536, 398, 114, 62, "Depot", PAPER, NAVY) then go = "depot" end if tab(660, 398, 116, 62, "Places", PAPER, NAVY) then go = "places" end
  if tab(676, 18, 100, 50, "Options", 0x14203A, 0xFFFFFF, 17) then go = "options" end
  if S.best > 0 then text("Best " .. S.best .. " m", 776, 76, 17, 0xFFFFFF, "right") end
  if go then st = go snd(700, 900, 60, 0, .2) elseif P.rel and P.y > 90 and P.y < 385 and P.sy > 90 and P.sy < 385 then begin(false) end
end
function SCREENS.run(dt) play(dt) if st ~= "run" then return end follow(dt) scene(dt) hud(dt) music(dt) end
function SCREENS.pause()
  still(.55) rrect(180, 70, 440, 360, 18, PAPER) stripe(200, 70, 400, 6) mid(zen and "Zen ride" or "Paused", 400, 108, 33, NAVY)
  if zen then mid("No score, no goals, no end.", 400, 176, 20, GREY) mid("Just the mountain.", 400, 206, 20, GREY) elseif #goals > 0 then goalRows(214, 140, 372, goalList()) else mid("Every goal is done!", 400, 190, 20, GREY) end
  if tab(214, 288, 372, 58, "Keep riding", RED) then st = "run" end if tab(214, 356, 180, 54, "Photo mode", AIR) then st = "photo" photo.yaw, photo.pitch, photo.zoom, photo.hide = 0, .24, 1, false end
  if tab(406, 356, 180, 54, "End ride", 0xE3D8C4, NAVY) then if zen then st = "menu" auto = true zen = false world(S.place) else finishRun() end end
end
function SCREENS.photo(dt)
  local r = R local z = photo.zoom close_ = z - 1 cam.yaw, cam.pitch = z == 1 and photo.yaw * .5 or photo.yaw, photo.pitch aim(r.x + 4, r.y - 40, z == 1 and .85 or z == 2 and 2.5 or 3.6, cam.yaw, photo.pitch, 400, 262) if photo.seen ~= day + photo.w then photo.seen = day + photo.w light() skyAt = 0 end scene(dt)
  if photo.hide then if P.rel then photo.hide = false end return end
  mid("Drag to look around", 400, 34, 20, 0xFFFFFF)
  if tab(24, 408, 132, 54, ({ "Closer", "Face", "Far" })[photo.zoom], PAPER, NAVY) then photo.zoom = photo.zoom % 3 + 1 shotA, shotB = nil, nil end
  if tab(168, 408, 124, 54, "Time", PAPER, NAVY) then day = (floor(day * 8) + 1) % 8 / 8 + .02 end
  if tab(300, 408, 150, 54, "Weather", PAPER, NAVY) then local l = { "clear", "snow", "blizzard", "fog", "rain", "storm" } photo.w = photo.w % 6 + 1 weather, wamt, wleft = l[photo.w], 1, 25 bow = photo.w == 1 and 9 or 0 end
  if tab(458, 408, 172, 54, "Hide buttons", PAPER, NAVY) then photo.hide = true end if tab(638, 408, 138, 54, "Done", RED) then st = "pause" close_ = 0 end
end
function SCREENS.over(dt)
  over.t = over.t + dt still(.5) local e = ease(over.t * 2.2) local y = 34 + (1 - e) * 60 local p = PLACES[over.place]
  rrect(60, y, 680, 412, 18, PAPER) stripe(80, y, 640, 6) text("Game over", 96, y + 24, 40, RED) text((({ rock = "You hit an obstacle in ", fell = "You fell into a chasm in ", slip = "You landed badly in ", head = "You landed on your head in ", animal = "The animals knocked you over in " })[over.why] or "Greetings from ") .. p.name:gsub("^The", "the"), 96, y + 76, 20, NAVY) rect(96, y + 120, 608, 2, 0xE3D8C4)
  local q = floor(over.m * ease(over.t * .9)) ring(628, y + 62, 48, 3, RED, .8) ring(628, y + 62, 41, 1.5, RED, .8) mid(q, 628, y + 54, 28, RED) mid("metres", 628, y + 77, 15, RED)
  text(newBest and "New best ride!" or "Best " .. S.best .. " m", 96, y + 130, 20, newBest and RED or GREY) text("Score " .. over.score, 330, y + 130, 20, NAVY) coinAt(546, y + 142, 1, 0) text("+" .. over.stamps, 562, y + 130, 20, NAVY)
  if #over.goals > 0 then goalRows(96, y + 172, 608, over.goals) end
  if over.up then rrect(96, y + 304, 608, 32, 10, 0x2FA866) mid("Level " .. S.level .. "!  +" .. over.gift .. " coins" .. (over.new and "  " .. over.new .. " wants to ride" or ""), 400, y + 321, 20, 0xFFFFFF) end
  if over.t > .35 then if tab(96, y + 344, 390, 56, "Ride again", RED, 0xFFFFFF, 22) then begin(false) return end if tab(498, y + 344, 206, 56, "Menu", 0xE3D8C4, NAVY) then st = "menu" auto = true world(S.place) end end
end
function back1() cls(0x27405F) end
function SCREENS.riders(dt)
  back1() sheet("Rider") spin = spin + dt local L = RIDERS[1]
  rrect(44, 116, 330, 328, 14, 0x9FC3D6) local k = col.k col.k = 0 local f = spin % 9 if f < 5.5 then drawShot(2, 74, 142, dt, 1 + sin(spin * 1.1)) else drawShot(1, 88, 170, dt) end col.k = k
  rect(24, 124, 20, 316, PAPER) rect(0, 100, 24, 360, 0x27405F)
  text(L.name, 400, 124, 40, NAVY) text(L.from, 400, 172, 20, GREY) text(L.say, 400, 200, 20, NAVY)
  local s = { { "Speed", .62 }, { "Jump", .8 }, { "Spin", .7 } } for i = 1, 3 do local y = 244 + (i - 1) * 40 text(s[i][1], 400, y, 17, GREY) rrect(490, y + 6, 250, 10, 5, 0xE3D8C4) rrect(490, y + 6, 250 * s[i][2], 10, 5, RED) end
  rect(400, 376, 340, 2, 0xE3D8C4) text("More riders will join later.", 400, 392, 20, GREY)
end
function SCREENS.goals()
  back1() sheet("Goals") if S.level > #LEVELS then mid("All 180 goals done. What a ride!", 400, 270, 28, NAVY) return end
  text("Level " .. S.level, 60, 120, 40, NAVY) text("of " .. #LEVELS, 60 + textw("Level " .. S.level, 40) + 12, 138, 20, GREY) goalRows(60, 188, 680, goalList())
  local nx for _, l in ipairs(RIDERS) do if l.lvl > S.level and not nx then nx = l end end rect(60, 330, 680, 2, 0xE3D8C4)
  text("Finish all three to reach the next level.", 60, 346, 20, NAVY) if nx then text("Next rider: " .. nx.name .. " at level " .. nx.lvl, 60, 374, 20, GREY) end
  text((S.level - 1) * 3 + S.done[1] + S.done[2] + S.done[3] .. " of 180 goals", 60, 404, 20, GREY) rrect(60, 436, 680, 8, 4, 0xE3D8C4) rrect(60, 436, max(8, 680 * ((S.level - 1) * 3 + S.done[1] + S.done[2] + S.done[3]) / 180), 8, 4, RED)
end
function SCREENS.depot()
  back1() sheet("Depot")
  for i, g in ipairs(GEAR) do local y = 112 + (i - 1) * 68 local n = S.gear[i] circle(72, y + 28, 20, g.c) for j = 1, 3 do circle(54 + j * 9, y + 28, 3, j <= n and 0xFFFFFF or mixc(g.c, 0, .3)) end text(g.name, 108, y + 4, 22, NAVY) text(n < 3 and g.say[n + 1] or "Fully upgraded", 108, y + 31, 17, GREY) if i > 1 then rect(108, y - 5, 640, 1, 0xE3D8C4) end
    if n < 3 then local ok = S.stamps >= g.price[n + 1] if tab(606, y + 4, 144, 50, g.price[n + 1] .. " coins", ok and RED or 0xE3D8C4, ok and 0xFFFFFF or GREY, 17) and ok then S.stamps = S.stamps - g.price[n + 1] S.gear[i] = n + 1 keep() snd(500, 1200, 220, 0, .25) end else mark(676, y + 28, 0x2FA866) end end
end
function SCREENS.places()
  back1() sheet("Places") for i, p in ipairs(PLACES) do local x, on = 44 + (i - 1) * 144, S.place == i rrect(x, 122, 136, 224, 10, on and RED or 0xE3D8C4) grad(x + 6, 128, 124, 140, 0x6FAFDB, 0xF6E3C6) circle(x + 98, 156, 13, 0xFFF4CC) local a, b, c = col.mid, col.k, col.haze col.k = 0 col.haze = 0xE8EEF2 memo, hazy = {}, {}
    local s = i == 3 and { 1, 44, .5 } or i == 5 and { 1, 62, .5 } or i == 2 and { 1, 66, .5 } or i == 4 and { 1, 68, .56 } or { 1, 66, .46 } if i == 2 then tri(x + 8, 250, x + 76, 150, x + 128, 250, 0x9DBAD3) tri(x + 58, 176, x + 76, 150, x + 91, 176, 0xFFFFFF) end SIGHTS[i][s[1]][2](x + s[2], 246, s[3], mixc(p.mid, p.far, .4), p.far) rect(x + 6, 246, 124, 22, p.top) col.mid, col.k, col.haze = a, b, c memo, hazy = {}, {}
    mid(p.name, x + 68, 292, 20, on and 0xFFFFFF or NAVY) mid(on and "Start here" or "Tap to pick", x + 68, 322, 15, on and 0xFFFFFF or GREY) if P.rel and P.x > x and P.x < x + 136 and P.y > 122 and P.y < 346 and P.sy > 122 then S.place = i keep() world(i) st = "places" snd(500 + i * 80, 900, 90, 0, .2) end end
  text("Rides begin here. Every " .. PLACE_LEN .. " m you roll into the next place.", 50, 366, 20, NAVY) text("Weather and light change on the way.", 50, 396, 20, GREY)
end
function SCREENS.options()
  back1() sheet("Options")
  for i, o in ipairs { { "Close-ups above chasms", "Slow motion, seen from the front", "cine" }, { "Sound", "Music, wind and board", "sound" }, { "Zen ride", "No coins, no goals, no game over" } } do local y = 108 + (i - 1) * 58 text(o[1], 60, y, 22, NAVY) text(o[2], 60, y + 27, 17, GREY)
    if o[3] then local on = S[o[3]] == 1 if tab(620, y + 1, 120, 48, on and "On" or "Off", on and 0x2FA866 or 0xE3D8C4, on and 0xFFFFFF or NAVY) then S[o[3]] = on and 0 or 1 keep() end elseif tab(620, y + 1, 120, 48, "Start", AIR) then begin(true) return end end
  rect(60, 286, 680, 2, 0xE3D8C4)
  for i, s in ipairs { "Tap to jump. Hold in the air to turn a backflip, let go to land on the board.", "Land clean for a boost. Land crooked, or hit something, and it is game over.", "Red lights mean a chasm: jump at the edge.", "Animals slow you down and shake out coins. Two bumps in a row knock you over.", "With a wingsuit and full Flow, tap in the air to glide." } do text(s, 60, 268 + i * 31, 17, i == 2 and RED or GREY) end
end

-- 15. THE FINGER ----------------------------------------------------
function Down(x, y)
  if st == "run" and not auto then
    if x > 720 and y < 80 then return end hold, holdT = true, 0 local r = R if dead > 0 then return end
    if r.air and coyote > 0 and not r.leapt then leap() elseif r.air and flow >= 1 and S.gear[1] > 0 and not r.fly and cine.w < .1 then r.fly = true wing = 1 + S.gear[1] * 2 flow = 0 snd(300, 900, 400, .3, .3) for _ = 1, 8 do puff(r.x, r.y - 20, rnd(-20, 20), r.vx * .6, rnd(-90, 90), 3) end elseif r.air then buffer = .11 else buffer = .11 end
  elseif st == "photo" then photo.px, photo.py = x, y end
end
function Move(x, y) if st == "photo" and photo.px and P.sy < 400 then photo.yaw = max(-.9, min(.9, photo.yaw + (x - photo.px) * .005)) photo.pitch = max(-.1, min(.6, photo.pitch + (y - photo.py) * .003)) photo.px, photo.py = x, y end end
function Up(x, y) hold = false if R.spun then R.spun = false end if st == "run" and not auto and x > 720 and y < 90 and P.sx > 720 and P.sy < 90 then st = "pause" P.rel = false end end
function Back()                                                -- one step back. From the menu it leaves
  if st == "menu" then return false elseif st == "run" then st = "pause" hold = false elseif st == "photo" then st = "pause" close_ = 0 else if st == "pause" and not zen then finishRun() end st = "menu" auto, zen = true, false P.rel = false world(S.place) end return true
end

-- 16. START AND EVERY PICTURE ---------------------------------------
function Start() IM = {} for _, n in ipairs { "ride", "spin", "fall", "body", "face", "glow" } do IM[n] = image(n .. ".png") end recall() S.rider = 1 readGoals() ridges() day = .52 light() world(S.place) auto = true day = .5 end
local tick = 0
function Frame(dt) clock = clock + dt tick = tick + dt if st ~= held then held = nil end if tick > .3 then tick = 0 if st == "run" then checkGoals() end end SCREENS[st](dt) end
