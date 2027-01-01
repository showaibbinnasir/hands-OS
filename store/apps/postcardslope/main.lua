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
local SLOW      = .2        -- how slow time gets above a chasm. 1 is normal
local CLOSE     = 1.95      -- how far the camera goes in during slow motion. The normal view is .85
local BIG       = 1.35      -- seconds in the air that count as a big jump, which gives a boost on landing
local FASTER    = .36      -- how much faster the ride gets in the end. .36 is a third more speed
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
  { name = "Chittagong", sub = "Port city of hills, rails and rivers", key = "H", top = 0xA6CC66, face = 0x6FA552, deep = 0x3F7A4C, far = 0x86B59E, mid = 0x4C8F6D, sky = 0xF6DDA4, wet = "rain", root = 233, tune = { 0, 2, 4, 7, 9, 7, 4, 2, 0, 4, 7, 12, 9, 7, 4, 7 } },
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
local S = { level = 1, stamps = 0, best = 0, rider = 1, place = 1, cine = 1, sound = 1, runs = 0, far = 0, gfx = 1, fps = 1, gear = { 0, 0, 0, 0, 0 }, prog = { 0, 0, 0 }, done = { 0, 0, 0 } }
local function keep()
  local t = { 1, S.level, S.stamps, S.best, S.rider, S.place, S.cine, S.sound, S.runs, S.far }
  for i = 1, 5 do t[#t + 1] = S.gear[i] end
  for i = 1, 3 do t[#t + 1] = floor(S.prog[i]) t[#t + 1] = S.done[i] end
  t[#t + 1] = S.gfx t[#t + 1] = S.fps save(table.concat(t, ","))
end
local function recall()
  local t = {}
  for n in (load() or ""):gmatch("%-?%d+") do t[#t + 1] = math.tointeger(tonumber(n)) or 0 end
  if #t < 21 then return end
  S.level, S.stamps, S.best, S.rider, S.place = max(1, min(61, t[2])), t[3], t[4], max(1, min(6, t[5])), max(1, min(5, t[6]))
  S.cine, S.sound, S.runs, S.far = t[7], t[8], t[9], t[10]
  for i = 1, 5 do S.gear[i] = max(0, min(3, t[10 + i])) end
  for i = 1, 3 do S.prog[i], S.done[i] = t[14 + i * 2], t[15 + i * 2] end
  S.gfx, S.fps = t[22] or 1, t[23] or 1
end
local function snd(a, b, ms, n, v) if S.sound == 1 then tone(a, b, ms, n, (v or .3) * (voiceT >= 0 and .9 - .12 * voiceL or 1)) end end      -- everything else steps back just a little while someone shouts
function snd_(...) if S.sound == 1 then tone(...) end end
voiceT, voiceL = -1, 0

FPS, FPN, FPT, detail, low_ = 0, 0, 0, 2, 0          -- pictures a second, and how rich the picture may be: 2 everything, 1 less, 0 the least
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
ricks, nextRick, wreck, chasers = {}, 0, {}, {}                -- rickshaws, the pieces of a broken one, and the pullers who run after you
planes, planeCd, farPlane, stage = {}, 5, nil, 0              -- aircraft that cross the way, and one far up in the sky
beasts, birds, nextBeast, nextBird = {}, {}, 0, 0             -- animals that run on the slope, and birds that fly up
local last, treeAt, tail, nextBox, nextKite = "", 0, 0, 0, 0
local function put(s) gi = gi + 1 gy = gy + s * 16 H[gi] = gy end
-- How fast the ride is at m metres: quick to rise at first, then slower. The mountain is stretched by the same number, so there is always time to react
function paceAt(m) if auto_ or zen_ then return 1 end return 1 + FASTER * (1 - math.exp(-max(0, m) / 1900)) end
STAGE = { 450, 1100, 2000, 3200, 4800, 7000 }                -- metres where a new stage begins, each with something new on the slope
pace, SP, balls = 1, 1, {}
local function seg(len, to)
  len = len * SP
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
    seg(360, .25) for _ = 1, rnd(1, 1 + floor(hard * 2.4)) do seg(620, .24 + rnd() * .05) local x = gi * 16 seg(380, gs) rocks[#rocks + 1] = { x = x, s = .9 + rnd() * .35 } if hard > .2 and rnd() < hard then rocks[#rocks + 1] = { x = x + 46, s = .8 + rnd() * .3 } end if rnd() < .7 then stampRow(x - 150, 9, 40, 118) end end
  end,
  chasm = function(hard)
    seg(360, .27) seg(980, .27) seg(260, -.24)      -- a long, even run-up, so nobody flies into it by accident
    local x0, w, y0 = gi * 16, floor((390 + hard * 150 + rnd(0, 40)) * SP / 16) * 16, gy
    local n, drop = w // 16, 95 + rnd(0, 30)
    for i = 1, n do gi = gi + 1 gy = y0 + drop * i / n H[gi] = gy end
    local c = { x0 = x0, x1 = x0 + w, y = y0, w = w, l = {}, r = {} } chasms[#chasms + 1] = c
    for _, q in ipairs { c.l, c.r } do local o = 16 for k = 1, 8 do q[k] = { o, 40 + rnd(0, 46) } o = max(-22, min(30, o + rnd(-30, 22))) end end      -- the broken edge of the ice
    gs = .38 seg(560, .42) for j = 0, 9 do local t = j / 9 stamps[#stamps + 1] = { x0 + w * t, y0 + drop * t - 120 - 120 * sin(pi * t) } end seg(260, .24)
  end,
  balls = function(hard)                                       -- something heavy rolls down in front of you
    seg(500, .27) for _ = 1, hard > .55 and rnd(1, 2) or 1 do seg(760, .27) balls[#balls + 1] = { x = gi * 16 - 200, v = 0, a = 0, s = .9 + rnd() * .3 } stampRow(gi * 16 - 190, 6, 60, 60) end seg(420, .25)
  end,
  ramp = function(hard)                                        -- a stunt ramp, with a long, empty slope to land on
    for _ = 1, hard > .3 and rnd() < .4 and 2 or 1 do seg(420, .25) seg(160, .25) local x, l = gi * 16, rnd(13, 16) * 16
      local y = gy rails[#rails + 1] = { x0 = x, x1 = x + l, y0 = y, y1 = y - .165 * l, sag = .096 * l, kind = "ramp" }
      stampRow(x - 190, 5, 26, 0) seg(l + 120, .25) seg(420, .42) seg(1150, .42)
      local v, u = 455 * SP, 690 for j = 0, 9 do local t = .12 + j * .15 stamps[#stamps + 1] = { x + l + v * .87 * t, y - .165 * l - 30 - u * t + 490 * t * t } end
      seg(240, .25) end
  end,
  wire = function() seg(200, .27) seg(120, .27) local x, l = gi * 16, rnd(800, 1900) seg(l + 200, .27) rail(x, x + l, 104, "wire") end,
  roof = function() seg(200, .2) seg(100, .2) local x, l = gi * 16, rnd(420, 640) seg(l + 220, .2) rail(x, x + l, 98, "roof") if rnd() < .5 then local a = gi * 16 l = rnd(400, 560) seg(l + 240, .2) rail(a, a + l, 98, "roof") end end,
}
local ORDER = { "roll", "roll", "steep", "rocks", "rocks", "chasm", "chasm", "wire", "wire", "roof", "ramp", "ramp", "ramp" }
local function feature()
  local x0, m, f = gi * 16, gi / 2
  repeat f = ORDER[rnd(#ORDER)] until f ~= last or f == "roll"
  if m < 60 then f = "roll" elseif m < 170 and not ramped then f, ramped = "ramp", true elseif m < 170 and (f == "chasm" or f == "rocks") then f = "wire" end
  if (f == "wire" or f == "roll" or f == "steep") and rnd() < min(.42, m / 6500) then f = rnd() < .5 and "rocks" or m > STAGE[1] and "balls" or f end      -- further down, quiet stretches turn into hard ones
  SP = paceAt(m) last = f FEATURE[f](min(1, m / 3600))
  local x1 = gi * 16
  if x1 > nextBox and f ~= "chasm" then nextBox = x1 + rnd(5200, 9000) boxes[#boxes + 1] = { x = x1 - 60, y = hs(x1 - 60) - 74, k = rnd(1, 3) } end
  if x1 > nextKite then nextKite = x1 + rnd(4200, 8200) kites[#kites + 1] = { x = x1 - 20, y = hs(x1 - 20) - 58, p = rnd() * 6, c = ({ RED, 0xE8A33D, 0x2F73B8 })[rnd(3)] } end
  if x1 > nextBeast and m > 100 and f ~= "chasm" and f ~= "ramp" then nextBeast = x1 + rnd(2600, 5200) * (m > STAGE[2] and .8 or 1) local n = rnd(1, m > STAGE[3] and 4 or 3) for j = 1, n do beasts[#beasts + 1] = { x = x1 - 40 - j * rnd(46, 70), v = 0, top = rnd(250, 330), ph = rnd() * 6, s = .85 + rnd() * .3, h = 0, z = rnd(-10, 14) } end end
  if x1 > nextRick and f ~= "ramp" and f ~= "chasm" and f ~= "rocks" and (S.place - 1 + floor((x1 - 200) / 32 / PLACE_LEN)) % 5 + 1 == 4 then nextRick = x1 + rnd(2300, 4300) for j = 1, m > STAGE[1] and rnd() < .4 and 2 or 1 do ricks[#ricks + 1] = { x = x1 - 150 - (j - 1) * 420, v = 0, ph = rnd() * 6 } end end
  if x1 > nextBird then nextBird = x1 + rnd(1800, 4200) local n = rnd(3, 6) for j = 1, n do birds[#birds + 1] = { x = x1 - 30 - j * rnd(14, 30), z = rnd(0, 46), p = rnd() * 6 } end end
  while treeAt < x1 - 40 do
    treeAt = max(treeAt, x0) + rnd(70, 250) local ok = not chasmAt(treeAt) and not chasmAt(treeAt + 70) and not chasmAt(treeAt - 70)
    for i = 1, #rails do local r = rails[i] if r.kind ~= "wire" and treeAt > r.x0 - 50 and treeAt < r.x1 + 50 then ok = false end end
    if ok then trees[#trees + 1] = { x = treeAt, z = rnd(38, 58), s = .8 + rnd() * .6, k = rnd(1, 4) } end
  end
end
function rampLift(x) for i = 1, #rails do local q = rails[i] if q.kind == "ramp" and x > q.x0 and x < q.x1 then local t = (x - q.x0) / (q.x1 - q.x0) return max(0, hs(x) - (q.y0 + (q.y1 - q.y0) * t + q.sag * 4 * t * (1 - t))) end end return 0 end
local function trim(l, x) while l[1] and (l[1].x1 or l[1].x or l[1][1]) < x do table.remove(l, 1) end end
local function grow(x)
  while gi * 16 < x + 1900 do feature() end
  local cut = x - 1100
  if cut > tail * 16 + 400 then
    local to = (cut // 16) | 0 for i = tail, to - 1 do H[i] = nil end tail = to
    trim(chasms, cut) trim(rocks, cut) trim(rails, cut) trim(stamps, cut) trim(kites, cut) trim(boxes, cut) trim(trees, cut) trim(beasts, cut) trim(ricks, cut) trim(balls, cut) trim(birds, cut)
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
  -- The sun: how strong, what color, and where a shadow goes for every unit of height. Low sun, long shadows
  local d = min(1, day / .64) local up = sin(d * pi) sunX = 400 + d * 250 local dim = weather == "clear" and 1 or 1 - wamt * .9
  sunK = day < .64 and min(1, day * 22 + .25, (.64 - day) * 11) * dim or 0 sunC = mixc(0xFFF1CC, 0xFF9450, max(0, abs(d - .5) * 2.6 - .35)) low = (1 - up) * sunK
  if sunK > .05 then shK, shX, shZ = sunK * (.17 + low * .1), -(.6 + d * .6) * min(3.2, .8 / (up + .12)), -min(.8, .25 / (up + .1)) else shK, shX, shZ = (day > .74 and day < .96 and .1 or 0) * dim, -1, -.5 end
  -- Fog the way light does it: thick low down, thin high up, and brighter where you look towards the sun
  wet = max(0, min(1, (wet or 0) + ((weather == "rain" or weather == "storm") and wamt > .3 and .03 or -.02)))
  fogK = min(1, .34 + low * .3 + fog * .6 + wet * .1) local base = mixc(haze, 0xFFFFFF, .2 * (1 - k)) local sky_ = mixc(s2, col.top, .3)
  half = 1 - (half or 0) for i = topC[50] and half * 26 or 0, topC[50] and 24 + half * 26 or 50, 2 do local a = (i * 16 - sunX) / 400 local g = .36 / (1 + .36 - 1.2 / sqrt(1 + a * a)) ^ 1.5 * .21      -- forward scattering, as in real mist
    fogC[i] = mixc(base, sunC, min(.72, g * sunK * (.25 + low * .75))) midC[i] = mixc(col.mid, fogC[i], min(.9, .14 + fogK * .2 + g * low * .3)) lowC[i] = mixc(col.mid, fogC[i], min(.96, .34 + fogK * .62))
    farC[i] = mixc(col.far, fogC[i], g * low * .5) lowF[i] = mixc(col.far, fogC[i], min(.95, .45 + fogK * .55))
    topC[i] = mixc(mixc(col.top, sunC, min(.5, g * sunK * (.12 + low * .55))), sky_, wet * .38) litC[i] = mixc(topC[i], mixc(0xFFFFFF, sunC, low), .35 + low * .3)   if i > 1 then if topC[i - 2] and (topC[i] ~ topC[i - 2]) & 0xF8F8F8 == 0 then topC[i] = topC[i - 2] end if litC[i - 2] and (litC[i] ~ litC[i - 2]) & 0xF8F8F8 == 0 then litC[i] = litC[i - 2] end end local e = i + 1 fogC[e], farC[e], lowF[e], midC[e], lowC[e], topC[e], litC[e] = fogC[i], farC[i], lowF[i], midC[i], lowC[i], topC[i], litC[i] end
end
farC, lowF, fogC, midC, lowC, topC, litC, sunK, sunC, low, shK, shX, shZ, fogK, wet, sunX = {}, {}, {}, {}, {}, {}, {}, 0, 0xFFFFFF, 0, 0, 0, 0, .3, 0, 400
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
  wake = wake - dt if wake <= 0 then wake = flash > 0 and .1 or .15 light() end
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
function mistTo(top, low_y, a, b)                              -- like fillTo, but it sinks into the fog further down
  for i = 0, 49 do local y, e, l = top[i], top[i + 1], min(480, max(low_y[i], low_y[i + 1]) + 2) if y < l or e < l then
    local x, d = i * 16, e - y if d < 4 and d > -4 then grad(x, y + d * .5, 16, l - y - d * .5, a[i], b[i]) elseif d < 9 and d > -9 then grad(x, y + d * .25, 8, l - y - d * .25, a[i], b[i]) grad(x + 8, y + d * .75, 8, l - y - d * .75, a[i], b[i]) else for j = 0, 3 do local q = y + d * (j * .25 + .125) if q < l then grad(x + j * 4, q, 4, l - q, a[i], b[i]) end end end
    if detail > 0 or abs(d) > 5 then line(x, y + 2, x + 16, e + 2, max(4.5, abs(d) * .28), a[i]) end end end
end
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
        if d < 4 and d > -4 then rect(x, a + d * .5, 16, l - a - d * .5, c) elseif d < 9 and d > -9 then local m = a + d * .5 local u, v = max(a, m), max(m, b) rect(x, u, 8, l - u, c) rect(x + 8, v, 8, l - v, c)
        else for j = 0, 3 do local y = a + d * (j * .25 + .125) rect(x + j * 4, y, 4, l - y, c) end end
        d = abs(d) if detail > 0 or d > 5 then line(x, a + 2, x + 16, b + 2, max(4.5, d * .28), c) end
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
local BOW = { 0xE4574C, 0xF2A03D, 0xF6DD55, 0x67B96A, 0x4B86D0 }
local SIGHTS = {
  { -- Scotland
    { 260, function(x, y, s, c, d) tri(x - 120 * s, y + 20, x - 40 * s, y - 62 * s, x + 130 * s, y + 20, d) box(x - 10 * s, y - 40 * s, 86 * s, 26 * s, c) box(x - 44 * s, y - 40 * s, 20 * s, 46 * s, c) box(x + 26 * s, y - 40 * s, 24 * s, 38 * s, c) box(x + 4 * s, y - 40 * s, 14 * s, 54 * s, c)
        for i = -5, 3 do box(x + i * 9 * s, y - 65 * s, 4 * s, 5 * s, c) end line(x + 4 * s, y - 92 * s, x + 4 * s, y - 112 * s, 2, c) rect(x + 5 * s, y - 112 * s, 13 * s, 7 * s, tf(0x2E62A8)) line(x + 5 * s, y - 112 * s, x + 18 * s, y - 105 * s, 1.5, 0xE8ECF5) lamps(x - 10 * s, y - 40 * s, 80 * s, 24 * s, 13, 11) end },
    { 760, function(x, y, s, c, d) for i = -4, 4 do box(x + i * 34 * s, y + 10, 8 * s, 62 * s, c) for j = -1, 1, 2 do tri(x + i * 34 * s, y - 52 * s, x + i * 34 * s + j * 18 * s, y - 52 * s, x + i * 34 * s, y - 24 * s, c) end end rect(x - 150 * s, y - 60 * s, 300 * s, 10 * s, c)
        local q = x - 150 * s + (clock * 16) % 210 * s for i = 0, 3 do rrect(q + i * 21 * s, y - 72 * s, 19 * s, 12 * s, 2, i == 3 and tf(0x2B2F3A) or tf(0x9A3B34)) end rect(q + 76 * s, y - 80 * s, 5 * s, 10 * s, tf(0x2B2F3A)) for i = 1, 4 do circle(q + (76 - i * 15) * s, y - (84 + i * 5) * s, (3 + i * 1.6) * s, 0xFFFFFF, .5 - i * .09) end end },
    { 1240, function(x, y, s, c) for i = 0, 4 do rrect(x + (i - 2) * 26 * s, y - (34 + i * 13 % 16) * s, 13 * s, 80 * s, 4, c) end rrect(x - 56 * s, y - 50 * s, 52 * s, 9 * s, 3, c) end, "Standing Stones", "Older than any road" },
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
  { per = 6240,  -- Chittagong. Drawn from the real places, in the colors of the game
    { 1010, function(x, y, s, c, d)                              -- the old railway station
        local w, t, o = tf(0xB4523C), tf(0xF0E3CC), tf(0x5B2A26) box(x, y + 20, 250 * s, 78 * s, w) for i = -5, 5 do if abs(i) > 1 then box(x + i * 23 * s, y + 8, 11 * s, 26 * s, o) circle(x + i * 23 * s, y - 18 * s, 5.5 * s, o) box(x + i * 23 * s, y - 32 * s, 8 * s, 13 * s, t) end end
        rect(x - 125 * s, y - 29 * s, 250 * s, 4 * s, t) rect(x - 128 * s, y - 61 * s, 256 * s, 5 * s, t) box(x, y + 20, 62 * s, 104 * s, w) circle(x, y - 6 * s, 17 * s, o) box(x, y + 20, 34 * s, 26 * s, o) tri(x - 34 * s, y - 82 * s, x, y - 104 * s, x + 34 * s, y - 82 * s, t) circle(x, y - 66 * s, 9 * s, t) line(x, y - 66 * s, x, y - 72 * s, 1.5, o) line(x, y - 66 * s, x + 4 * s, y - 64 * s, 1.5, o)
        for q = -1, 1, 2 do box(x + q * 118 * s, y + 20, 30 * s, 104 * s, w) rect(x + q * 118 * s - 17 * s, y - 84 * s, 34 * s, 4 * s, t) circle(x + q * 118 * s, y - 88 * s, 12 * s, t) line(x + q * 118 * s, y - 98 * s, x + q * 118 * s, y - 110 * s, 2, t) end
        local q = x - 230 * s + clock * 22 % 460 * s for i = 0, 3 do rrect(q - i * 33 * s, y - 4, 31 * s, 18 * s, 3, i == 0 and tf(0xE0A92E) or tf(0x2C7A4B)) rect(q - i * 33 * s + 4, y, 22 * s, 5 * s, tf(0xF6E9C2)) end end, "Old Railway Station", "Where the city meets the rails" },
    { 1455, function(x, y, s, c, d)                             -- CRB
        local w, t, o = tf(0xA8452F), tf(0xEBD9BD), tf(0x54231D) box(x, y + 20, 230 * s, 86 * s, w) for f = 0, 1 do for i = -6, 6 do local a, b = x + i * 17 * s, y - (4 + f * 34) * s if abs(i) > 1 then box(a, b, 10 * s, 18 * s, o) circle(a, b - 18 * s, 5 * s, o) end end rect(x - 116 * s, y - (32 + f * 34) * s, 232 * s, 4 * s, t) end
        box(x, y + 20, 48 * s, 108 * s, w) for i = -1, 1 do box(x + i * 14 * s, y - 14 * s, 8 * s, 44 * s, o) end rect(x - 27 * s, y - 90 * s, 54 * s, 5 * s, t) circle(x, y - 92 * s, 17 * s, t) box(x, y - 88 * s, 40 * s, 6 * s, t) line(x, y - 108 * s, x, y - 124 * s, 2, t)
        for q = -1, 1, 2 do box(x + q * 108 * s, y + 20, 26 * s, 100 * s, w) tri(x + (q * 108 - 17) * s, y - 80 * s, x + q * 108 * s, y - 100 * s, x + (q * 108 + 17) * s, y - 80 * s, o) line(x + q * 176 * s, y + 20, x + q * 170 * s, y - 40 * s, 7 * s, tf(0x5B4636)) for i = 0, 3 do circle(x + (q * 172 + (i - 1.5) * 21) * s, y - (54 + i % 2 * 13) * s, 21 * s, tf(i % 2 == 0 and 0x3E7F45 or 0x2F6B3C)) end end end, "CRB", "Red brick under the old rain trees" },
    { 1900, function(x, y, s, c, d)                             -- the flyover
        local g, e = tf(0xB9BEC2), tf(0x8D959C) for i = -3, 3 do local q = x + i * 62 * s tri(q - 17 * s, y - 46 * s, q + 17 * s, y - 46 * s, q, y - 26 * s, e) box(q, y + 24, 10 * s, 64 * s, e) line(q, y - 56 * s, q, y - 88 * s, 1.6, e) line(q, y - 88 * s, q + 9 * s, y - 91 * s, 1.6, e) if col.k > .3 then circle(q + 9 * s, y - 90 * s, 2.6, 0xFFE3A3) end end
        rect(x - 230 * s, y - 55 * s, 460 * s, 10 * s, g) rect(x - 230 * s, y - 60 * s, 460 * s, 3 * s, tf(0xDFE3E5)) line(x + 60 * s, y - 48 * s, x + 215 * s, y + 14, 9 * s, g)
        for i = 0, 4 do local q = x - 225 * s + (clock * (26 + i % 2 * 9) + i * 97) % 450 * s if i % 2 == 0 then rrect(q, y - 70 * s, 15 * s, 11 * s, 4, tf(0x2E8B4E)) rect(q + 3 * s, y - 68 * s, 7 * s, 4 * s, tf(0xDDEFE4)) else rrect(q, y - 71 * s, 27 * s, 12 * s, 3, tf(i == 1 and 0xC8443A or 0x2F6FB0)) rect(q + 3 * s, y - 69 * s, 20 * s, 4 * s, tf(0xDCEBF5)) end end end, "The Flyover", "Over the traffic, over the town" },
    { 2345, function(x, y, s, c, d)                            -- Radisson Blu
        local g, w = tf(0x4E86A8), tf(0xE6ECF0) box(x + 14 * s, y + 20, 150 * s, 44 * s, w) for i = 0, 6 do box(x + (i * 20 - 48) * s, y + 8, 13 * s, 22 * s, g) end box(x, y + 20, 74 * s, 196 * s, g) rrect(x - 37 * s, y - 192 * s, 74 * s, 40 * s, 18 * s, g) box(x - 40 * s, y + 20, 13 * s, 214 * s, w) box(x + 38 * s, y + 20, 8 * s, 182 * s, w)
        for i = 0, 11 do rect(x - 32 * s, y - (164 - i * 14) * s, 66 * s, 3.4 * s, w) end lamps(x + 2 * s, y - 10 * s, 60 * s, 150 * s, 10, 14) rrect(x - 24 * s, y - 186 * s, 48 * s, 12 * s, 3, tf(0x1F4E8C)) line(x - 16 * s, y - 180 * s, x + 16 * s, y - 180 * s, 2.4, 0xFFFFFF) end, "Radisson Blu", "Glass above the bay" },
    { 2790, function(x, y, s, c, d)                            -- Kazir Dewri: the circuit house and the stadium lights
        local w, o, t = tf(0xF1E7D2), tf(0x6B3B2C), tf(0xA8432F) box(x, y + 20, 190 * s, 66 * s, w) for i = -8, 8 do line(x + i * 11.5 * s, y + 16, x + i * 11.5 * s, y - 44 * s, 1.8, o) end rect(x - 95 * s, y - 14 * s, 190 * s, 3 * s, o) for i = -3, 3 do box(x + i * 27 * s, y - 20 * s, 13 * s, 17 * s, tf(0x3E5A66)) box(x + i * 27 * s, y + 14, 13 * s, 20 * s, tf(0x3E5A66)) end
        tri(x - 112 * s, y - 44 * s, x - 60 * s, y - 76 * s, x + 112 * s, y - 44 * s, t) tri(x + 112 * s, y - 44 * s, x + 60 * s, y - 76 * s, x - 60 * s, y - 76 * s, t) for q = -1, 1 do tri(x + (q * 62 - 27) * s, y - 44 * s, x + q * 62 * s, y - 84 * s, x + (q * 62 + 27) * s, y - 44 * s, t) tri(x + (q * 62 - 17) * s, y - 44 * s, x + q * 62 * s, y - 70 * s, x + (q * 62 + 17) * s, y - 44 * s, w) end
        for q = -1, 1, 2 do local a = x + q * 165 * s line(a, y + 20, a, y - 104 * s, 4 * s, d) rrect(a - 17 * s, y - 126 * s, 34 * s, 22 * s, 2, d) for i = 0, 5 do circle(a + (i % 3 - 1) * 10 * s, y - (120 - i // 3 * 10) * s, 3 * s, col.k > .2 and 0xFFF4CC or tf(0xE9EEF1)) end end end, "Kazir Dewri", "Circuit House and stadium lights" },
    { 3235, function(x, y, s, c, d)                            -- Jamal Khan: painted walls
        for i = -3, 3 do local q, h = x + i * 46 * s, (70 + (i * 29 + 90) % 46) * s box(q, y + 20, 43 * s, h, tf(({ 0xD9C3A0, 0xC7D3D8, 0xE0AE8A, 0xB9CDB4 })[(i + 3) % 4 + 1])) for j = 0, 2 do for k = -1, 1 do box(q + k * 12 * s, y + 20 - h + (18 + j * 17) * s, 7 * s, 9 * s, tf(0x4A5F6E)) end end end
        rect(x - 165 * s, y - 24 * s, 330 * s, 46 * s, tf(0xF3EBDC)) local m = { 0xE4574C, 0xF2A03D, 0x2F9E8F, 0x3B6FB5, 0xE8C22A, 0x8E5BA6 } for i = 0, 9 do local q = x + (i * 33 - 148) * s local a, b = tf(m[i % 6 + 1]), tf(m[(i * 5 + 2) % 6 + 1]) if i % 3 == 0 then circle(q, y - 2 * s, 14 * s, a) circle(q, y - 2 * s, 8 * s, b) circle(q, y - 2 * s, 3 * s, tf(0xFFFFFF)) elseif i % 3 == 1 then tri(q - 15 * s, y + 14, q, y - 19 * s, q + 15 * s, y + 14, a) circle(q + 8 * s, y - 13 * s, 5 * s, b) else for j = 0, 2 do line(q - 13 * s, y - (14 - j * 11) * s, q + 13 * s, y - (18 - j * 11) * s, 5 * s, j % 2 == 0 and a or b) end end end
        for i = -2, 2 do circle(x + i * 74 * s, y - 32 * s, 13 * s, tf(0x3E7F45)) circle(x + (i * 74 + 12) * s, y - 28 * s, 10 * s, tf(0x4F9552)) end end, "Jamal Khan", "Painted walls and street tea" },
    { 3680, function(x, y, s, c, d)                            -- Chatteshwari Road: the temple on its hill
        for i = -2, 2 do circle(x + i * 62 * s, y + 30 * s, (52 - abs(i) * 7) * s, tf(i % 2 == 0 and 0x4C8F55 or 0x3E7D49)) end local w, t, o = tf(0xF3E6D0), tf(0xC8443A), tf(0x7A2A24) box(x, y - 8 * s, 104 * s, 38 * s, w) for i = -2, 2 do box(x + i * 20 * s, y - 8 * s, 11 * s, 23 * s, o) circle(x + i * 20 * s, y - 31 * s, 5.5 * s, o) end rect(x - 56 * s, y - 50 * s, 112 * s, 5 * s, t)
        for i = 0, 5 do box(x, y - (50 + i * 11) * s, (46 - i * 7) * s, 12 * s, i % 2 == 0 and w or t) end circle(x, y - 119 * s, 5 * s, tf(0xE8B93A)) line(x, y - 122 * s, x, y - 142 * s, 2, o) tri(x, y - 142 * s, x + 17 * s, y - 136 * s, x, y - 130 * s, t) for q = -1, 1, 2 do for i = 0, 2 do box(x + q * 41 * s, y - (50 + i * 9) * s, (22 - i * 7) * s, 10 * s, i % 2 == 0 and w or t) end end
        line(x - 150 * s, y + 24, x - 46 * s, y - 6 * s, 9 * s, tf(0xB7AFA4)) end, "Chatteshwari Road", "A temple road through the green", 116 },
    { 4125, function(x, y, s, c, d)                            -- DC Hill
        for i = -3, 3 do circle(x + i * 52 * s, y + 34 * s, (78 - abs(i) * 13) * s, tf(i % 2 == 0 and 0x57A057 or 0x468B4C)) end for i = 0, 6 do rect(x - (30 + i * 3) * s, y - (26 - i * 7) * s, (60 + i * 6) * s, 3 * s, tf(0xD9CDB8)) end
        rect(x - 38 * s, y - 42 * s, 76 * s, 15 * s, tf(0xC8443A)) box(x - 34 * s, y - 40 * s, 5 * s, 38 * s, tf(0x7A4B38)) box(x + 34 * s, y - 40 * s, 5 * s, 38 * s, tf(0x7A4B38)) tri(x - 50 * s, y - 76 * s, x, y - 98 * s, x + 50 * s, y - 76 * s, tf(0xE8A33D)) circle(x, y - 57 * s, 11 * s, tf(0xF2F0E8)) circle(x, y - 57 * s, 6 * s, tf(0xC8443A))
        for q = -1, 1, 2 do line(x + q * 100 * s, y, x + q * 95 * s, y - 62 * s, 8 * s, tf(0x5B4636)) for i = 0, 4 do circle(x + (q * 96 + (i - 2) * 18) * s, y - (72 + (i % 2) * 15) * s, 20 * s, tf(i % 2 == 0 and 0x2F6B3C or 0x3E7F45)) end end for i = 0, 8 do local f = i / 8 tri(x + (f * 150 - 81) * s, y - (90 - 30 * f * (1 - f)) * s, x + (f * 150 - 69) * s, y - (90 - 30 * f * (1 - f)) * s, x + (f * 150 - 75) * s, y - (78 - 30 * f * (1 - f)) * s, tf(BOW[i % 5 + 1])) end end, "DC Hill", "Songs of the new year on the green", 116 },
    { 4570, function(x, y, s, c, d)                            -- Shah Amanat Bridge
        local g, w = tf(0xD8DCDD), tf(0xF3EBC8) rect(x - 330 * s, y - 34 * s, 660 * s, 9 * s, g) rect(x - 330 * s, y - 38 * s, 660 * s, 3 * s, tf(0xA9B3B8)) for i = -1.5, 1.5 do local q = x + i * 152 * s for j = -1, 1, 2 do box(q + j * 6 * s, y + 24, 6 * s, 122 * s, g) end box(q, y - 88 * s, 18 * s, 6 * s, g) box(q, y + 24, 24 * s, 40 * s, g) for j = 1, 5 do local h, e = y - (60 + j * 7) * s, j * 13.5 * s line(q, h, q - e, y - 36 * s, 1.5, w) line(q, h, q + e, y - 36 * s, 1.5, w) end end
        for i = 0, 3 do local q = x - 320 * s + (clock * 21 + i * 171) % 640 * s rrect(q, y - 47 * s, 22 * s, 9 * s, 3, tf(i % 2 == 0 and 0x2E8B4E or 0xC8443A)) end
        for i = 0, 1 do local q, h = x + (i * 230 - 130 + sin(clock * .13 + i) * 40) * s, tf(0x4A3328) line(q - 24 * s, y + 9, q + 24 * s, y + 9, 6 * s, h) line(q + 24 * s, y + 9, q + 34 * s, y, 4 * s, h) line(q - 24 * s, y + 9, q - 34 * s, y - 2, 4 * s, h) rrect(q - 12 * s, y - 4 * s, 24 * s, 11 * s, 5 * s, tf(0xC9A05E)) end end, "Shah Amanat Bridge", "Four towers over the Karnaphuli" },
    { 5015, function(x, y, s, c, d)                            -- Kaptai: the dam and the lake
        for i = 0, 3 do circle(x + (i * 116 - 176) * s, y + 26 * s, (82 - i % 2 * 24) * s, tf(i % 2 == 0 and 0x3F8A52 or 0x57A060)) end local g, e = tf(0xC9CCC8), tf(0x8E9794) box(x, y + 24, 224 * s, 72 * s, g) for i = -3, 3 do box(x + i * 31 * s, y - 14 * s, 19 * s, 24 * s, tf(0x4F6F7C)) box(x + (i * 31 + 15.5) * s, y + 20, 6 * s, 88 * s, e) if i % 2 == 0 then local f = clock * 40 % 8 rect(x + (i * 31 - 9) * s, y - 12 * s, 18 * s, 34 * s, tf(0xEAF5F8)) for j = 0, 3 do rect(x + (i * 31 - 9) * s, y - 12 * s + j * 8 + f, 18 * s, 2, tf(0xA9CFDD)) end end end
        rect(x - 118 * s, y - 55 * s, 236 * s, 6 * s, e) circle(x - 92 * s, y + 20 * s, 15 * s, 0xFFFFFF, .35) circle(x + 20 * s, y + 22 * s, 17 * s, 0xFFFFFF, .35) circle(x + 70 * s, y + 20 * s, 13 * s, 0xFFFFFF, .35) for i = -1, 1 do local q = x + i * 40 * s line(q, y - 55 * s, q, y - 76 * s, 2, e) line(q - 9 * s, y - 73 * s, q + 9 * s, y - 73 * s, 2, e) end end, "Kaptai", "The dam, the lake and the hills", 116 },
    { 5460, function(x, y, s, c, d) for i = 0, 2 do local q = x + (i - 1) * 74 * s local w = tf(({ 0xC98B52, 0xB7683F, 0x9C6B4A })[i + 1]) for j = -1, 1 do box(q + j * 19 * s, y + 16, 3 * s, 30 * s, d) end box(q, y - 14 * s, 48 * s, 24 * s, w) box(q - 6 * s, y - 14 * s, 9 * s, 15 * s, col.k > .3 and 0xFFCF7A or d) tri(q - 32 * s, y - 36 * s, q, y - 60 * s, q + 32 * s, y - 36 * s, tf(({ 0xB9C3C9, 0xC25A3E, 0x9FB4BE })[i + 1])) end end, "Karnaphuli village", "Tin roofs by the river" },
    { 5905, function(x, y, s, c, d) for i = 0, 2 do local q, w = x + (i - 1) * 104 * s + sin(clock * .12 + i) * 24, y + (i % 2) * 6 local h = tf(0x4A3328) line(q - 25 * s, w, q + 25 * s, w, 7 * s, h) line(q - 25 * s, w, q - 36 * s, w - 11 * s, 4 * s, h) line(q + 25 * s, w, q + 36 * s, w - 9 * s, 4 * s, h) rrect(q - 13 * s, w - 14 * s, 26 * s, 12 * s, 6 * s, tf(0xC9A05E)) if i ~= 1 then line(q + 17 * s, w, q + 17 * s, w - 46 * s, 2, h) tri(q + 15 * s, w - 45 * s, q + 15 * s, w - 10 * s, q - 14 * s, w - 16 * s, tf(i == 0 and 0xC8443A or 0xE8A33D)) end end end, "Sampans", "River boats of the port city" },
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
-- light that shines past its edge
local function glow(x, y, c, a, big)
  glows = glows + 1 if a < .04 or glows > detail * 2 + 1 or x < -40 or x > 840 then return end if a > 1 then a = 1 end
  if big then draw(IM.glow, x - 56, y - 56, c, a) else draw(IM.spark, x - 30, y - 30, c, a) end
end

lastPlace = 0                                                 -- how many places are behind us in this ride
farLow = {} for i = 0, 51 do farLow[i] = 334 end
function wisps(layer)                                         -- 1 behind the hills, 2 in front of them, 3 in front of everything
  local lift, thick = (OY - 300) * .2, weather == "fog" and wamt or 0 local n = layer == 3 and floor(thick * (1 + detail) + .2) or detail > 0 and (layer == 2 and 1 + (detail > 1 and fogK > .55 and 1 or 0) or 1) or 0
  local par, y0, a = ({ .14, .3, 1.25 })[layer], ({ 262, 306, 318 })[layer], ({ .6, .55, .62 })[layer] * (layer == 3 and thick or min(1, .25 + fogK))
  for i = 1, n do local x = (i * 431 + layer * 190 - CX * par + clock * (5 + i * 3)) % 1112 - 312 local y = y0 + lift + i * 37 % 58 + sin(clock * .3 + i) * 5 if layer == 2 then y = max(y, MT[max(0, min(50, floor((x + 156) / 16)))] + 4) end if x < 790 then if layer < 3 then mistLow = max(mistLow, y + 64) end draw(IM.fog, x, y, fogC[max(0, min(50, floor((x + 156) / 16)))], a) end end
end
-- Things very close to the camera rush by, out of focus. They stay low, or are thin, so they never hide what is coming
NEAR = { 0x3B3350, 0x1F4450, 0x1D2530, 0x1F5A34, 0x252A3C }
function nearBy()
  if detail == 0 or ZOOM > 1 or st == "menu" then return end local id, c = pmix < .5 and pa or pb, nil local p = CX * 1.75
  for i = floor((p - 200) / 2300), floor((p + 800) / 2300) do local h = (i * 40503 + 1213) % 65536 local x = i * 2300 + h % 900 - p if x > -125 and x < 805 then c = c or mixc(mixc(NEAR[id], col.amb, col.k * .7), fogC[25], .1 + fogK * .14)
    if h % 5 < 3 then sprite(IM.near, 5, id - 1, x, 372 + h % 24, c, .93) else line(x, -10, x + (id == 4 and 14 or 0), 490, 20, c, .4) line(x, -10, x + (id == 4 and 14 or 0), 490, 12, c, .9) end end end
end
local function backdrop()
  local a = cam.yaw local grow_, push = 1 + max(0, ZOOM - .85) * .16, a * 330 local lift = (OY - 300) * .2 + (cam.pitch - .24) * 120 + min(60, max(0, hs(CX) - CY - 60) * .22)      -- high up, the land sinks away
  hills(MT, 2, CX * .24 + push * 1.3, 352 + lift, grow_)
  local id, sink = pmix < .5 and pa or pb, ease(abs(pmix * 2 - 1)) local tb = RID[id]
  -- Sky, sun, mountains and water are far away and hardly move. They are painted together every two seconds, kept with grab() and brought back with paste()
  if clock >= skyAt or flash > 0 or bow > 13.9 then
    skyAt = clock + (pmix > 0 and .5 or 3) skyLow, skyDeep = col.s2, col.deep
    local dark = max(0, (col.k - .42) / .16) if weather ~= "clear" then dark = dark * (1 - wamt) end
    grad(0, 0, 800, 344, col.s1, skyLow)
    if dark > 0 then for i = 1, 46 do local s = star[i] rect(s[1], s[2], s[3], s[3], 0xFFF6DC, dark * (.5 + i % 5 * .1)) end end
    if day > .74 and day < .97 then local t = (day - .74) / .23 local x, y = 330 + t * 260, 170 - sin(t * pi) * 80 draw(IM.glow, x - 56, y - 56, 0xBFD0FF, .55) circle(x, y, 23, 0xF4EFD9) circle(x + 9, y - 5, 19, mixc(col.s1, col.s2, y / 330))
    elseif day < .64 then local t = day / .64 local x, y = 400 + t * 250, 270 - sin(t * pi) * 150 local c = mixc(0xFFF4CC, 0xFF9A5A, max(0, abs(t - .5) * 3 - .6)) if weather == "clear" or wamt < .5 then draw(IM.glow, x - 56, y - 56, c, 1) draw(IM.glow, x - 56, y - 56, c, .6) circle(x, y, 27, 0xFFFBE8) end end
    if bow > 0 then local q = min(1, bow / 3, (14.5 - bow) / 2) * .4 for i = 1, 5 do ring(520, 400, 312 - i * 8, 8, BOW[i], q) end end
    -- mountains, with snow on the high ones
    hills(AT, 1, id * 97, 322, 1)
    if tb[1].step then blocks(1, id * 97, 322, 1, farLow, col.far)
    elseif id == 2 then for i = 0, 50 do local h = (268 - AT[i]) * .5 KT[i] = AT[i] + (h > 0 and h + (i * 7 % 3 - 1) * min(8, h * .4) or 0) end fillTo(AT, KT, col.cap) mistTo(KT, farLow, farC, lowF)
    else mistTo(AT, farLow, farC, lowF) end
    -- a lake, and everything behind it upside down in the water
    for i = 0, 49 do rect(i * 16, 334, 16, 16 + i * 2.4, col.water) end local c = mixc(col.water, col.far, .55)
    if tb[1].step then for _, b in ipairs(tb[1].step) do local x = (b[1] - id * 97) % 2048 if x > 800 then x = x - 2048 end if x + b[2] > 0 then local h = min(44, b[3] * .42 * sink) rect(x, 334, b[2] + 1, h, c) if col.k > .3 and b[1] % 3 == 0 then rect(x + 5, 337, 3, h * .7, 0xFFD98A, .45) end end end
    else for i = 0, 49 do local h = min(44, (334 - AT[i]) * .42) if h > 0 then rect(i * 16, 334, 16, h, c) end end end
    for i = 0, 11 do rect((i * 137) % 830 - 20, 340 + i * 11 % 36, 26 + i * 7 % 24, 1.6, col.s2, .8) end
    if low > .25 and weather == "clear" then local y = 270 - sin(min(1, day / .64) * pi) * 150 for i = 0, 4 do local a = .42 + i * .55 + sin(i * 5) * .1 local z = 300 / max(.5, sin(a)) tri(sunX, y, sunX + cos(a) * z, y + sin(a) * z, sunX + cos(a + .15) * z, y + sin(a + .15) * z, sunC, .11 * low) end end
    for i = 0, 49 do local y = 344 + i * 2.4 rect(i * 16, y, 16, 480 - y, skyDeep) end      -- low down it is always inside the mountain
    grab()
  else paste() end
  nightSky()
  for i = 0, 49 do local v, l = MT[i], 344 + i * 2.4 if BT[i] < v then v = BT[i] end if v > l - 4 then rect(i * 16, l, 16, v - l + 20, col.water) end end
  if day < .64 and weather == "clear" and detail > 0 then for i = 0, 5 do local w = 30 - i * 4 + sin(clock * 3 + i * 2) * 8 rect(sunX - w, 338 + i * 7, w * 2, 2.5, 0xFFF3CF, .75) end end
  if shoot then local t = 1 - shoot[4] / .7 local x, y = shoot[1] - shoot[3] * t, shoot[2] + shoot[3] * .45 * t line(x, y, x + 46 * (1 - t) + 8, y - 21 * (1 - t) - 4, 2.5, 0xFFFFFF, 1 - t) end
  if bolt then for i = 1, #bolt - 3, 2 do line(bolt[i], bolt[i + 1], bolt[i + 2], bolt[i + 3], 3.5, 0xF4F6FF) end end
  if farPlane and (weather == "clear" or wamt < .4) then local p = farPlane local x, y, d = p[1], p[2], p[3] > 0 and 1 or -1 for j = 0, 4 do line(x - d * (12 + j * 34), y, x - d * (46 + j * 34), y, 2.4 + j * .5, 0xFFFFFF, .6 - j * .12) end local c = mixc(0xF7F9FC, col.s1, .25) line(x - d * 11, y, x + d * 11, y, 4, c) line(x + d * 2, y, x - d * 6, y + (p[4] and 7 or 5), 2.6, c) line(x + d * 2, y, x - d * 5, y - 6, 2.2, c) line(x - d * 10, y, x - d * 14, y - 6, 2.4, c) if col.k > .3 and clock % 1 < .15 then circle(x, y, 2.4, 0xFF5A48) end end
  -- the sights go by in front of it. In a change of place they sink, and the next ones rise
  sightLow = min(480, 344 + lift + 50 * grow_ + (1 - sink) * 260)
  local c, d = mixc(col.mid, col.haze, .22), mixc(col.mid, col.far, .75) local list = SIGHTS[id] local per, sp = list.per or 1560, list.per and .2 or .11
  for _, s in ipairs(list) do local x if list.per then x = s[1] - 300 - (CX - (lastPlace + (pmix < .5 and 0 or 1)) * PLACE_LEN * 32) * sp - push * 1.15 else x = (s[1] - CX * sp - push * 1.15) % per - 300 end if x > -330 and x < 1130 then
    if s[5] then sightLow = min(480, max(sightLow, 344 + lift + s[5] * grow_)) end
    s[2](x, 344 + lift + (1 - sink) * 260, grow_, c, d) if col.k > .3 then glow(x, 312 + lift, 0xFFC27A, (col.k - .3) * 1.7 * sink, true) end end end
  mistLow = 0 wisps(1)
  if tb[2].step then blocks(2, CX * .24 + push * 1.3, 352 + lift, grow_, BT, col.mid) else mistTo(MT, BT, midC, lowC) end
  wisps(2) sightLow = min(480, max(sightLow, mistLow))
end
local gapA, gapB = {}, {}
-- The edges of the slope: straight pieces grow into one long line. q: x0, y0, x1, y1, width, color, slope
rb, rf, rl = {}, {}, {}
function edge_(q, x, y, u, v, w, c)
  if q[1] then if x and q[3] == x and q[6] == c and abs(q[4] - y) < .6 then local e = q[2] + q[7] * (u - q[1]) - v if e < .8 and e > -.8 then q[3], q[4] = u, v if w > q[5] then q[5] = w end return end end line(q[1], q[2], q[3], q[4], q[5], q[6]) end
  q[1] = x if x then q[2], q[3], q[4], q[5], q[6], q[7] = y, u, v, w, c, (v - y) / (u - x) end
end
local function ground()
  local n = 0
  for i = 1, #chasms do local c = chasms[i]
    if c.x1 > CX - 1000 and c.x0 < CX + 1100 then
      local a, _, k = pj(c.x0 - 30, c.y, ZF) local b = pj(c.x1 + 30, hs(c.x1), ZF)
      if b > -60 and a < 800 then sightLow = 480 end if b > 0 and a < 800 then n = n + 1 gapA[n], gapB[n] = max(a, -9), min(b, 809)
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
  local top, face, deep, band, lit = col.top, col.face, skyDeep, 44 * ZOOM, nil
  rb[1], rf[1], rl[1] = nil, nil, nil
  local quick, FT, BT, tops, lits, low = n == 0, FT, BT, topC, litC, sightLow local ax, ay, bx, by, as, ac = -1, 0, 0, 0, 0, 0 local px, py, qx, qy, ps, pc = -1, 0, 0, 0, 0, 0
  for i = 0, 49 do
    if quick then local y, z, b, e = FT[i], FT[i + 1], BT[i], BT[i + 1] local d, g = e - b, z - y
      if d < 5 and d > -5 and g < 5 and g > -5 then
        if b < 480 or e < 480 then local x, t = i * 16, tops[i] local u, v = d > 0 and e or b, g > 0 and y + g * .78 or y + g * .22
          rect(x, u, 16, v - u + 3, t)
          if ax < 0 then ax, ay, as, ac = x, b, d, t elseif ac ~= t or bx ~= x or abs(ay + as * (x + 16 - ax) * .0625 - e) > .7 then line(ax, ay + 2, bx, by + 2, 5.4, ac) ax, ay, as, ac = x, b, d, t end bx, by = x + 16, e
          if y < 480 or z < 480 then
            rect(x, v, 16, band, face) local w, l = v + band, 345 + i * 2.4 if l < low then l = low end if w < l and w < 480 then rect(x, w, 16, l - w, deep) end
            local c = lits[i] if px < 0 then px, py, ps, pc = x, y, g, c elseif pc ~= c or qx ~= x or abs(py + ps * (x + 16 - px) * .0625 - z) > .7 then if detail > 0 then line(px, py + band, qx, qy + band, 7, face) end line(px, py + 1, qx, qy + 1, 4.4, pc) px, py, ps, pc = x, y, g, c end qx, qy = x + 16, z
          end
        end goto done
      end
    end
    top, lit = topC[i], litC[i] local x, y, z, b, e = i * 16, FT[i], FT[i + 1], BT[i], BT[i + 1] local x1, hit = x + 16, false
    for j = 1, n do if x1 > gapA[j] and x < gapB[j] then hit = j end end
    if b < 480 or e < 480 then
      local d, g = e - b, z - y
      if not hit then
        if d < 5 and d > -5 then local u = b + d * .5 rect(x, u, 16, y + g * .5 - u + 3, top) edge_(rb, x, b + 1.5 + d * .1, x1, e + 1.5 + d * .1, 4.5, top) else local m = b + d * .5 local u, v = max(b, m), max(m, e) rect(x, u, 8, y + g * .5 - u + 1, top) rect(x + 8, v, 8, z - v + 1, top) local w = abs(d) w, d = max(4.5, w * .5), 2 + w * .16 line(x, b + d, x1, e + d, w, top) end
        if y < 480 or z < 480 then
          if g < 5 and g > -5 then rect(x, y + g * .5, 16, band, face) elseif g < 9 and g > -9 then rect(x, y + g * .25, 8, band, face) rect(x + 8, y + g * .75, 8, band, face) else for j = 0, 7 do rect(x + j * 2, y + g * (j * .125 + .06), 2, band + 4, face) end end
          local v, l = y + g * .5 + band, max(sightLow, 345 + i * 2.4) if v < 480 then if v < l then rect(x, v, 16, l - v, deep) end if detail > 0 or abs(g) > 8 then edge_(rf, x, y + band, x1, z + band, max(7, abs(g) * .5), face) end end
          edge_(rl, x, y + 1, x1, z + 1, 4.4, lit)
        end
      else                                                     -- here a chasm begins or ends
        local p, q = gapA[hit], gapB[hit]
        for s = 0, 1 do local l, r = s == 0 and x or max(x, q), s == 0 and min(x1, p) or x1 if r > l then local t = ((l + r) / 2 - x) / 16 local u, v = b + d * t, y + g * t rect(l, u, r - l, v - u + 1, top) rect(l, v, r - l, band, face) if v + band < 480 then rect(l, v + band, r - l, 480 - v - band, deep) end line(l + 1, v + 1, r - 1, v + 1, 3.6, lit) end end
      end
    end
    ::done::
  end
  if ax >= 0 then line(ax, ay + 2, bx, by + 2, 5.4, ac) end if px >= 0 then if detail > 0 then line(px, py + band, qx, qy + band, 7, face) end line(px, py + 1, qx, qy + 1, 4.4, pc) end
  edge_(rb) edge_(rf) edge_(rl)
end
-- the broken edges of a chasm: every facet gets light from where the sun stands
local DEPTH = { 0, 24, 66, 124, 200, 300, 440, 640 }
local function cliffs()
  local lx, ly = cos(day / .64 * pi) * -.75, -.65 local rock = tc((pmix < .5 and pa or pb) == 4 and 0x8D5E42 or 0x66738C) local hi, lo = mixc(rock, 0xFFFFFF, .3), mixc(rock, col.ice2, .62)
  for i = 1, #chasms do local c = chasms[i]
    for side = -1, 1, 2 do local ex, ey = side < 0 and c.x0 or c.x1, side < 0 and c.y or hs(c.x1) local q = side < 0 and c.l or c.r local sx = pj(ex, ey, ZF)
      if sx > -90 and sx < 890 then
        do local h = ex + side * 36 local a, b = pj(h, hs(h), ZF) local d, e = pj(ex, ey, ZF) local f, g = pj(ex, ey, ZB) local m, n = pj(h, hs(h), ZB) tri(a, b, d, e, f, g, col.top) tri(a, b, f, g, m, n, col.top) line(m, n + 1, f, g + 1, 3, col.top) line(a, b, f, g, 3, col.top) end      -- snow right up to the edge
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
  function(x, y, k, v)
    local w = sin(clock * 1.4 + x * .01) * 2 * k if v < 4 then local t = tc(0x7D634A) line(x, y, x + 5 * k, y - 36 * k, 5.5 * k, t) line(x + 5 * k, y - 36 * k, x + 14 * k, y - 76 * k, 4.5 * k, t) for j = 0, 6 do local a = pi * j / 6 local ex, ey = x + 14 * k + cos(a) * 31 * k + w, y - 76 * k - sin(a) * 12 * k local c = tc(j % 2 == 0 and 0x2E7D46 or 0x4FA55B) line(x + 14 * k, y - 77 * k, ex, ey, 4.5 * k, c) line(ex, ey, ex + cos(a) * 9 * k, ey + 13 * k, 3.4 * k, c) end circle(x + 11 * k, y - 71 * k, 4 * k, tc(0x8A6B3C)) circle(x + 18 * k, y - 71 * k, 4 * k, tc(0xA3854A))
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
RAMP = { { 0x9A6B42, 0xC4925E, 0x5E3F28 }, { 0xBFD3EA, 0xF6FAFF, 0x7E9CC2 }, { 0xB5342B, 0xE8E4DA, 0x6E1F1B }, { 0xC99B45, 0xE6C274, 0x7C5A22 }, { 0x59657A, 0xF2BE3A, 0x2B3344 } }      -- side, deck, posts
function drawRamp(q, id)
  local a0 = pj(q.x0, q.y0, 0) local b0 = pj(q.x1, q.y1, 0) if b0 < -90 or a0 > 890 then return end
  local s = RAMP[id] local side, deck, post = tc(s[1]), tc(s[2]), tc(s[3]) local n, N, F, G = 8, {}, {}, {}
  for j = 0, n do local x = q.x0 + (q.x1 - q.x0) * j / n local y = railY(q, x) local a, b, k = pj(x, y, -30) N[j] = { a, b, k } a, b = pj(x, y, 32) F[j] = { a, b } a, b = pj(x, hs(x) + 3, -30) G[j] = { a, b } end
  local fx, fy = pj(q.x1, hs(q.x1), 32) line(F[n][1], F[n][2], fx, fy, 5 * N[n][3], post)
  local full = id == 2 or id == 3
  for j = 1, n do local a, b, c, d = N[j - 1], N[j], G[j - 1], G[j]
    if full then tri(a[1], a[2], b[1], b[2], c[1], c[2], side) tri(b[1], b[2], c[1], c[2], d[1], d[2], side) line(b[1], b[2], c[1], c[2], 1.6, side) if j < n then line(b[1], b[2], d[1], d[2], 1.6, side) end end end
  if not full then for j = 2, n, 2 do local a, b, c, d, k = N[j - 2], N[j], G[j - 2], G[j], N[j][3] line(b[1], b[2], d[1], d[2], 5 * k, post) line(c[1], c[2], b[1], b[2], 3 * k, side) if j > 2 then line(a[1], a[2], d[1], d[2], 3 * k, side) end end      -- open, with posts and braces
    line(G[1][1], G[1][2] - 4, G[n][1], G[n][2] - 10 * N[n][3], 3.5 * N[n][3], side)
  elseif id == 3 then for j = 3, n, 2 do local a, b = N[j], G[j] line(a[1], a[2], b[1], b[2], 2.5, post) end else for j = 3, n, 2 do local a, b = N[j], G[j] line(a[1], a[2] + 9, b[1] - 6, b[2] - 4, 2, post, .45) end end
  for j = 1, n do local a, b, c, d = N[j - 1], N[j], F[j - 1], F[j] local e = id ~= 2 and j % 2 == 0 and mixc(deck, side, .28) or deck
    if j == n then e = tc(RED) end tri(a[1], a[2], b[1], b[2], c[1], c[2], e) tri(b[1], b[2], c[1], c[2], d[1], d[2], e) line(b[1], b[2], c[1], c[2], 1.6, e) end
  for j = 1, n do local a, b, k = N[j - 1], N[j], N[j][3] line(a[1], a[2], b[1], b[2], 6 * k, j == n and tc(RED) or id == 2 and tc(0xDCE8F6) or side) end
  for _, j in ipairs { 3, 5 } do local a, b, c, d = N[j], F[j], N[j + 1], F[j + 1] local mx, my = (c[1] + d[1]) / 2, (c[2] + d[2]) / 2 local w = tc(id == 5 and 0x2B3344 or RED) line((a[1] * 3 + b[1]) / 4, (a[2] * 3 + b[2]) / 4, mx, my, 3.5, w) line((a[1] + b[1] * 3) / 4, (a[2] + b[2] * 3) / 4, mx, my, 3.5, w) end      -- arrows
  for i = 0, 1 do local p = i == 0 and F[n] or N[n] local k = N[n][3] local x, y = p[1], p[2] line(x, y, x, y - 52 * k, 3 * k, post) local w = sin(clock * 7 + i) * 4 * k tri(x, y - 52 * k, x - 27 * k, y - 43 * k + w, x, y - 33 * k, i == 0 and tc(0x2F5F96) or tc(RED)) if col.k > .3 then glow(x, y - 54 * k, 0xFFB45A, .6) end end      -- two flags at the lip
end
-- A thing seen against the sun gets a bright edge: first all of it in the color of the light, a little towards the sun, then the thing itself
RIM = setmetatable({}, { __index = function() return rimC end })
function rim(f, x, y, k, v) local m, g, q = memo, glows, mixc(0xFFFFFF, sunC, .35 + low * .6) rimC = mixc(col.top, q, sunK * .9) memo = RIM glows = 99 f(x + 2, y + .6, k, v) memo = m glows = g end
function shadow(x, z, h, w, a)
  if chasmAt(x) then return end local u, v = x + shX * h, max(ZF + 3, z + shZ * h) if chasmAt(u) then return end
  local px, py, k = pj(x, hs(x), z) local qx, qy = pj(u, hs(u), v) if px < -60 and qx < -60 or qx > 860 then return end
  a = shK * (a or 1) w = w * k * .24 local m = max(1.2, w * .3) local ux, uy = qx + (px - qx) * .36, qy + (py - qy) * .36
  tri(px, py - m, px, py + m, ux, uy - w, 0x1B2550, a) tri(px, py + m, ux, uy - w, ux, uy + w, 0x1B2550, a) tri(ux, uy - w, ux, uy + w, qx, qy - w * .4, 0x1B2550, a * .8) tri(ux, uy + w, qx, qy - w * .4, qx, qy + w * .4, 0x1B2550, a * .8)
end
function puddles(a, b)                                         -- rain leaves mirrors on the slope: the sky lies in them, and drops make rings
  for i = floor(a / 150), floor(b / 150) do local h = (i * 40503 + 977) % 65536 local x = i * 150 + h % 90 if not chasmAt(x) and not chasmAt(x + 50) and not chasmAt(x - 50) then
    local z = h // 64 % 60 - 14 local sl, w = slope(x), (20 + h // 7 % 22) * wet local l, m, k = pj(x - w, hs(x) - sl * w, z) local u, v = pj(x + w, hs(x) + sl * w, z) if u > -20 and l < 820 then
      line(l, m, u, v, 8 * k, mixc(col.s2, col.face, .25)) line(l + 5 * k, m - k + sl * 5 * k, (l + u) / 2, (m + v) / 2 - k, 2.4 * k, 0xFFFFFF, .7)
      if wamt > .3 and weather ~= "clear" then local t = (clock * 1.9 + h % 97 / 97) % 1 ring((l + u) / 2, (m + v) / 2, (2 + t * 9) * k, 1.3, 0xFFFFFF, .7 - t * .7) end end end end
end
local function drawRail(r, id)
  local x0, y0, k = pj(r.x0, r.y0, 6) local x1, y1, k1 = pj(r.x1, r.y1, 6) if x1 < -40 or x0 > 840 then return end
  if r.kind == "ramp" then drawRamp(r, id) return end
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
shake, coinPop, burst_ = 0, 0, 0
local startX, over, newBest = 0, nil, false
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
scarfM = nil
function shaded(img, n, i, x, y, a) if sunK > .15 then sprite(img, n, i, x + 2, y - 1, mixc(0xFFFFFF, sunC, .4 + low * .6), sunK * .85) end sprite(img, n, i, x, y, -1, a) if col.k > .12 then sprite(img, n, i, x, y, col.amb, (a or 1) * col.k * .52) end end
-- The same rider as a mesh of coloured triangles: it can be drawn at any size and angle, so the camera can go close without leaving the ride
function lightMesh(M, A, n)
  if not M.n then M.n = {} local V, T = M.v, M.t for i = 1, #T, 4 do local a, b, c = T[i] * 3 - 2, T[i + 1] * 3 - 2, T[i + 2] * 3 - 2 local ux, uy, uz, wx, wy, wz = V[b] - V[a], V[b + 1] - V[a + 1], V[b + 2] - V[a + 2], V[c] - V[a], V[c + 1] - V[a + 1], V[c + 2] - V[a + 2] local nx, ny, nz = uy * wz - uz * wy, uz * wx - ux * wz, ux * wy - uy * wx local l = sqrt(nx * nx + ny * ny + nz * nz) + .01 if nz < 0 then l = -l end M.n[#M.n + 1] = nx / l M.n[#M.n + 1] = ny / l end end
  local key = day // .03 + floor(col.k * 12) * 100 + floor(sunK * 8) * 3000 + floor(A * 2.4 + .5) * 50000 if M.lit ~= key then M.lit, M.at = key, 4 M.c = M.c or {} end if M.at then local to = min(#M.t, M.at + n * 4) local N, h = M.n, sin(min(1, day / .64) * pi) * .8 + .15 local lx, ly = cos(A) * .7 - sin(A) * h, sin(A) * .7 + cos(A) * h
    for i = M.at, to, 4 do local c = mixc(M.t[i], col.amb, col.k * .52) if sunK > .1 then local f = N[i // 2 - 1] * lx + N[i // 2] * ly if f > .35 then c = mixc(c, mixc(0xFFFFFF, sunC, .4 + low * .5), min(.6, (f - .35) * 1.1) * sunK) elseif f < -.2 then c = mixc(c, 0x1B2550, min(.22, -f * .25) * sunK) end end M.c[i // 4] = c M.at = i + 4 end if M.at > #M.t then M.at = nil end end
end
function drawMesh(M, x, y, k, A, yaw)                         -- k: pixels for one millimetre
  lightMesh(M, A, 150)
  local V, T, C, X, Y = M.v, M.t, M.c, M.X, M.Y if not X then X, Y = {}, {} M.X, M.Y = X, Y end
  local c, s, cy, sy = cos(A) * k, sin(A) * k, cos(yaw), sin(yaw) * k local a, b, d, e = c * cy, -s * cy, s, c local n = 0
  if M == MA then line(x - 600 * a - 428 * b, y + 600 * d + 428 * e, x + 512 * a - 305 * b, y - 512 * d + 305 * e, 24 * k, tr(0xA87A30)) end
  for i = 1, #V, 3 do local p, q = V[i], V[i + 1] n = n + 1 X[n] = x + p * a + q * b - V[i + 2] * sy Y[n] = y - p * d - q * e end
  for i = 1, #T, 4 do local p, q, o = T[i], T[i + 1], T[i + 2] tri(X[p], Y[p], X[q], Y[q], X[o], Y[o], C[(i + 3) // 4]) end
end
function drawClose(r)                                          -- him, right where he is in the ride, in the pose and turn he has now
  scarf(r.cloth, 6.5 * ZOOM / .85, true)
  if r.air then local x, y = pj(r.x, r.y - 36.5, r.z) drawMesh(MA, x, y, ZOOM * .0588, r.A, cam.yaw)
  else local x, y = pj(r.x - sin(r.A) * 36.5, r.y - cos(r.A) * 36.5, r.z) drawMesh(MR, x, y, ZOOM * .0588, r.A, cam.yaw) end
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
  else local i = max(0, min(15, floor((math.deg(wrap(r.A)) + 40) / 4 + .5))) if r.c > .56 then i = i + 16 end shaded(IM.ride, 32, i, x - 38, y - 75) end
end
local function cloth(r, dt)
  local s, c = sin(r.A), cos(r.A) local h, f, o = r.air and 24 or 56 - r.c * 12, 5, r.air and 37 or 0
  strand(r.cloth, r.x + f * c - h * s, r.y - o - f * s - h * c, 7.5, 40, 0, dt)
end
local function newRider(x, y)
  return { x = x, y = y, v = 330, vx = 330, vy = 0, A = -.25, w = 0, z = 0, ph = 0, roll = 0, turn = 0, c = .4, cv = 0, grab = 0, rot = 0, flips = 0, t = 0, cloth = knots(x, y - 50, 8, 7.5) }
end
-- The rickshaw puller of Chittagong. mode: "ride" on the saddle, "run" after you, "tired" when he gives up
function drawPuller(x, y, k, ph, mode, sl, face)              -- face: 1 looks to the right, -1 to the left
  face = face or 1
  local skin, shirt, lungi, stripe_, red, cream, hair = tc(0x8A5637), tc(0xF1EBDC), tc(0x2C6E8F), tc(0x7FC2D6), tc(0xD8402F), tc(0xF7EFDC), tc(0x1B1718)
  local c, s = cos(sl), sin(sl) local function at(u, v) u = u * face return x + (u * c - v * s) * k, y - (u * s + v * c) * k end
  local function limb(a, b, d, e, t, q) local m, n = at(a, b) local o, p = at(d, e) line(m, n, o, p, t * k, q) end
  local lean, hip, head = mode == "run" and 9 or mode == "tired" and 20 or mode == "beat" and 10 or 7, mode == "ride" and 36 or 33 + abs(sin(ph)) * (mode == "run" and 5 or 0), 0
  local hx = mode == "ride" and -2 or 0 local nx, ny = hx + lean, hip + (mode == "tired" and 15 or 25)
  for i = 0, 1 do local p = ph + i * pi                       -- legs
    if mode == "ride" then local a, b = 9 + cos(p) * 6, 9 + sin(p) * 6 limb(hx + 1, hip - 2, hx + 11, 24 + sin(p) * 5, 6.4, lungi) limb(hx + 11, 24 + sin(p) * 5, a, b, 4.2, skin) limb(a - 1, b - 1, a + 4, b - 1, 3, hair)
    elseif mode == "run" then local w = sin(p) local kx, ky = hx + w * 13 + 4, hip - 14 + max(0, cos(p)) * 5 local fx, fy = kx + (w > 0 and 2 or -13) + w * 4, max(1, ky - 15 + max(0, -w) * 9 + max(0, cos(p)) * 6) limb(hx, hip, kx, ky, 8, lungi) limb(kx, ky, fx, fy, 4.4, skin) limb(fx - 1, fy, fx + 5, fy + 1, 3.2, hair)
    else limb(hx, hip, 5 - i * 9, 17, 8, lungi) limb(5 - i * 9, 17, 4 - i * 10, 1, 4.6, skin) limb(3 - i * 10, 1, 9 - i * 10, 1, 3.2, hair) end end
  local fl = mode == "run" and sin(ph * 2) * 4 or 0 limb(hx - 1, hip + 1, hx - 5 + fl * .5, hip - 13, 13, lungi) limb(hx - 7, hip - 6, hx + 4, hip - 7, 1.6, stripe_) limb(hx - 8 + fl * .4, hip - 12, hx + 3 + fl * .4, hip - 13, 1.6, stripe_)
  limb(hx, hip + 2, nx, ny, 13, shirt) limb(hx - 2, hip + 5, nx - 4, ny - 2, 3, mixc(shirt, 0, .13))
  if mode == "ride" then limb(nx + 1, ny - 4, 17, 40, 4.6, skin) limb(nx - 2, ny - 4, nx + 2, ny - 9, 7, shirt)
  elseif mode == "run" then local f = abs(sin(clock * 11)) * 9 limb(nx - 1, ny - 3, nx + 8, ny + 7, 5, skin) limb(nx + 8, ny + 7, nx + 12, ny + 18 + f, 4.6, skin) local a, b = at(nx + 12, ny + 20 + f) circle(a, b, 4 * k, skin) local w = sin(ph + pi) * 11 limb(nx - 3, ny - 4, nx - 8 + w * .6, ny - 14, 5, skin) limb(nx - 8 + w * .6, ny - 14, nx + 1 + w, ny - 18, 4.4, skin)
  elseif mode == "beat" then                                   -- an arm goes up and down, with his sandal in it
    local w = sin(ph * 2.4) local ax, ay = nx + 14 + w * 5, ny + 4 - w * 17 limb(nx - 1, ny - 3, nx + 7, ny + 3 - w * 6, 5, skin) limb(nx + 7, ny + 3 - w * 6, ax, ay, 4.6, skin) limb(ax - 2, ay + 4 - w * 3, ax + 11, ay + 7 - w * 9, 4.4, tc(0x6B3F22)) limb(ax + 1, ay + 6 - w * 4, ax + 6, ay + 7 - w * 6, 1.8, tc(0xE8B93A)) limb(nx - 3, ny - 4, nx + 6, ny - 13 + w * 3, 5, skin)
  else limb(nx, ny - 3, nx - 2, 22, 4.8, skin) limb(nx - 2, 22, 3, 17, 4.4, skin) end
  local gx, gy = nx - 5, ny - 1 for i = 0, 3 do local w = mode == "run" and sin(ph * 2 - i) * 3 or 0 limb(gx - i * 6, gy - (mode == "run" and i or i * 5) + w, gx - 6 - i * 6 * (mode == "run" and 1 or .2), gy - (mode == "run" and i + 1 or i * 5 + 5) + w, 5, i % 2 == 0 and red or cream) end      -- a checked towel, the gamcha
  limb(nx - 4, ny + 1, nx + 4, ny + 1, 5.4, red) local qx, qy = nx + 3, ny + 11 local a, b = at(qx - 1, qy + 1.6) circle(a, b, 8 * k, hair) a, b = at(qx + 1.4, qy - .6) circle(a, b, 7 * k, skin) limb(qx - 7, qy + 4, qx + 6, qy + 5, 4.2, red) limb(qx - 5, qy + 5.4, qx + 4, qy + 6, 1.3, cream)
  a, b = at(qx + 5, qy + .8) circle(a, b, 1.5 * k, 0xFFFFFF) a, b = at(qx + 5.5, qy + .7) circle(a, b, .9 * k, hair) limb(qx + 2.4, qy + 3.4, qx + 7, qy + 2, 1.4, hair) limb(qx + 4, qy - 2.4, qx + 8, qy - 2.6, 1.9, hair)      -- eye, brow, moustache
  if mode ~= "ride" then a, b = at(qx + 5.6, qy - 5) circle(a, b, (mode == "run" and .8 + 2.4 * voiceL or 1.8 + sin(clock * 9)) * k, 0x5A1F1C) end
  return at(qx + 9, qy)
end
function wheel(x, y, k, a) local h, m = tc(0x20242C), tc(0xC9D0D6) ring(x, y, 11 * k, 2.2 * k, h) for i = 0, 2 do local c, s = cos(a + i * pi / 3) * 9 * k, sin(a + i * pi / 3) * 9 * k line(x - c, y - s, x + c, y + s, 1, m) end circle(x, y, 2 * k, m) end
function rickHood(x, y, k, a)                                  -- the painted hood and seat, turned by a
  local c, s = cos(a), sin(a) local function at(u, v) return x + (u * c - v * s) * k, y - (u * s + v * c) * k end local red, blue, gold, green, pink = tc(0xD8402F), tc(0x2459A6), tc(0xF2C230), tc(0x1F9E6E), tc(0xE75C8D)
  local p = { -20, 14, -21, 34, -11, 47, 6, 49, 16, 40 } local u, v = at(-6, 12) for i = 1, 7, 2 do local m, n = at(p[i], p[i + 1]) local o, q = at(p[i + 2], p[i + 3]) tri(u, v, m, n, o, q, i % 4 == 1 and tc(0x1B4A86) or tc(0x9E2F24)) end for i = 1, 7, 2 do local m, n = at(p[i], p[i + 1]) local o, q = at(p[i + 2], p[i + 3]) line(m, n, o, q, 7 * k, i % 4 == 1 and blue or red) line(m, n, o, q, 1.8 * k, gold) end
  local m, n = at(-18, 12) local o, q = at(10, 12) line(m, n, o, q, 13 * k, red) m, n = at(-17, 19) o, q = at(8, 19) line(m, n, o, q, 5 * k, blue) for i = 0, 3 do m, n = at(-15 + i * 8, 11) circle(m, n, 3.2 * k, i % 2 == 0 and gold or green) circle(m, n, 1.5 * k, pink) end
  for i = 0, 5 do m, n = at(-20 + i * 6, 5) line(m, n, m, n + 4 * k, 2 * k, i % 2 == 0 and gold or pink) end
end
function drawRick(b)
  local x, y, k = pj(b.x, hs(b.x), 2) if x < -110 or x > 910 then return end k = k * 1.32 local sl = -atan(slope(b.x)) local c, s = cos(sl), sin(sl) local function at(u, v) return x + (u * c - v * s) * k, y - (u * s + v * c) * k end local h = tc(0x2A2F38)
  line(x - 40 * k, y + 41 * k * s, x + 40 * k, y - 37 * k * s, 5 * k, 0x1B2550, .22) local m, n = at(-24, 13) wheel(m, n, k, b.ph) m, n = at(33, 13) wheel(m, n, k, b.ph) local a, d = at(-22, 13) local e, f = at(9, 11) line(a, d, e, f, 2.6 * k, h) m, n = at(6, 32) line(e, f, m, n, 2.6 * k, h) a, d = at(24, 35) line(e, f, a, d, 2.6 * k, h) line(m, n, a, d, 2.2 * k, h) e, f = at(33, 13) line(a, d, e, f, 2.6 * k, h) e, f = at(22, 41) line(a, d, e, f, 2.4 * k, h)
  m, n = at(-24, 13) rickHood(m, n, k, sl) m, n = at(8, 0) drawPuller(m, n, k * .98, b.ph * 1.2, "ride", sl)
end
function drawChase()
  for i = 1, #wreck do local w = wreck[i] local x, y, k = pj(w.x, w.y, 0) if x > -60 and x < 860 then k = k * 1.32 if w.k == 1 then wheel(x, y, k, w.a) elseif w.k == 2 then rickHood(x, y, k, w.a) else line(x - cos(w.a) * 15 * k, y - sin(w.a) * 15 * k, x + cos(w.a) * 15 * k, y + sin(w.a) * 15 * k, 3 * k, tc(w.c)) end end end
  local caught = dead > 0 and R.why == "caught"
  for n = 1, #chasers do local h = chasers[n] local x, y, k = pj(h.x, hs(h.x) - h.h - (h.lift or 0), h.z) if x > -80 and x < 880 then k = k * 1.3
    if h.h < 60 then line(x - 16 * k, y + h.h * ZOOM, x + 16 * k, y + h.h * ZOOM, 5 * k, 0x1B2550, .22) end
    local mode = caught and h.t > 0 and (h.there and "beat" or "run") or h.t > 0 and "run" or "tired" local mx, my = drawPuller(x, y, k, h.ph, mode, -atan(slope(h.x)) * .5, caught and h.x > R.x and -1 or 1)
    if mode == "run" and n <= 2 then                          -- the shout: rays that jump with the loudness of the voice
      local q = voiceL if q > .08 and n == 1 then for i = -2, 2 do local a = i * .36 + .1 + sin(clock * 23 + i) * .06 local c, s = cos(a), sin(a) line(mx + c * 8 * k, my - s * 8 * k, mx + c * (12 + 24 * q) * k, my - s * (12 + 24 * q) * k, 2.6 * k, i % 2 == 0 and 0xFFD65A or 0xFF6B4A) end end
      for i = 0, 2 do local t = (clock * 2.4 + i / 3) % 1 circle(mx - (17 + t * 13) * k, my - (17 + t * 15) * k, (2 + t * 4) * k, 0xFFFFFF, .5 - t * .5) end
    elseif mode == "tired" then for i = 0, 1 do local t = (clock * 1.4 + i / 2) % 1 circle(mx + (4 + t * 12) * k, my - t * 6 * k, (2 + t * 3) * k, 0xFFFFFF, .5 - t * .5) end end end end
end
-- The brawl: a cloud of dust, with hands, feet and stars flying out of it, like in an old cartoon
function drawBrawl()
  if not (dead > .35 and R.why == "caught") then return end
  local x, y, k = pj(R.x, hs(R.x) - 26, 0) local q = min(1, (dead - .35) * 4) * (dead > 3 and max(.35, 1 - (dead - 3) * 1.6) or 1)
  for i = 0, 11 do local a = i * .55 + clock * 5 local d = (20 + i * 11 % 17) * k * q circle(x + cos(a) * d * 1.35, y + sin(a * 1.3) * d * .8, (15 + sin(clock * 13 + i) * 4) * k * q, i % 3 == 0 and tc(0xD9CDB8) or i % 3 == 1 and tc(0xEFE6D4) or tc(0xC4B69C)) end
  if dead < 3.1 then
    for i = 0, 3 do local t = (clock * 2.6 + i * .27) % 1 local a = i * 1.9 + floor(clock * 2.6 + i * .27) * 2.3 local d = (22 + sin(t * pi) * 34) * k local u, v = x + cos(a) * d, y - abs(sin(a)) * d * .9 - 4 * k
      if i % 2 == 0 then line(x + cos(a) * 14 * k, y - abs(sin(a)) * 12 * k, u, v, 6.4 * k, tr(TEAL)) circle(u, v, 5.4 * k, tr(0x2B2622)) else line(x + cos(a) * 14 * k, y - abs(sin(a)) * 12 * k, u, v, 5.6 * k, tc(0x8A5637)) circle(u, v, 5.2 * k, tc(0x8A5637)) end end
    for i = 0, 4 do local t = (clock * 1.9 + i / 5) % 1 local a = i * 1.37 + floor(clock * 1.9 + i / 5) * 1.1 local u, v, z = x + cos(a) * (26 + t * 46) * k, y - (12 + abs(sin(a)) * (20 + t * 50)) * k, (9 - t * 6) * k for j = 0, 2 do local b = clock * 5 + j * pi / 3 line(u - cos(b) * z, v - sin(b) * z, u + cos(b) * z, v + sin(b) * z, 3 * k, 0xFFD65A, 1 - t * .7) end end
  else for i = 0, 2 do local a = clock * 4 + i * 2.1 local u, v = x + 20 * k + cos(a) * 17 * k, y - 8 * k + sin(a) * 5 * k for j = 0, 2 do local b = j * pi / 3 line(u - cos(b) * 5 * k, v - sin(b) * 5 * k, u + cos(b) * 5 * k, v + sin(b) * 5 * k, 2 * k, 0xFFD65A) end end end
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
function nearChasm(x) for i = 1, #chasms do local d = chasms[i].x0 - x if d > 0 and d < 1350 then return true end end return false end      -- nothing may block the run-up
function rolling(g)
  local r = R for i = #balls, 1, -1 do local b = balls[i] local d = b.x - r.x
    if d < 900 * pace then b.v = toward(b.v, nearChasm(b.x) and 0 or 150 * pace, g * 1.4) b.x = b.x + b.v * g b.a = b.a + b.v * g / 21 if g > 0 and rnd() < g * 14 and d < 700 then puff(b.x - 14, hs(b.x), 0, b.v * .3, -rnd(20, 90), 2.4) end end
    if dead == 0 and abs(d) < 25 * b.s and not r.rail and r.y > hs(b.x) - 34 * b.s then
      if power[3] > 0 or safe > 0 or auto then table.remove(balls, i) count("r") for _ = 1, 16 do puff(b.x, r.y - 16, 0, r.v + rnd(-90, 220), -rnd(60, 320), 4 + rnd() * 4) end snd(150, 50, 220, .9, .36) else table.remove(balls, i) for _ = 1, 16 do puff(b.x, r.y - 16, 0, rnd(-60, 320), -rnd(60, 320), 4 + rnd() * 4) end crash("ball") break end
    elseif d < -20 and not b.past then b.past = true if r.air then count("h") trick("Clean leap", 30) end end end
end
function drawBalls(id)
  for i = 1, #balls do local b = balls[i] local x, y, k = pj(b.x, hs(b.x) - 21 * b.s, 0) if x > -50 and x < 850 then k = k * b.s
    line(x - 20 * k, y + 21 * k, x + 20 * k, y + 21 * k, 5 * k, 0x1B2550, .22) local c, s = cos(b.a), sin(b.a)
    if id == 4 then local w, h = tc(0x9A6238), tc(0x3A3F48) circle(x, y, 21 * k, w) ring(x, y, 21 * k, 3 * k, h) for j = -1, 1 do local o = j * 9 * k line(x - c * 16 * k - s * o, y - s * 16 * k + c * o, x + c * 16 * k - s * o, y + s * 16 * k + c * o, 1.8 * k, tc(0x6F4425)) end circle(x + c * 9 * k, y + s * 9 * k, 2.6 * k, h)      -- a barrel
    else circle(x, y, 21 * k, tc(0xD5DEEC)) circle(x - 4 * k, y - 5 * k, 15.5 * k, tc(0xF7FAFF)) for j = 0, 2 do local a = b.a + j * 2.1 line(x + cos(a) * 5 * k, y + sin(a) * 5 * k, x + cos(a + .5) * 14 * k, y + sin(a + .5) * 14 * k, 2.6 * k, tc(0xAFC0D8)) end end end end
end
-- Aircraft. A jet or a mail plane meets you near the top of a big jump. Come close, and time slows down for the two of you
function airTraffic(g, dt)
  local r = R planeCd = planeCd - g
  if farPlane then farPlane[1] = farPlane[1] + farPlane[3] * dt if farPlane[1] > 1200 or farPlane[1] < -400 then farPlane = nil end elseif rnd() < dt * .09 then local d = rnd() < .5 and 1 or -1 farPlane = { d > 0 and -60 or 860, rnd(34, 96), d * rnd(34, 62), rnd() < .5 } end
  if r.air and r.leapt and not r.planned and dead == 0 and not r.fly then r.planned = true
    if planeCd <= 0 and r.vy < -520 and rnd() < .5 then                  -- where will he be at the top? Fly there
      local ta = -r.vy / GRAV * (power[2] > 0 and 1.6 or 1) local ax, ay = r.x + r.vx * ta, r.y + r.vy * ta * .5 local k = rnd(1, 3) local v = k == 1 and r.vx + 330 or k == 2 and r.vx + 620 or r.vx - 260
      planes[#planes + 1] = { x = ax - v * ta, y = ay - (k == 1 and 118 or 96) - rnd(0, 26), v = v, k = k, t = 0, ta = ta } planeCd = 9 if k == 2 then snd(90, 700, 900, .75, .3) else snd(70, 130, 1300, .35, .24) end end
  elseif not r.air then r.planned = false end
  for i = #planes, 1, -1 do local p = planes[i] p.t = p.t + g p.x = p.x + p.v * g local d = p.x - r.x
    if r.air and dead == 0 and not p.seen and abs(d) < 170 and abs(p.y - r.y + 40) < 175 then p.seen = true trick(p.k == 2 and "Jet fly-by!" or "Fly-by!", 150) count("P") snd(p.k == 2 and 1400 or 420, 90, 1100, .7, .3)
      if S.cine == 1 and not auto then cine.p = p if not cine.on then cine.on, cine.t, cine.c = true, 0, nil end end end
    if abs(d) > 1500 or p.t > p.ta + 5 then if cine.p == p then cine.p = nil end table.remove(planes, i) end end
end
function drawPlanes()
  for i = 1, #planes do local p = planes[i] local x, y, k = pj(p.x, p.y, 26) if x > -520 and x < 1100 then
    local w, g1, g2, red, blue, dark = tc(0xF7F9FC), tc(0xC9D3DF), tc(0x93A1B4), tc(0xD8402F), tc(0x2F5F96), tc(0x2A3444) local u = 1.05 * k local bob = sin(clock * 2 + i) * 2 * k y = y + bob
    if p.k == 1 then                                          -- the mail plane, with the stripes of an envelope
      for j = 1, 3 do line(x - 125 * u - j * 40, y + 4, x - 90 * u - j * 34, y + 4, 2, 0xFFFFFF, .5 - j * .13) end
      tri(x - 100 * u, y - 6 * u, x - 122 * u, y - 48 * u, x - 72 * u, y - 8 * u, red) tri(x - 100 * u, y - 6 * u, x - 116 * u, y - 48 * u, x - 98 * u, y - 48 * u, blue) line(x - 96 * u, y - 1 * u, x + 82 * u, y, 25 * u, w) line(x + 78 * u, y + 1.5 * u, x + 96 * u, y + 3 * u, 20 * u, w) line(x - 116 * u, y - 4 * u, x - 90 * u, y - 2 * u, 14 * u, w) line(x - 92 * u, y + 8 * u, x + 88 * u, y + 9 * u, 6 * u, g1)
      for j = 0, 7 do local a = x + (-86 + j * 21) * u line(a, y + 5 * u, a + 11 * u, y + 5 * u, 4 * u, j % 2 == 0 and red or blue) end for j = 0, 11 do circle(x + (-66 + j * 11.5) * u, y - 4.5 * u, 2.3 * u, dark) end line(x + 86 * u, y - 5 * u, x + 98 * u, y - 2 * u, 6 * u, dark)
      line(x + 12 * u, y + 7 * u, x - 34 * u, y + 40 * u, 11 * u, g1) line(x + 10 * u, y + 5 * u, x - 30 * u, y + 34 * u, 5 * u, w) line(x - 2 * u, y + 25 * u, x + 22 * u, y + 25 * u, 12 * u, red) circle(x + 23 * u, y + 25 * u, 5.4 * u, dark) line(x - 116 * u, y - 1 * u, x - 132 * u, y + 7 * u, 5 * u, g1) if clock % 1 < .12 then glow(x - 34 * u, y + 40 * u, 0xFF4B3A, .9) end
    elseif p.k == 2 then                                      -- the jet
      for j = 0, 5 do line(x - (92 + j * 74) * u, y + 5 * u, x - (166 + j * 74) * u, y + 5 * u, (5 + j * 1.4) * u, 0xFFFFFF, .62 - j * .1) end glow(x - 82 * u, y + 3 * u, 0xFF9A3D, 1, true) tri(x - 74 * u, y - 4 * u, x - (112 + sin(clock * 60) * 9) * u, y + 3 * u, x - 74 * u, y + 10 * u, 0xFFD98A)
      tri(x - 58 * u, y - 4 * u, x - 84 * u, y - 40 * u, x - 26 * u, y - 6 * u, g2) tri(x - 74 * u, y - 24 * u, x - 84 * u, y - 40 * u, x - 64 * u, y - 24 * u, red) tri(x - 78 * u, y - 7 * u, x + 92 * u, y + 5 * u, x - 78 * u, y + 13 * u, g1) line(x - 72 * u, y + 2 * u, x + 36 * u, y + 3 * u, 15 * u, g1) tri(x + 32 * u, y - 4 * u, x + 96 * u, y + 5 * u, x + 32 * u, y + 10 * u, g1) line(x + 12 * u, y - 6 * u, x + 38 * u, y - 3 * u, 9 * u, dark) line(x + 16 * u, y - 8 * u, x + 28 * u, y - 7 * u, 2 * u, 0xBFE4FF)
      tri(x + 20 * u, y + 6 * u, x - 72 * u, y + 34 * u, x - 56 * u, y + 7 * u, g2) line(x - 8 * u, y + 13 * u, x - 34 * u, y + 21 * u, 3 * u, red) line(x - 20 * u, y + 4 * u, x + 20 * u, y + 4.5 * u, 3 * u, blue)
    else                                                      -- an old biplane that pulls a banner
      local q = sin(clock * 5) * 3 line(x - 46 * u, y + 1 * u, x - 84 * u, y + 4 * u, 1.4, dark) for j = 0, 5 do local a, b = x - (84 + j * 24) * u, sin(clock * 6 - j * .8) * 4 * u line(a, y + 4 * u + b, a - 24 * u, y + 4 * u + sin(clock * 6 - (j + 1) * .8) * 4 * u, 21 * u, j % 2 == 0 and PAPER or (j % 4 == 1 and red or blue)) end
      line(x - 44 * u, y - 2 * u, x + 36 * u, y, 15 * u, red) line(x - 48 * u, y - 3 * u, x - 20 * u, y - 1 * u, 9 * u, red) tri(x - 42 * u, y - 4 * u, x - 56 * u, y - 26 * u, x - 30 * u, y - 6 * u, blue) line(x - 16 * u, y - 24 * u, x + 26 * u, y - 24 * u, 5 * u, w) line(x - 18 * u, y + 12 * u, x + 24 * u, y + 12 * u, 5 * u, w) for j = -1, 1, 2 do line(x + (4 + j * 14) * u, y - 24 * u, x + (3 + j * 14) * u, y + 12 * u, 1.8 * u, dark) end circle(x - 6 * u, y - 13 * u, 5.4 * u, tc(0xF2C9A8)) line(x - 10 * u, y - 16 * u, x - 2 * u, y - 17 * u, 5 * u, tc(0x6B4226)) circle(x + 40 * u, y, 6 * u, g2) line(x + 45 * u, y - (20 + q) * u, x + 45 * u, y + (20 + q) * u, 3 * u, dark, .45) ring(x + 8 * u, y + 24 * u, 6 * u, 2.6 * u, dark)
    end end end
end
-- One big moment in every place: northern lights, an avalanche, a monsoon, fireworks
fire, slide, event, evLeg, evAt = {}, nil, nil, -1, 0
EVENT = { "aurora", "avalanche", "monsoon", "fireworks", "fireworks" } EVENT[3], EVENT[4] = "fireworks", "monsoon"
EVSAY = { aurora = "Northern lights!", avalanche = "Avalanche! Go!", monsoon = "Monsoon!", fireworks = "Fireworks!" }
function startEvent(n)
  event = { n = n, t = n == "avalanche" and 11 or n == "monsoon" and 26 or 30 } say, sayT = EVSAY[n], 1.8 snd(262, 523, 400, 0, .2)
  if n == "avalanche" then slide = { gap = 420, v = 0 } elseif n == "monsoon" then weather, wamt, wleft = "storm", 0, 26 end
end
function events(g, dt)
  local r = R if auto then return end local m = metres() local leg = floor(m / PLACE_LEN)
  if leg ~= evLeg then evLeg, evAt = leg, leg * PLACE_LEN + rnd(230, 520) end
  if not event and evAt > 0 and m > evAt and dead == 0 and not r.air and pmix == 0 then evAt = -1 startEvent(EVENT[pa]) end
  local e = event if e then e.t = e.t - dt
    if (e.n == "aurora" or e.n == "fireworks") then if day < .76 then day = min(.76, day + dt * .075) elseif day > .9 and e.t > 3 then day = .9 end if weather ~= "clear" then wleft = min(wleft, 4) end
      if e.n == "fireworks" and day > .68 and e.t > 2 and #fire < (detail > 1 and 3 or 2) and rnd() < dt * 1.5 then fire[#fire + 1] = { x = rnd(250, 560), y = rnd(70, 190), t = -.7, c = ({ 0xFF6B4A, 0xFFD65A, 0x6FE3FF, 0xB48BFF, 0x7CF29A, 0xFF8AC2 })[rnd(6)], s = rnd() * 6, k = rnd(56, 88) } snd(300, 1500, 620, .15, .1) end end
    if e.t <= 0 then event = nil end end
  for i = #fire, 1, -1 do local f = fire[i] local b = f.t f.t = f.t + dt if b < 0 and f.t >= 0 then snd(120, 45, 420, .85, .26) snd(1900, 700, 380, .9, .07) end if f.t > 1.5 then table.remove(fire, i) end end
  local q = slide if q then                                    -- the snow comes down behind you. Ride!
    local v = r.air and max(r.vx, 500 * pace) or r.v
    if dead > 0 then q.gap = q.gap - dt * 420 if q.gap < -900 then slide = nil end
    elseif event and event.n == "avalanche" then q.gap = max(zen and 130 or 20, min(430, q.gap + ((v / pace - 455) * .3 - (q.gap > 260 and 60 or 14)) * g))
      if q.gap < 42 and not r.air and not r.rail and safe <= 0 then crash("buried") if dead == 0 then q.gap = 260 end end
    else if not q.done then q.done = true trick("Outran it!", 150) end q.gap = q.gap + dt * 260 if q.gap > 760 then slide = nil end end
    q.b = (q.b or 0) - dt if q.b <= 0 then q.b = .16 local n = max(0, 1 - max(0, q.gap) / 430) snd(rnd(48, 82), 34, 260, .95, .1 + n * .24) if dead == 0 then shake = max(shake, n * .22) end end end
end
function drawSlide()
  local q = slide if not q then return end local front = R.x - q.gap local fx = pj(front, hs(front), 0) if fx < -70 then return end
  local c = { tc(0xFFFFFF), tc(0xE3EDF8), tc(0xC3D5EA) }
  for i = 15, 0, -1 do local x = front - 20 - i % 8 * 44 - i // 8 * 30 if x > front - 420 then local u, v, k = pj(x, hs(x), i % 3 * 14 - 10) local z = (30 + i % 8 * 7 + sin(clock * 9 + i * 1.7) * 5) * k local y = v - (i // 8 * 46 + 16 + abs(sin(clock * 6 + i)) * 12) * k if u > -z and u - z < 800 then circle(u, y, z, c[3]) circle(u + z * .12, y - z * .14, z * .84, c[1 + i % 2]) end end end
  for i = 1, 7 do local t = (clock * 2.1 + i * .37) % 1 local x = front + t * 46 local u, v, k = pj(x, hs(x), 0) circle(u, v - (10 + sin(t * pi) * (26 + i * 9)) * k, (8 - t * 5) * k, c[1]) end
  draw(IM.fog, fx - 250, pj_y(front) - 92, c[1], .8)
end
function pj_y(x) local _, y = pj(x, hs(x), 0) return y end
function nightSky()                                            -- behind the mountains' edge: northern lights and fireworks
  local e = event if e and e.n == "aurora" and day > .68 and st ~= "menu" then local a = min(1, e.t * .4, (day - .68) * 14) * (weather == "clear" and 1 or 1 - wamt) for i = 0, 1 + detail // 2 do draw(IM.aurora, 60 + i * 215 + sin(clock * .23 + i * 2) * 44, 14 + i % 2 * 26 + sin(clock * .31 + i) * 9, i == 1 and mixc(0x59F0A8, 0xA070FF, .5 + .5 * sin(clock * .4)) or 0x59F0A8, a * (.72 + .28 * sin(clock * .9 + i * 2))) end end
  for i = 1, #fire do local f = fire[i] if f.t < 0 then local q = 1 + f.t / .7 local y = 330 + (f.y - 330) * ease(q) line(f.x, y + 20, f.x, y, 2.4, 0xFFE9B0, .8) else
    local q = 1 - (1 - min(1, f.t / 1.1)) ^ 3 local a = min(1, (1.5 - f.t) * 1.5) if f.t < .35 then draw(IM.glow, f.x - 56, f.y - 56, f.c, 1 - f.t * 2.6) end
    for j = 0, 15 do local b = f.s + j * pi / 8 local z = f.k * q * (j % 2 == 0 and 1 or .62) local u, v = f.x + cos(b) * z, f.y + sin(b) * z + f.t * f.t * 26 line(f.x + cos(b) * z * .72, f.y + sin(b) * z * .72 + f.t * f.t * 17, u, v, 2.6, j % 2 == 0 and f.c or 0xFFF3D0, a) if f.t > .7 and (j + floor(clock * 18)) % 3 == 0 then circle(u, v, 2, 0xFFFFFF, a) end end end end
end
CHASE = 10                                                    -- seconds he runs after you
function traffic(g, dt)
  local r = R
  for i = #ricks, 1, -1 do local b = ricks[i] local d = b.x - r.x
    if d < 760 then local stop = chasmAt(b.x + 160) or chasmAt(b.x + 60) b.v = toward(b.v, stop and 0 or 105, g * 2) b.x = b.x + b.v * g b.ph = b.ph + b.v * g / 14 end
    if not b.bell and d < 420 then b.bell = true snd(2100, 2100, 90, 0, .12) snd(2650, 2600, 140, 0, .08) end
    if d < 34 and d > -30 and dead == 0 and not r.rail and not r.fly and r.y > hs(b.x) - 62 then      -- smashed
      table.remove(ricks, i) local v = r.air and r.vx or r.v shake = .45 combo.n, combo.p = 0, 0 snd(170, 50, 260, .9, .4) snd(900, 300, 160, .5, .22)
      wreck = {} for j = 1, 9 do wreck[j] = { x = b.x + rnd(-26, 30), y = hs(b.x) - rnd(14, 54), vx = v * (.35 + rnd() * .6), vy = -rnd(160, 460), a = rnd() * 6, w = rnd(-11, 11), k = j < 4 and 1 or j == 4 and 2 or 3, c = ({ 0xD8402F, 0xF2C230, 0x2459A6, 0x1F9E6E, 0x2A2F38 })[j - 4] } end
      for j = 1, 18 do puff(b.x, r.y - 24, 0, v * .6 + rnd(-160, 240), -rnd(60, 380), 3 + rnd() * 3, ({ 0xD8402F, 0xF2C230, 0x3B6FB5, 0xE75C8D })[j % 4 + 1]) end
      if r.air then r.vx = r.vx * .86 r.vy = min(r.vy, -140) else r.v = r.v * .8 end
      if not auto then local on, back = chasing() if on == 0 then voiceStart() end local g0 = 205 if on > 0 then g0 = max(150, min(235, back + 42)) end if #chasers > 4 then table.remove(chasers, 1) end
        chasers[#chasers + 1] = { x = b.x - 40, h = 0, v = 0, t = CHASE, ph = rnd() * 6, gap = g0, z = on % 3 * 7 - 5, sway = rnd() * 6 } say, sayT = on == 0 and "Run!" or on + 1 .. " after you!", 1.5 count("R") end
    end
  end
  for i = #wreck, 1, -1 do local w = wreck[i] w.vy = w.vy + GRAV * g w.x, w.y, w.a = w.x + w.vx * g, w.y + w.vy * g, w.a + w.w * g local h = hs(w.x) - (w.k == 1 and 14 or w.k == 2 and 10 or 3) if w.y > h and not chasmAt(w.x) then w.y = h w.vy = -abs(w.vy) * .42 w.vx = w.vx * .72 w.w = w.w * .75 end if w.x < r.x - 700 or w.y > hs(w.x) + 700 then table.remove(wreck, i) end end
  local caught = dead > 0 and r.why == "caught"
  for n = #chasers, 1, -1 do local h = chasers[n] h.lift = max(rampLift(h.x), (h.lift or 0) - 420 * g)
    if h.t > 0 then local v = r.air and max(r.vx, 500 * pace) or r.v      -- in the air he keeps his lead
      if caught then                                          -- they gather round him
        local side = n % 2 == 0 and 1 or -1 local to = r.x + side * (34 + n // 2 * 26) h.v = (to - h.x) * 5 h.v = max(-420, min(520, h.v)) h.x = h.x + h.v * g h.there = abs(to - h.x) < 26 h.ph = h.ph + g * (h.there and 9 or 14) h.h = max(0, h.h - 500 * g)
      else
        -- they come closer all the time, faster when you are slow. Speed is the only way out
        h.t = h.t - g h.gap = max(24, min(270, h.gap + ((v / pace - 455) * .3 - CATCH) * g)) local to = r.x - h.gap - sin(clock * 1.7 + (h.sway or 0)) * 9 local want = v + (to - h.x) * 2.6 h.v = toward(h.v, max(60, min(1200, want)), g * 7) h.x = h.x + h.v * g h.ph = h.ph + g * (9 + h.v / 70)
        local c = chasmAt(h.x + 24) if c and not h.over then h.over, h.x0 = c, h.x end if h.over then local t = (h.x - h.x0) / (h.over.w + 50) h.h = 130 * sin(pi * min(1, max(0, t))) if t >= 1 then h.over, h.h = nil, 0 end else h.h = max(0, h.h - 400 * g) end
        if g > 0 and rnd() < g * 12 and h.h < 2 then puff(h.x - 8, hs(h.x), 0, h.v * .4, -rnd(20, 90), 2.4) end
        if h.gap < 46 and h.x > r.x - 80 and not r.air and not r.rail and dead == 0 and safe <= 0 then
          if zen then h.t = 0 r.v = r.v * .8 safe = 1 else crash("caught") if dead == 0 then for _, q in ipairs(chasers) do q.gap = max(q.gap, 190) end end end
        elseif h.t <= 0 and dead == 0 then trick("Escaped!", 80) snd(520, 1040, 220, 0, .24) if not r.air and not r.rail then coyote = .05 end end
      end
    else h.v = toward(h.v, 0, g * 3) h.x = h.x + h.v * g h.ph = h.ph + g * 2 h.h = max(0, h.h - 300 * g) if h.x < r.x - 760 then table.remove(chasers, n) end end
  end
  if caught and dead > .35 and dead < 3.1 then hit_ = (hit_ or 0) - dt if hit_ <= 0 then hit_ = .13 + rnd() * .12 shake = max(shake, .28) snd(rnd(110, 210), 60, 90, .75, .34) if rnd() < .4 then snd(rnd(700, 1300), 300, 70, .3, .16) end if (T.c or 0) > 0 and rnd() < .6 then T.c = T.c - 1 coinPop = 1 puff(r.x, r.y - 34, 0, rnd(-260, 260), -rnd(160, 380), 4, 0xFFC933) end end end
end
CATCH = 13                                                    -- how much closer they come every second when you ride at normal speed
function chasing() local n, near, far, left = 0, 999, 0, 0 for _, h in ipairs(chasers) do if h.t > 0 then n = n + 1 near = min(near, h.gap) far = max(far, h.gap) left = max(left, h.t) end end return n, far, near, left end
-- The voice. From hands OS 1.10 the board plays the recording itself, voice.mp3. An older board has only eight simple tones: for that one
-- the recording was taken apart, 30 times a second, into its five strongest pitches and its breath, and is sung again. The same table moves his mouth
VOICE_VOL = .15                                               -- how loud the recording is. 1 is as loud as it can be
VOICE_LOOP = 7.2                                              -- seconds until it starts again: 36 steps of the chase beat, so it always falls on a beat
function voiceOff() if RECORD and voiceOn then stopsound(RECORD) voiceOn = false end end
voiceT, voiceL, voiceGo = -1, 0, 0
VOICE_N, VOICE_TOP = 211, 1
function voiceStart() voiceOff() voiceT, voiceGo = 0, 0 beat, note = 0, -1 end
function voice(dt)
  if voiceT < 0 then voiceL = toward(voiceL, 0, dt * 9) return end
  if chasing() == 0 or dead > 0 then voiceT = -1 voiceOff() return end
  if RECORD then
    voiceT = voiceT + dt if voiceT >= VOICE_LOOP then voiceT = voiceT - VOICE_LOOP voiceOn = false end
    if not voiceOn then voiceOn = true if S.sound == 1 then playsound(RECORD, VOICE_VOL) end end
    local i, sum = floor(voiceT * 30), 0 if i < VOICE_N then for k = 1, 5 do local a = VOICE:byte(i * 11 + k * 2) a = ((a > 92 and a - 1 or a) - 35) / 90 sum = sum + a * a end end voiceL = toward(voiceL, min(1, sum * 1.15), min(1, dt * 22)) return
  end
  voiceT = voiceT + dt voiceGo = voiceGo - dt if voiceGo > dt * .5 then return end
  local hop = max(.0333, dt * floor(.0333 / dt + .5)) voiceGo = voiceGo + hop if voiceGo < 0 then voiceGo = hop end
  local i = floor(voiceT * 30) % (VOICE_N + 14) if i >= VOICE_N then voiceL = toward(voiceL, 0, .4) return end      -- it starts again after a short breath
  local p, sum = i * 11, 0 local ms = max(62, hop * 2100)
  for k = 1, 5 do local f, a = VOICE:byte(p + k * 2 - 1, p + k * 2) f, a = (f > 92 and f - 1 or f) - 35, ((a > 92 and a - 1 or a) - 35) / 90 a = a * a sum = sum + a f = f * 40 if a > .002 then f = max(1, floor(f * hop + .5)) / hop snd_(f, f, ms, 0, a * .4) end end
  local b = VOICE:byte(p + 11) b = ((b > 92 and b - 1 or b) - 35) / 90 if b > .03 then snd_(900, 900, ms, 1, b * .17) end
  voiceL = toward(voiceL, min(1, sum * 1.15), .55)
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
  chasms, rocks, rails, stamps, kites, boxes, trees = {}, {}, {}, {}, {}, {}, {} beasts, birds, nextBeast, nextBird, shake = {}, {}, 4200, 1500, 0 ricks, nextRick, wreck, chasers, balls, planes, planeCd, stage, pace, SP = {}, 3000, {}, {}, {}, {}, 5, 0, 1, 1 ramped, signs = false, {} fire, slide, event, evLeg, evAt, wet = {}, nil, nil, -1, 0, 0 auto_, zen_ = auto, zen
  last, treeAt, tail, nextBox, nextKite = "", -1400, -90, 3600, 2600
  seg(2000, .27) grow(0) startX = 0 R = newRider(0, hs(0)) R.v = 330
  T, combo, score, flow, boost, power, bits, trail, bn = {}, { n = 0, p = 0 }, 0, 0, 0, { 0, 0, 0 }, {}, {}, 0
  dead, over, wing, safe, hold, buffer, sayT, lastPlace = 0, nil, 0, 0, false, 0, 0, 0
  cine.on, cine.w, cine.t, cine.p = false, 0, 0, nil pa, pb, pmix = place, place, 0 shown = place sign = 3.5 spare = S.gear[5]
  cam.x, cam.y = 0, R.y - 20 weather, wleft, wamt = "clear", rnd(14, 24), 0 bow = 0 light() skyAt = 0
end
-- The goals of this ride hang in the sky behind him, one after the other. They drift by, and each letter flies off as he passes it
function hangGoals() local x = 500 for i, g in ipairs(goals) do if S.done[i] == 0 then local w = 0 for j = 1, #g.s do w = w + wide(g.s:sub(j, j), 28) end signs[#signs + 1] = { i = i, s = g.s, x = x, w = w } x = x + w + 150 end end end
function drawSigns()
  local r = R local rx = pj(r.x, r.y, 0)
  local function there(x) return max(0, min(1, (x - rx + 42) / 84)) end
  for n = #signs, 1, -1 do local q = signs[n] local x = rx + q.x - r.x * .5 local y = 170 + sin(clock * 1.3 + n * 2) * 5
    if x + q.w < rx - 60 then table.remove(signs, n)
    elseif x < 860 then
      local a = there(x - 26) if a > .15 then local z = a * a circle(x - 24, y + 18 - (1 - a) * 30, 15 * z, RED) if a > .7 then mid(q.i, x - 24, y + 18, 20, 0xFFFFFF) end end
      local g, u = goals[q.i], x for j = 1, #q.s do local ch = q.s:sub(j, j) local w = wide(ch, 28) if u > 800 then break end
        local e = there(u) if e > .02 and ch ~= " " then local dy = sin(clock * 2.2 + j * .45) * 1.8 - (1 - e) ^ 2 * 46 text(ch, u + 2, y + dy + 2, 28, 0x101B33, "left", e * .45) text(ch, u, y + dy, 28, 0xFFFFFF, "left", e) end u = u + w end
      local l = max(x, rx) if g and x + q.w > l + 8 then local f = min(1, goalNow(q.i) / g.n) rrect(l, y + 40, x + q.w - l, 5, 2, 0xFFFFFF, .4) local m = x + q.w * f if m > l + 5 then rrect(l, y + 40, m - l, 5, 2, 0xFFD65A) end end
    end end
end
function begin(z) zen = z auto = false toast = {} day = ({ .06, .14, .3, .46, .52 })[rnd(5)] world(S.place) st = "run" if not z then hangGoals() end snd(330, 660, 260, 0, .25) end
function leap(k)
  local r = R local q = r.rail local th = atan(q and (q.y1 - q.y0) / (q.x1 - q.x0) or slope(r.x)) local j = JUMP * RIDERS[1].jump * (k or 1) r.offRamp = false
  if q and q.kind == "ramp" then local t = (r.x - q.x0) / (q.x1 - q.x0) th = atan((q.y1 - q.y0 + q.sag * 4 * (1 - 2 * t)) / (q.x1 - q.x0)) j = j * (1 + t * .12) r.offRamp = true if t > .55 then trick("Super ramp!", 60) end end      -- a tap near the lip throws him highest
  if r.air then r.vy = min(r.vy, 0) - j else r.vx, r.vy = r.v * cos(th) + j * max(0, sin(th)) * .35, r.v * sin(th) - j * cos(th) end
  r.air, r.rail, r.leapt, r.rot, r.flips, r.cv, r.offRail, r.t = true, nil, true, 0, 0, -5, q and q.kind ~= "ramp" or false, 0 coyote = 0 buffer = 0
  for _ = 1, 6 do puff(r.x - 14, r.y, r.z, r.vx * .5 + rnd(-60, 40), -rnd(30, 150), 2 + rnd() * 2.4) end snd(260, 520, 130, .15, .22)
end
function crash(why)
  local r = R if dead > 0 or safe > 0 then return end
  if spare > 0 and not auto and not zen and why ~= "fell" then spare = spare - 1 safe = 1.6 tell("Spare board used") r.A = -atan(slope(r.x)) r.w = 0 combo.n, combo.p = 0, 0 snd(300, 500, 200, .4, .3) return end
  dead = .01 r.why = why combo.n, combo.p = 0, 0 cine.on = false wing = 0 r.fly = false r.rail = nil hold = false shake = .5
  if why == "caught" then r.v = min(r.v, 300) r.air = false r.tum, r.lie = 0, true r.bx = nil hit_ = 0 voiceOff() snd(420, 140, 320, .4, .3) return end
  if why ~= "fell" then r.vx = max(r.vx * .8, r.v * .7, 200) r.air = true r.vy = -330 r.tum = 0 r.bx, r.by, r.bvx, r.bvy, r.ba = r.x, r.y - 8, r.vx * 1.25, -430, r.A
    for _ = 1, 26 do puff(r.x, r.y - 6, r.z + rnd(-14, 14), rnd(-120, 320), -rnd(40, 340), 3 + rnd() * 5) end snd(190, 50, 340, .8, .45) else snd(700, 90, 900, .1, .3) end
end
function landed(sl)
  local r = R local a = -atan(sl) local off = abs(wrap(r.A - a)) local easy = r.fly or auto or zen or power[2] > 0
  local impact = max(0, r.vy * cos(a) + r.vx * sin(a)) local flips, long = r.flips, r.t r.fly = false wing = 0
  if off > STRICT and not easy then r.air = false r.v = r.vx crash(off > 2 and "head" or "slip") if dead > 0 then return end end
  local c, s = cos(-a), sin(-a) r.v = max(220, r.vx * c + r.vy * s) r.air, r.leapt = false, false r.w = 0 r.A = a + wrap(r.A - a) * .4 r.cv = r.cv + min(11, impact * .017)
  -- touching down clean after a big jump gives a boost. More time in the air and more backflips make it stronger
  if off < STRICT * .62 and (long > BIG or flips > 0 or r.over) and not r.offRail then
    local p = 1 + max(0, long - BIG) * .9 + flips * .45 boost = min(3, max(boost, p)) r.v = r.v + min(230, 90 + p * 45) burst_ = 1 say, sayT = p > 1.7 and "Mega boost!" or "Boost!", 1.3
    snd(180, 1100, 420, .3, .38) snd(90, 60, 260, .8, .3)
    for i = 1, 22 do puff(r.x + rnd(-14, 14), r.y, r.z + rnd(-16, 16), (i % 2 == 0 and 1 or -1) * rnd(80, 420) + r.v * .5, -rnd(40, 260), 3 + rnd() * 4, i % 3 == 0 and 0xFFE08A or nil) end
  elseif off > STRICT * .75 and not easy then r.v = r.v * .78 say, sayT = "Shaky landing", 1 end
  if flips > 0 then if off < .3 then best("p", (T.p or 0) + 1) combo.p = combo.p + 15 tell("Perfect landing") end count("f", flips) best("F", flips) if r.offRail then count("j") end if r.over then count("X") end end
  if r.over then count("x") r.over = false end
  if long > BIG * .85 or impact > 420 then shake = max(shake, min(1, .42 + max(0, long - BIG) * .3 + impact / 2600)) snd(70, 38, 300, .5, .34) for i = 1, 8 do puff(r.x + rnd(-40, 60), r.y, r.z + rnd(-20, 40), (i % 2 * 2 - 1) * rnd(120, 360) + r.v * .5, -rnd(30, 150), 3 + rnd() * 4) end end
  if r.offRamp then if flips > 0 then combo.p = combo.p + 50 * flips tell(flips > 1 and "Ramp stunt x" .. flips or "Ramp stunt") end r.offRamp = false end
  r.flips, r.t = 0, 0
  for _ = 1, min(16, 3 + floor(impact / 40)) do puff(r.x + rnd(-10, 14), r.y, r.z + rnd(-12, 12), r.v * .6 + rnd(-90, 120), -rnd(20, 60 + floor(impact * .3)), 2 + rnd() * 3.8) end
  snd(150, 80, 110, .7, min(.35, .08 + impact / 1600)) coyote = .09
end
function step(dt)                                        -- physics, 100 or more times a second
  local r, L = R, RIDERS[1] local rush = power[3] > 0
  if dead > 0 and r.why == "caught" then r.v = toward(r.v, 0, dt * 4.5) r.x = r.x + r.v * dt r.y = hs(r.x) r.A = -atan(slope(r.x)) return end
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
        r.cv = r.cv + 3 if q.kind ~= "ramp" then trick(q.kind == "wire" and "Wire ride" or "Roof ride", 25) end snd(900, 1300, 90, .2, .2) return end end end end
    local c = chasmAt(r.x) local h = hs(r.x)
    if c then if dead == 0 and r.y > h + 26 then crash("fell") end
    elseif r.y >= h then
      if dead > 0 then if r.why ~= "fell" then if r.vy > 90 and dead > .1 then shake = .2 snd(130, 60, 120, .8, .25) for _ = 1, 7 do puff(r.x, h, r.z, r.vx * .5 + rnd(-90, 90), -rnd(40, 200), 3 + rnd() * 3) end end r.y = h r.vy = r.vy > 90 and -r.vy * .36 or 0 r.vx = r.vx * (r.lie and .955 or .9) if dead > .75 then r.lie = true r.vy = 0 end if rnd() < .4 and r.vx > 60 then puff(r.x, r.y, r.z, r.vx * .6, -rnd(20, 120), 3) end end
      elseif r.y > h + 26 and chasmAt(ox) then crash("fell") else r.y = h landed(slope(r.x)) end
    end
  else
    local sl if r.rail then local q = r.rail sl = (q.y1 - q.y0) / (q.x1 - q.x0) + q.sag * 4 * (1 - 2 * (r.x - q.x0) / (q.x1 - q.x0)) / (q.x1 - q.x0) else sl = slope(r.x) end
    local th = atan(sl) local c, s = cos(th), sin(th)
    local a = GRAV * s - (r.rail and .008 or FRICTION) * GRAV * c - DRAG / (L.speed * L.speed * pace * pace) * r.v * r.v
    if boost > 0 then a = a + 330 end if rush then a = a + 230 end if r.rail then a = a + 70 * (L.rail or 1) end if r.v < 330 * pace then a = a + 300 * pace end for i = 1, #chasms do local q = chasms[i].x0 - r.x if q > 0 and q < 640 * pace and r.v < 475 * pace then a = a + 660 * pace end end      -- the run-up to a chasm always gives enough speed to clear it
    if r.rail and r.rail.kind == "ramp" then a = max(a, r.v < 470 * pace and 380 or 0) end      -- a ramp never slows him down
    r.v = r.v + a * dt local d = r.v * dt r.x = r.x + d * c local want = -th
    if r.rail then
      local q = r.rail if q.kind ~= "ramp" then count("g", d / 32) combo.p = combo.p + d / 32 * 1.5 end if rnd() < dt * 30 then puff(r.x - 6, r.y, 0, r.v * .5 + rnd(-40, 40), -rnd(20, 110), 1.6, 0xFFD36B) end
      if r.x >= q.x1 and q.kind == "ramp" then                 -- the lip throws him into the sky
        r.rail, r.air, r.leapt, r.rot, r.flips, r.offRail, r.offRamp, r.t = nil, true, true, 0, 0, false, true, 0 r.vx, r.vy = r.v * c, r.v * s - JUMP * .75 r.cv = -6 coyote = 0 buffer = 0 count("a", 0) trick("Ramp!", 30) snd(240, 900, 320, .25, .3)
        for i = 1, 12 do puff(r.x - 10, r.y, r.z + rnd(-20, 20), r.vx * .4 + rnd(-80, 80), -rnd(60, 260), 2 + rnd() * 3) end
      elseif r.x >= q.x1 then r.rail, r.air, r.leapt, r.rot, r.flips, r.offRail = nil, true, false, 0, 0, true r.vx, r.vy = r.v * c, r.v * s coyote = .1 else r.y = railY(q, r.x) end
    else
      local gap = chasmAt(r.x)
      -- the snow falls away faster than the rider can fall: into the air
      if gap or (slope(r.x + 10) - slope(r.x - 10)) / 20 * r.v * r.v * c * c > GRAV * 1.12 then r.air, r.leapt, r.rot, r.flips, r.offRail = true, false, 0, 0, false r.vx, r.vy = r.v * c, r.v * s coyote = .1 if gap then r.y = gap.y end
      else r.y = hs(r.x) if coyote <= 0 then bank() end for i = 1, #rails do local q = rails[i] if q.kind == "ramp" and r.x >= q.x0 and r.x < q.x0 + 48 then r.rail = q r.y = railY(q, r.x) snd(120, 260, 260, .5, .2) break end end end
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
  pa, pb = z, z % 5 + 1 pmix = f > .94 and ease((f - .94) * 16.6) or 0
  if n > lastPlace then lastPlace = n sign = 3.5 shown = z snd(392, 784, 400, 0, .2) end best("v", n + 1)
  local k = PLACES[z].key T[k] = T[k] or 0 return k
end
function pilot()                                         -- rides by itself behind the menu
  local r = R if r.air then local t, y, vy, x = 0, r.y, r.vy, r.x while t < 1.6 and y < hs(x) do t = t + .06 vy = vy + GRAV * .06 y = y + vy * .06 x = x + r.vx * .06 end hold = (r.spun and r.rot < 4.9 and r.rot > .4) or (not r.spun and t > 1.2 and r.leapt) holdT = 1
  else hold = false r.spun = false for i = 1, #rocks do local d = rocks[i].x - r.x if d > 0 and d < r.v * .5 then leap() return end end for i = 1, #chasms do local d = chasms[i].x0 - r.x if d > 0 and d < r.v * .05 then leap() return end end for i = 1, #rails do local d = rails[i].x0 - r.x if rails[i].kind ~= "ramp" and d > 0 and d < r.v * .5 and not r.rail then leap() return end end end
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
  -- the close-up: time slows down, the camera goes in on the rider, then everything goes back
  local slow = 1
  if cine.on then
    cine.t = cine.t + dt local c, p = cine.c, cine.p if p and abs(p.x - r.x) > 330 then p, cine.p = nil, nil end
    if not r.air or r.fly or dead > 0 or cine.t > 3 or r.vy > 330 or (not p and (not c or r.x > c.x0 + c.w * .56 or r.vy > 260 or cine.t > 2.6)) then cine.on = false end
  elseif S.cine == 1 and r.air and r.leapt and dead == 0 and not r.fly and r.vy < 60 then
    for i = 1, #chasms do local c = chasms[i] if not c.seen and r.x > c.x0 - 30 and r.x < c.x0 + c.w * .4 then c.seen = true cine.on, cine.t, cine.c, cine.gap, cine.p = true, 0, c, c.w / 32, nil snd(420, 120, 700, .1, .22) end end
  end
  cine.w = cine.on and min(1, cine.w + dt * 2.8) or max(0, cine.w - dt * 2.8) slow = 1 + (SLOW - 1) * ease(cine.w)
  if auto then pilot() end
  local g = dt * slow
  if hold then holdT = holdT + g end buffer = buffer - g boost = max(0, boost - g) safe = max(0, safe - g) if not r.fly then flow = max(0, flow - g * .006) end
  for i = 1, 3 do power[i] = max(0, power[i] - g) end
  if g > 0 then local n = max(1, math.ceil(g * 90)) for _ = 1, n do step(g / n) end end
  for i = 1, #chasms do local c = chasms[i] if r.air and r.x > c.x0 and r.x < c.x1 then r.over = true end end
  grow(r.x) cloth(r, g) herd(g) traffic(g, dt) rolling(g) airTraffic(g, dt) events(g, dt) shake = max(0, shake - dt * (.5 + shake * 1.6))
  if not auto and not zen then local m = metres() pace = paceAt(m) if dead == 0 and STAGE[stage + 1] and m >= STAGE[stage + 1] then stage = stage + 1 say, sayT = "Stage " .. stage + 1 .. ": faster!", 1.8 snd(392, 784, 260, 0, .24) snd(587, 1174, 380, 0, .18) end else pace = 1 end
  coinPop = max(0, coinPop - dt * 4) burst_ = max(0, burst_ - dt * 2.2)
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
    elseif dead > (r.why == "caught" and 3.9 or r.why == "buried" and 2.4 or 1.7) then finishRun() end
  end
  sky(dt * (.25 + .75 * slow)) sign = max(0, sign - dt) sayT = max(0, sayT - dt)
end

-- 12. SOUND OF THE PLACE --------------------------------------------
local beat, note = 0, 0
DRIVE = { 0, 0, 12, 0, 3, 0, 12, 10, 0, 0, 12, 0, 5, 3, 0, -2 }
function music(dt)
  voice(dt)
  if chasing() > 0 and dead == 0 then                          -- the chase: a running bass and a drum, counted from the moment the voice begins
    beat = beat - dt if beat > 0 then return end beat = max(0, beat + .2) note = note + 1 local n = note % 16 local f = PLACES[pa].root / 2 * 2 ^ (DRIVE[n + 1] / 12) local d = 1.6 - .15 * voiceL
    snd_(f, f, 330, 0, .12 * d) if n % 4 == 0 then snd_(150, 45, 170, .25, .28 * d) elseif n % 4 == 2 then snd_(300, 190, 120, .7, .2 * d) elseif n % 8 == 7 then snd_(420, 260, 90, .5, .13 * d) end return
  end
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
  local n = floor((22 + detail * 12) * wamt) local w = cine.w
  local vx, vy = -R.v * .55, 130 if weather == "blizzard" then vx, vy = -900, 210 elseif weather ~= "snow" then vx, vy = -R.v * .7, 820 n = floor(n * .8) end
  local k = dt * (1 - .8 * w) local rain = weather == "rain" or weather == "storm"
  for i = 1, n do local f = fall[i] f[1] = (f[1] + vx * f[3] * k) % 800 f[2] = (f[2] + vy * f[3] * k) % 480
    if rain then line(f[1], f[2], f[1] - vx * .018, f[2] - 15 * f[3], 1.4, 0xDCE8F5, .5) if event and event.n == "monsoon" then local u, v = (f[1] + 311) % 800, (f[2] + 190) % 480 line(u, v, u - vx * .026, v - 22 * f[3], 1.8, 0xDCE8F5, .42) end elseif weather == "blizzard" then line(f[1], f[2], f[1] + 17 * f[3], f[2] - 4, 2.2 * f[3], 0xFFFFFF, .75) else circle(f[1], f[2], 2.3 * f[3] * (1 + w), 0xFFFFFF, .85) end end
end
function coinAt(x, y, k, i)                                    -- a coin that turns, with light on its edge
  local t = abs(cos(clock * 3.1 + i * .5)) local w, h = max(2.2, 9.5 * k * t), 9.5 * k
  if k < 1.6 then circle(x, y, 15 * k, 0xFFD65A, .2) end rrect(x - w - 1.6 * k, y - h, w * 2 + 1.6 * k, h * 2, w, 0xA8690F) rrect(x - w, y - h, w * 2, h * 2, w, 0xFFC933) if t > .35 then rrect(x - w * .64, y - h * .64, w * 1.28, h * 1.28, w * .64, 0xE79E1B) rect(x - w * .16, y - h * .36, w * .32, h * .72, 0xFFE9A0) end line(x - w * .5, y - h * .62, x + w * .1, y - h * .8, 1.4 * k, 0xFFF7D8)
end
function instances(a, b)                                       -- small things all over the slope. None of them is stored: the number of a place decides what grows there
  if detail == 0 then return end local id = pmix < .5 and pa or pb local g1, g2, sh = tc(id == 4 and 0x4C8B3F or 0x8C8F86), tc(id == 4 and 0x7DB54E or 0xB9B3A2), mixc(col.top, col.face, .6)
  for i = floor(a / 58), floor(b / 58), 3 - detail do local h = (i * 40503 + 977) % 65536 local t = h // 64 % 8 local x = i * 58 + h % 41 if (t < 5 or id ~= 4 or t == 7) and (t < 5 or sin(clock * 3 + h) > .4) and not chasmAt(x) and not chasmAt(x + 30) and not chasmAt(x - 30) then
    local sx, sy, k = pj(x, hs(x), h % 70 - 18)
    if sx > -40 and sx < 840 and sy < 490 then
      if t < 2 then for j = -1, 1 do line(sx + j * 2 * k, sy + k, sx + j * 5 * k, sy - (7 + h % 5) * k, 1.6 * k, j == 0 and g2 or g1) end
      elseif t < 4 then local sl = slope(x) * 24 * k line(sx - 24 * k, sy - sl, sx + 24 * k, sy + sl, 2.6 * k, sh, .8)
      elseif t == 4 then circle(sx, sy - 2 * k, 4 * k, g1) circle(sx - k, sy - 3 * k, 2.4 * k, g2)
      elseif id ~= 4 or t == 7 then local q = sin(clock * 3 + h) if q > .4 then local w = 4 * k * q line(sx - w, sy, sx + w, sy, 1.2, 0xFFFFFF) line(sx, sy - w, sx, sy + w, 1.2, 0xFFFFFF) end end
    end end end
end
function scene(dt)
  glows = 0 local r = R edge(FT, ZF) edge(BT, ZB) backdrop() if signs[1] and st ~= "menu" and cine.w < .1 then drawSigns() end ground()
  local a, b = CX - 400 / ZOOM - 60, CX + 640 / ZOOM + 60 instances(a, b)
  if shK > .03 then for i = 1, #trees do local t = trees[i] if t.x > a and t.x < b + 160 then shadow(t.x, t.z, 58 * t.s, 15 * t.s) end end for i = 1, #rocks do local t = rocks[i] if not t.gone and t.x > a and t.x < b then shadow(t.x, 0, 26 * t.s, 24 * t.s) end end
    for i = 1, #beasts do local t = beasts[i] if t.x > a and t.x < b then shadow(t.x, t.z or 0, 30, 17) end end for i = 1, #ricks do local t = ricks[i] if t.x > a and t.x < b then shadow(t.x, 0, 58, 40) end end for i = 1, #rails do local q = rails[i] if q.kind == "ramp" and q.x1 > a and q.x0 < b then shadow(q.x1, 10, 80, 46) end end end
  if wet > .1 then puddles(a, b) end
  for i = 1, #trees do local t = trees[i] if t.x > a and t.x < b then local x, y, k = pj(t.x, hs(t.x), t.z) if x > -60 and x < 860 and k < 6 then local f = TREE[pmix < .5 and pa or pb] if sunK > .2 and detail > 1 then rim(f, x, y, k * t.s, t.k) end f(x, y + 2, k * t.s, t.k) end end end
  for i = 1, #chasms do local c = chasms[i] for s = 0, 2 do local q = c.x0 - 30 - s * 170 local x, y, k = pj(q, hs(q), 40) if x > -40 and x < 840 then line(x, y, x, y - 46 * k, 3 * k, tc(0x2F3440)) local on = (clock * 2.4 + s * .33) % 1 < .5 if on then glow(x, y - 50 * k, 0xFF4B3A, .8) end circle(x, y - 50 * k, 5 * k, on and 0xFF8A70 or tc(0x9C2C22)) end end end      -- red lights warn of a chasm
  for i = 1, #rails do drawRail(rails[i], pmix < .5 and pa or pb) end
  local px, py for i = 1, #trail do local t = trail[i] if t[2] then local x, y, k = pj(t[1], hs(t[1]), t[2]) if px and x > -30 then line(px, py, x, y, 4.5 * k * (.4 + i / #trail * .6), col.face) end px, py = x, y else px = nil end end
  for i = 1, #rocks do local t = rocks[i] if not t.gone and t.x > a and t.x < b then local x, y, k = pj(t.x, hs(t.x), 0) if x > -40 and x < 840 then local f = ROCK[pmix < .5 and pa or pb] if sunK > .2 and detail > 0 then rim(f, x, y, k * t.s) end f(x, y + 2, k * t.s) end end end
  for i = 1, #stamps do local s = stamps[i] if s[1] > a and s[1] < b then local x, y, k = pj(s[1], s[2] + sin(clock * 3 + s[1] * .02) * 2, 0) if x > -20 and x < 820 and y > -20 and y < 490 then coinAt(x, y, k, (s[1] // 34) | 0) end end end
  for i = 1, #kites do local q = kites[i] local x, y, k = pj(q.x, q.y + sin(clock * 2 + q.p) * 5, 0) if x > -60 and x < 850 then local c = tc(q.c) tri(x - 13 * k, y, x, y - 18 * k, x + 13 * k, y, c) tri(x - 13 * k, y, x, y + 22 * k, x + 13 * k, y, mixc(c, 0xFFFFFF, .25)) local u, v = x, y + 22 * k for j = 1, 4 do local m, n = x - j * 7 * k, y + (22 + j * 5 + sin(clock * 6 + j) * 3) * k line(u, v, m, n, 1.8 * k, c) u, v = m, n end end end
  for i = 1, #boxes do local q = boxes[i] local x, y, k = pj(q.x, q.y + sin(clock * 2) * 4, 0) if x > -60 and x < 850 then local c = GEAR[q.k + 1].c circle(x, y - 24 * k, 17 * k, c) circle(x - 5 * k, y - 29 * k, 6 * k, 0xFFFFFF, .3) for s = -1, 1, 2 do line(x + s * 11 * k, y - 12 * k, x + s * 6 * k, y + 4 * k, 1.4 * k, PAPER) end rrect(x - 9 * k, y + 3 * k, 18 * k, 14 * k, 2 * k, 0xC89A62) rect(x - 1.5 * k, y + 3 * k, 3 * k, 14 * k, c) end end
  cliffs() local id = pmix < .5 and pa or pb for i = 1, #beasts do drawBeast(beasts[i], id) end drawBalls(id) for i = 1, #ricks do drawRick(ricks[i]) end drawChase() if slide and dead == 0 then drawSlide() end drawBirds()
  drawPlanes()
  -- a soft shadow, the rider, and flying snow
  if not (r.why == "fell" and dead > .9) then
    if shK > .03 and not chasmAt(r.x) then local h = max(0, hs(r.x) - r.y) shadow(r.x + shX * h, max(ZF + 4, r.z + shZ * h), 62, 22, max(.25, 1 - h / 420)) end
    if wet > .15 and not r.air and not r.rail and dead == 0 then local x, y, k = pj(r.x, r.y, r.z) for i = 0, 4 do local q = x - 15 * k + i * 7 * k + sin(clock * 9 + i * 2) * 1.5 line(q, y + 7 * k, q, y + (19 + i * 7 % 13) * k, 5 * k, tr(({ 0x1E2B3C, TEAL, 0xE8B93A, 0xD9662B, 0x1E2B3C })[i + 1]), .24 * wet) end end
    if not chasmAt(r.x) then local gy_ = hs(r.x) - rampLift(r.x) local x, y, k = pj(r.x, gy_, r.z) local h = max(0, gy_ - r.y) local s = max(.2, 1 - h / 260) local sl = slope(r.x) line(x - 20 * k * s, y - 20 * k * s * sl, x + 20 * k * s, y + 20 * k * s * sl, 6 * k * s, 0x1B2550, .24 * s) end
    if (power[3] > 0 or boost > 0) and cine.w < .3 and dead == 0 then                -- the boost: fire on the snow behind the board, wind, and a ring where he touched down
      local ice, p = power[3] > 0, min(1, max(boost, power[3])) local x, y = pj(r.x, r.y, 0) glow(x - 24, y - 12, ice and 0x7FE3FF or 0xFFB347, .95 * p, boost > .8)
      if not r.air then local px, py = x - 12, y - 3 for i = 1, 6 do local q = r.x - 14 - i * 24 local a, b = pj(q, (r.rail and r.y or hs(q)) - 4, 0) b = b + sin(clock * 40 + i * 2) * i * .7 line(px, py, a, b, (15 - i * 2) * p, ice and (i < 3 and 0xE6FBFF or 0x7FD8F5) or (i < 3 and 0xFFF0B0 or i < 5 and 0xFFB23E or 0xF0702E), 1 - i * .13) px, py = a, b end end
      for i = 1, 8 do local h = (i * 97 + clock * 1700) % 860 line(820 - h, 60 + i * 47 % 330, 820 - h - 90 * p, 60 + i * 47 % 330 - 14, 2, 0xFFFFFF, .4 * p) end
    end
    if burst_ > 0 then local x, y, k = pj(r.x - (1 - burst_) * 120, hs(r.x - (1 - burst_) * 120), 0) ring(x, y - 6, (20 + (1 - burst_) * 95) * k, 7 * burst_ * k, 0xFFF3C4, burst_ * .8) end
    if (power[2] > 0 or power[1] > 0) and ZOOM < 1.1 then local x, y, k = pj(r.x, r.y - 26, 0) ring(x, y - 12, 62 * k, 2.4 * k, power[1] > 0 and 0x7FB6EE or 0xC9AEEB, .7) end
    if ZOOM > .87 and dead == 0 and not r.fly then drawClose(r) else drawRider(r) end
  end
  drawBrawl() if dead > 0 or not slide then drawSlide() end
  for i = 1, bn do local q = bits[i] local x, y, k = pj(q[1], q[2], q[3]) if x > -10 and x < 810 and y < 480 then circle(x, y, q[7] * k * (.4 + q[6] * .6), q[8] and q[8] or col.top, q[6]) end end
  wisps(3) nearBy() weatherOver(dt)
end
function follow(dt)                                            -- where the camera wants to be
  local r, w = R, ease(cine.w)
  local h = max(-40, hs(r.x) - r.y) local lookY = r.y - 34 + min(96, h * .32) if r.why == "fell" and dead > 0 then lookY = cam.y end
  cam.y = toward(cam.y, lookY, dt * (r.air and 9 or 16)) cam.ox = toward(cam.ox, st == "menu" and 400 or 250 - (pace - 1) * 170 + min(70, boost * 45), dt * 2.6)
  -- slow motion: the same view goes in on the rider and a little round him, then back out
  cam.yaw, cam.pitch = w * .34, .24 - w * .06 if w < .001 then cam.yaw = 0 end
  local jx, jy = 0, 0 if shake > 0 then jx, jy = (sin(clock * 71) + sin(clock * 113) * .5) * shake * 13, (cos(clock * 83) + cos(clock * 47) * .7) * shake * 15 end
  -- with an aircraft near, both are in the picture
  local p, ox_, oy_ = cine.p, 0, 0 if p and w > 0 then ox_, oy_ = max(-90, min(90, (p.x - r.x) * .45)), max(-62, min(0, (p.y - r.y + 36) * .5)) end cam.px, cam.py = toward(cam.px or 0, ox_, dt * 4), toward(cam.py or 0, oy_, dt * 4)
  aim(r.x + cam.px * w, cam.y + (r.y - 36 + cam.py - cam.y) * w, .85 * (CLOSE / .85) ^ w, cam.yaw, cam.pitch, cam.ox + (360 - cam.ox) * w + jx, 300 + (190 - 300) * w + jy - (cam.py < 0 and cam.py * 1.15 * w or 0))
end

-- 14. SCREENS -------------------------------------------------------
WID = {}
function wide(c, size) local k = size * 1000 + c:byte() local w = WID[k] if not w then w = textw(c, size) WID[k] = w end return w end
function spring(t) if t <= 0 then return 0 elseif t >= 1 then return 1 end local u = t - 1 return 1 + 2.7 * u * u * u + 1.7 * u * u end      -- goes a little too far, then settles
-- moving letters. t: seconds since it began, out: seconds until it leaves. Every letter comes a moment after the one before
function kinetic(s, x, y, size, c, t, out, style, al)
  local w, n = 0, #s for i = 1, n do w = w + wide(s:sub(i, i), size) end x = al == "left" and x or x - w / 2
  for i = 1, n do local ch = s:sub(i, i) local q = wide(ch, size) local e = spring((t - i * .028) * 3.4) local a = min(1, max(0, (t - i * .028) * 7)) local dy = 0
    if out and out < .3 then local f = 1 - max(0, min(1, (out - (n - i) * .008) / .22)) a = a * (1 - f) dy = -f * 22 end
    if style == "drop" then dy = dy - (1 - e) * 70 elseif style == "rise" then dy = dy + (1 - e) * 34 elseif style == "slam" then dy = dy + (1 - e) * (i % 2 == 0 and 40 or -40) else dy = dy + sin(clock * 2.6 + i * .5) * 2.5 - (1 - e) * 60 end
    if a > .02 and ch ~= " " then if detail > 0 then text(ch, x + 2, y + dy + 3, size, 0x101B33, "left", a * .4) end text(ch, x, y + dy, size, c, "left", a) end x = x + q end
  return w
end
function stripe(x, y, w, h, go) local n = floor(w / 26) local s = w / n local o = go and clock * 26 % (s * 2) or 0 for i = go and -2 or 0, n - 1 do local a, b = x + i * s + o, x + i * s + o + s * .62 if a < x then a = x end if b > x + w then b = x + w end if b > a then rect(a, y, b - a, h, i % 2 == 0 and RED or AIR) end end end
opened, wipe = 0, 0                                           -- when this screen opened, and the stripes that sweep over a change of screen
function sheet(t)
  local e = spring((clock - opened) * 3) local y = 92 + (1 - e) * 60
  rrect(28, y + 7, 744, 372, 18, 0x10203A, .35) rrect(24, y, 752, 372 + (1 - e) * 20, 18, PAPER) stripe(44, y, 712, 6, true) kinetic(t, 100, 26, 40, 0xFFFFFF, clock - opened, nil, "rise", "left")
  local n = shownCoins or S.stamps shownCoins = abs(S.stamps - n) < 1 and S.stamps or n + (S.stamps - n) * .14 rrect(622, 24, 154, 46, 23, PAPER) coinAt(650, 47, 1.2, 0) text(floor(shownCoins + .5), 758, 34, 22, NAVY, "right")
end
ICON = {                                                      -- small drawings for the buttons
  play = function(x, y, c) tri(x - 8, y - 11, x + 12, y, x - 8, y + 11, c) end,
  rider = function(x, y, c) circle(x + 2, y - 8, 4.5, c) line(x, y - 3, x - 3, y + 4, 5, c) line(x - 3, y + 4, x + 4, y + 7, 3.4, c) line(x - 11, y + 9, x + 11, y + 12, 3, RED) end,
  goal = function(x, y, c) line(x - 7, y - 11, x - 7, y + 12, 2.6, c) tri(x - 6, y - 11, x + 11, y - 5, x - 6, y + 2, RED) end,
  depot = function(x, y, c) rrect(x - 11, y - 7, 22, 18, 3, c) rect(x - 2, y - 7, 4, 18, 0xE8B93A) line(x - 11, y - 1, x + 11, y - 1, 1.6, 0xE8B93A) end,
  map = function(x, y, c) circle(x, y - 4, 8, RED) tri(x - 7, y - 1, x + 7, y - 1, x, y + 12, RED) circle(x, y - 4, 3, PAPER) end,
  gear = function(x, y, c) for i = 0, 3 do local a = i * pi / 4 + clock * .4 line(x - cos(a) * 9, y - sin(a) * 9, x + cos(a) * 9, y + sin(a) * 9, 3.6, c) end circle(x, y, 6.5, c) circle(x, y, 2.8, 0x14203A) end,
}
-- a button that springs in, sinks when it is pressed, and can carry a drawing
function tab(x, y, w, h, s, c, tcol, size, icon, wait)
  c = c or NAVY tcol = tcol or 0xFFFFFF size = size or 20 local e = spring((clock - opened - (wait or 0)) * 3.2) local dy = (1 - e) * 46
  local over = P.sx > x and P.sx < x + w and P.sy > y and P.sy < y + h and P.x > x and P.x < x + w and P.y > y and P.y < y + h local press = P.on and over and 4 or 0
  rrect(x, y + dy + 5, w, h, 14, mixc(c, 0x0E1730, .55)) rrect(x, y + dy + press, w, h, 14, c) rrect(x + 6, y + dy + press + 3, w - 12, 3, 1, 0xFFFFFF, .28)
  local tw = textw(s, size) local cx = x + w / 2 if icon then cx = cx + 13 ICON[icon](cx - tw / 2 - 20, y + dy + press + h / 2, tcol) end mid(s, cx, y + dy + press + h / 2, size, tcol)
  if P.rel and over then snd(620, 820, 50, 0, .16) return true end
end
function sweep() wipe = .42 end
function drawWipe(dt)                                         -- airmail stripes over the screen
  if wipe <= 0 then return end wipe = wipe - dt local t = 1 - max(0, wipe) / .42 local x = -560 + t * 1500
  for i = 0, 5 do local a, w = x + i * 72, 44 local c = i % 2 == 0 and RED or i % 4 == 1 and PAPER or AIR tri(a + 90, 0, a + 90 + w, 0, a, 480, c) tri(a + 90 + w, 0, a + w, 480, a, 480, c) end
end
function fpsMark()
  FPN = FPN + 1 local n = now() if n - FPT >= 500 then FPS = min(99, floor(FPN * 1000 / (n - FPT) + .5)) FPN, FPT = 0, n
    if S.gfx == 1 and st == "run" and cine.w == 0 then
      if FPS < 29 then low_, high_ = low_ + 1, 0 if low_ > 3 and detail > 0 then detail = detail - 1 low_ = 0 if rose then stay, rose = detail, nil end end      -- went up too far: stay down for this time
      elseif FPS > 42 then low_, high_ = 0, (high_ or 0) + 1 if high_ > 11 and detail < (stay or 2) then detail = detail + 1 high_ = 0 rose = true end
      else low_ = max(0, low_ - 1) end end end
  if S.fps == 1 then local c = FPS >= 55 and 0x3DDC84 or FPS >= 40 and 0xFFC94D or 0xFF6B57 rrect(738, 456, 56, 19, 9, 0x1B2540) circle(748, 465.5, 3, c) text(FPS .. " fps", 789, 458, 12, 0xFFFFFF, "right") end
end
function pauseMark(x, y) rrect(x, y, 56, 56, 16, 0x14203A, .5) rect(x + 19, y + 17, 6, 22, 0xFFFFFF) rect(x + 31, y + 17, 6, 22, 0xFFFFFF) end
function still(a)                                             -- the ride stands still and dark behind a card. Painted once, then only brought back
  if held ~= st then held = st skyAt = 0 follow(0) scene(0) rect(0, 0, 800, 480, 0x0E1730, a) grab() skyAt = 0 else paste() end
end
function mark(x, y, c) line(x - 6, y, x - 1, y + 5, 3.5, c) line(x - 1, y + 5, x + 8, y - 6, 3.5, c) end
function goalRows(x, y, w, list)
  local t0 = clock - opened for i, g in ipairs(list) do local e = spring((t0 - .1 - i * .09) * 2.6) local v, x = y + (i - 1) * 44, x + (1 - e) * 60 circle(x + 14, v + 14, 13, g.done and 0x2FA866 or 0xE3D8C4) if g.done then mark(x + 13, v + 14, 0xFFFFFF) end text(g.s, x + 38, v + 2, 20, g.done and GREY or NAVY) if not g.done then rrect(x + 38, v + 29, w - 38, 5, 2, 0xE3D8C4) if g.f > .01 then rrect(x + 38, v + 29, max(5, (w - 38) * g.f * ease(t0 - .3)), 5, 2, RED) end end end
end
function goalList() local l = {} for i, g in ipairs(goals) do l[i] = { s = g.s, done = S.done[i] == 1, f = min(1, goalNow(i) / g.n) } end return l end
sayAt, sayWas, signAt = 0, "", 0
function hud(dt)
  -- tricks slam in letter by letter, with a line that shoots out under them
  if sayT > 0 and not zen then
    if say ~= sayWas then sayWas, sayAt = say, clock end local t = clock - sayAt local gold = say:find("oost") or say:find("Perfect") or say:find("flip") local bad = say:find("Bump") or say:find("Shaky") or say:find("Run!") or say:find("Caught")
    local sy = cine.p and cine.w > .2 and 338 or 0 local w = kinetic(say, 400, 74 + sy, 40, bad and 0xFF9C8A or gold and 0xFFD65A or 0xFFFFFF, t, sayT, "slam") local e = ease(t * 3.2) * min(1, sayT * 4) line(400 - w * .56 * e, 126 + sy, 400 + w * .56 * e, 126 + sy, 3, gold and RED or 0xFFFFFF, min(1, sayT * 4))
    if combo.n > 1 and sy == 0 then local q = min(1, sayT * 3) rrect(400 - 62, 135 + sy, 124, 28, 14, RED, q) mid(floor(combo.p) .. "  x" .. combo.n, 400, 149 + sy, 20, 0xFFFFFF, q) end
  else sayWas = "" end
  -- a new place: its name drops in, a postmark lands beside it
  if sign > 0 and cine.w < .1 then local t, p = 3.5 - sign, PLACES[shown] local a = min(1, sign * 2.5) local w = kinetic(p.name, 40, 360, 60, 0xFFFFFF, t, sign, "drop", "left") local e = ease(t * 1.6) * a stripe(42, 428, max(30, w * e), 5, true) if t > .35 then kinetic(p.sub, 42, 438, 20, 0xFFFFFF, t - .35, sign, "rise", "left") end
    if t > .5 then local q = spring((t - .5) * 4) local z = 34 + (1 - min(1, q)) * 40 ring(w + 92, 392, z, 3, 0xFFFFFF, a * .9) ring(w + 92, 392, z * .74, 1.6, 0xFFFFFF, a * .9) mid(floor(metres()), w + 92, 392, 20, 0xFFFFFF, a) for i = -1, 1 do line(w + 92 + z, 392 + i * 9, w + 122 + z, 390 + i * 9, 2, 0xFFFFFF, a * .8) end end
  end
  if toast[1] then local t = toast[1] t.t = t.t - dt local e = spring(min(1, (2.6 - t.t) * 2.6)) * ease(t.t * 4) local n = textw(t.s, 20) + 70 local y = -50 + e * (chasing() > 0 and 218 or 64) rrect(403 - n / 2, y + 4, n, 42, 21, 0x0E1730, .3) rrect(400 - n / 2, y, n, 42, 21, PAPER) local q = spring((2.2 - t.t) * 4) circle(400 - n / 2 + 22, y + 21, 12 * max(.1, q), 0x2FA866) if q > .6 then mark(400 - n / 2 + 21, y + 21, 0xFFFFFF) end text(t.s, 400 - n / 2 + 46, y + 10, 20, NAVY) if t.t <= 0 then table.remove(toast, 1) end end
  local cn, _, cgap, cleft = chasing()
  if cn > 0 and dead == 0 then                                -- how long they still run, how close they are, and how many
    local f = cleft / CHASE local near = 1 - min(1, (cgap - 26) / 200) local w = 250 local x = 270 + (near > .6 and sin(clock * 40) * 2.5 or 0) rrect(x, 18, w, 34, 17, 0x1B2540) rrect(x + 38, 29, w - 52, 12, 6, 0x3A4766) rrect(x + 38, 29, max(12, (w - 52) * f), 12, 6, near > .6 and (clock % .24 < .12 and 0xFFFFFF or RED) or 0xFFB23E) circle(x + 20, 35, 13, 0xE9EEF5) wheel(x + 20, 35, 1.05, clock * 9)
    if cn > 1 then rrect(x + w + 6, 20, 40, 30, 15, RED) mid("x" .. cn, x + w + 26, 35, 20, 0xFFFFFF) end if near > .72 then mid("Faster!", 395, 64, 17, 0xFFFFFF) end
  end
  pauseMark(730, 14)
  if zen then return end
  -- distance, coins and the road to the next place
  hudC = mixc(0x1B2B4B, col.s1, .3) local m = floor(metres()) rrect(572, 14, 148, 76, 18, hudC) text(m, 684, 16, 33, 0xFFFFFF, "right") text("m", 706, 28, 17, 0xFFFFFF, "right", .8) text(T.c or 0, 706, 52, 25, coinPop > .4 and 0xFFE38A or 0xFFFFFF, "right") coinAt(594, 69, .95 + coinPop * .4, 0)
  local f = m / PLACE_LEN % 1 local x0, x1 = 572, 720 rect(x0 + 8, 100, 132, 3, 0xFFFFFF, .35) rect(x0 + 8, 100, 132 * f, 3, 0xFFD65A) circle(x0 + 8 + 132 * f, 101.5, 5 + sin(clock * 5), RED) circle(x1 - 12, 101.5, 4, 0xFFFFFF) text(PLACES[pb].name, x1 - 2, 107, 12, 0xFFFFFF, "right", .85)
  -- speed
  local v = (R.air and R.vx or R.v) / 32 * 3.6 speed_ = (speed_ or 0) + (v - (speed_ or 0)) * .2 local hudC = hudC rrect(100, 14, 112, 30, 15, hudC) text(floor(speed_), 146, 14, 22, boost > 0 and 0xFFD65A or 0xFFFFFF, "right") text("km/h", 152, 20, 15, 0xFFFFFF, "left", .8) rect(112, 40, 88, 2, 0xFFFFFF, .25) rect(112, 40, 88 * min(1, speed_ / 110), 2, boost > 0 and 0xFFD65A or 0x7FD8F5)
  if S.gear[1] > 0 then rrect(100, 50, 112, 12, 6, 0x14203A, .5) if R.fly or flow > .04 then rrect(100, 50, max(12, 112 * min(1, R.fly and wing / (1 + S.gear[1] * 2) or flow)), 12, 6, flow >= 1 and (clock % .5 < .25 and 0xFFFFFF or 0xFFC94D) or 0xFFC94D) end text(R.fly and "Gliding" or flow >= 1 and "Tap in the air to glide" or "Flow", 100, 64, 15, 0xFFFFFF) end
  local n = 0 for i = 1, 3 do if power[i] > 0 then local x = 122 + n * 54 n = n + 1 local z = 20 + (power[i] < 2 and sin(clock * 14) * 2 or 0) circle(x, 108, z, GEAR[i + 1].c) ring(x, 108, z + 4, 3, 0xFFFFFF, .9) mid(floor(power[i]) + 1, x, 108, 20, 0xFFFFFF) end end
end
photo = { yaw = .5, pitch = .1, zoom = 1, hide = false, w = 1 }
local pick, spin = 1, 0
local SCREENS = {}
function SCREENS.menu(dt)
  play(dt) follow(dt) scene(dt)
  local t = clock - opened kinetic("Postcard Slopes", 400, 30, 60, 0xFFFFFF, t, nil, "wave") local e = ease((t - .5) * 2) if e > 0 then stripe(400 - 150 * e, 108, max(30, 300 * e), 6, true) end
  if t > .8 then local L = "Carry the post. Land the trick." text(L:sub(1, floor((t - .8) * 26)), 400, 122, 22, 0xFFFFFF, "center") end
  local go
  if tab(24, 392, 252, 66, "Play", RED, 0xFFFFFF, 33, "play", .15) then begin(false) return end
  if t > .7 then local q = (clock * .55) % 1.6 if q < 1 then local x = 34 + q * 210 tri(x, 455, x + 14, 455, x + 34, 395, 0xFFFFFF, .22) tri(x + 14, 455, x + 34, 395, x + 48, 395, 0xFFFFFF, .22) end end
  if tab(288, 396, 114, 60, "Rider", PAPER, NAVY, 20, "rider", .22) then go = "riders" pick = 1 end if tab(412, 396, 114, 60, "Goals", PAPER, NAVY, 20, "goal", .29) then go = "goals" end if tab(536, 396, 114, 60, "Depot", PAPER, NAVY, 20, "depot", .36) then go = "depot" end if tab(660, 396, 116, 60, "Places", PAPER, NAVY, 20, "map", .43) then go = "places" end
  if tab(650, 16, 126, 48, "Options", 0x14203A, 0xFFFFFF, 17, "gear", .1) then go = "options" end
  if S.best > 0 then text("Best " .. S.best .. " m", 776, 74, 17, 0xFFFFFF, "right") end
  if go then st = go snd(700, 900, 60, 0, .2) elseif P.rel and P.y > 90 and P.y < 385 and P.sy > 90 and P.sy < 385 then begin(false) end
end
function SCREENS.run(dt) play(dt) if st ~= "run" then return end follow(dt) scene(dt) hud(dt) music(dt) end
function SCREENS.pause()
  still(.55) rrect(180, 70 + (1 - spring((clock - opened) * 3)) * 50, 440, 360, 18, PAPER) stripe(200, 70 + (1 - spring((clock - opened) * 3)) * 50, 400, 6, true) mid(zen and "Zen ride" or "Paused", 400, 108, 33, NAVY)
  if zen then mid("No score, no goals, no end.", 400, 176, 20, GREY) mid("Just the mountain.", 400, 206, 20, GREY) elseif #goals > 0 then goalRows(214, 140, 372, goalList()) else mid("Every goal is done!", 400, 190, 20, GREY) end
  if tab(214, 288, 372, 58, "Keep riding", RED) then st = "run" end if tab(214, 356, 180, 54, "Photo mode", AIR) then st = "photo" photo.yaw, photo.pitch, photo.zoom, photo.hide = 0, .24, 1, false end
  if tab(406, 356, 180, 54, "End ride", 0xE3D8C4, NAVY) then if zen then st = "menu" auto = true zen = false world(S.place) else finishRun() end end
end
function SCREENS.photo(dt)
  local r = R local z = photo.zoom cam.yaw, cam.pitch = photo.yaw * .5, photo.pitch aim(r.x + 4, r.y - 40, z == 1 and .85 or z == 2 and 1.6 or 2.5, cam.yaw, photo.pitch, 400, 262) if photo.seen ~= day + photo.w then photo.seen = day + photo.w light() skyAt = 0 end scene(dt)
  if photo.hide then if P.rel then photo.hide = false end return end
  mid("Drag to look around", 400, 34, 20, 0xFFFFFF)
  if tab(24, 408, 132, 54, "Zoom", PAPER, NAVY) then photo.zoom = photo.zoom % 3 + 1 end
  if tab(168, 408, 124, 54, "Time", PAPER, NAVY) then day = (floor(day * 8) + 1) % 8 / 8 + .02 end
  if tab(300, 408, 150, 54, "Weather", PAPER, NAVY) then local l = { "clear", "snow", "blizzard", "fog", "rain", "storm" } photo.w = photo.w % 6 + 1 weather, wamt, wleft = l[photo.w], 1, 25 bow = photo.w == 1 and 9 or 0 end
  if tab(458, 408, 172, 54, "Hide buttons", PAPER, NAVY) then photo.hide = true end if tab(638, 408, 138, 54, "Done", RED) then st = "pause" end
end
function SCREENS.over(dt)
  over.t = over.t + dt still(.5) local e = ease(over.t * 2.2) local y = 34 + (1 - e) * 60 local p = PLACES[over.place]
  rrect(60, y, 680, 412, 18, PAPER) stripe(80, y, 640, 6, true) kinetic("Game over", 96, y + 20, 48, RED, over.t - .1, nil, "drop", "left") text((({ rock = "You hit an obstacle in ", fell = "You fell into a chasm in ", buried = "An avalanche buried you in ", ball = "Something rolled over you in ", caught = "The rickshaw pullers got you in ", slip = "You landed badly in ", head = "You landed on your head in ", animal = "The animals knocked you over in " })[over.why] or "Greetings from ") .. p.name:gsub("^The", "the"), 96, y + 76, 20, NAVY) rect(96, y + 120, 608, 2, 0xE3D8C4)
  local q = floor(over.m * ease(over.t * .9)) local z = over.t < .5 and 0 or spring((over.t - .5) * 3.4) if z > 0 then ring(628, y + 62, 48 + (1 - min(1, z)) * 60, 3, RED, .8 * min(1, z)) ring(628, y + 62, 41 + (1 - min(1, z)) * 60, 1.5, RED, .8 * min(1, z)) end if newBest and over.t < 5 then for i = 1, 22 do local a = i * 71 % 640 + 80 + sin(clock * 2 + i) * 9 rect(a, (over.t * (90 + i * 13 % 80) + i * 37) % 500 - 20, 7, 7 * abs(cos(clock * 4 + i)) + 2, BOW[i % 5 + 1]) end end mid(q, 628, y + 54, 28, RED) mid("metres", 628, y + 77, 15, RED)
  text(newBest and "New best ride!" or "Best " .. S.best .. " m", 96, y + 130, 20, newBest and RED or GREY) text("Score " .. floor(over.score * ease(over.t * .8)), 330, y + 130, 20, NAVY) coinAt(546, y + 142, 1, 0) text("+" .. floor(over.stamps * ease(over.t * .8)), 562, y + 130, 20, NAVY)
  if #over.goals > 0 then goalRows(96, y + 172, 608, over.goals) end
  if over.up then rrect(96, y + 304, 608, 32, 10, 0x2FA866) mid("Level " .. S.level .. "!  +" .. over.gift .. " coins" .. (over.new and "  " .. over.new .. " wants to ride" or ""), 400, y + 321, 20, 0xFFFFFF) end
  if over.t > .35 then if tab(96, y + 344, 390, 56, "Ride again", RED, 0xFFFFFF, 22) then begin(false) return end if tab(498, y + 344, 206, 56, "Menu", 0xE3D8C4, NAVY) then st = "menu" auto = true world(S.place) end end
end
function back1() cls(0x27405F) end
function SCREENS.riders(dt)
  back1() sheet("Rider") spin = spin + dt local L = RIDERS[1]
  rrect(44, 116, 330, 328, 14, 0x9FC3D6) local k = col.k col.k = 0 lamp = {} local f = spin % 7 local yaw = sin(spin * 1.1) * .3
  if not scarfM then scarfM = knots(200, 170, 10, 11) end strand(scarfM, 206, 190, 11, -430, 10, dt) scarf(scarfM, 15)
  if f < 5.6 then line(120, 408, 300, 408, 12, 0x86ABBF) drawMesh(MR, 209, 300 + sin(spin * 2) * 3, .172, 0, yaw) else drawMesh(MA, 209, 290 - sin((f - 5.6) / 1.4 * pi) * 40, .172, (f - 5.6) / 1.4 * 2 * pi, yaw) end col.k = k lamp = {}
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
    local s = i == 3 and { 1, 44, .5 } or i == 5 and { 1, 62, .5 } or i == 2 and { 1, 66, .5 } or i == 4 and { 1, 68, .42 } or { 1, 66, .46 } if i == 2 then tri(x + 8, 250, x + 76, 150, x + 128, 250, 0x9DBAD3) tri(x + 58, 176, x + 76, 150, x + 91, 176, 0xFFFFFF) end SIGHTS[i][s[1]][2](x + s[2], 246, s[3], mixc(p.mid, p.far, .4), p.far) rect(x + 6, 246, 124, 22, p.top) col.mid, col.k, col.haze = a, b, c memo, hazy = {}, {}
    mid(p.name, x + 68, 292, 20, on and 0xFFFFFF or NAVY) mid(on and "Start here" or "Tap to pick", x + 68, 322, 15, on and 0xFFFFFF or GREY) if P.rel and P.x > x and P.x < x + 136 and P.y > 122 and P.y < 346 and P.sy > 122 then S.place = i keep() world(i) st = "places" snd(500 + i * 80, 900, 90, 0, .2) end end
  text("Rides begin here. Every " .. PLACE_LEN .. " m you roll into the next place.", 50, 366, 20, NAVY) text("Weather and light change on the way.", 50, 396, 20, GREY)
end
function SCREENS.options()
  back1() sheet("Options")
  local rows = { { "Slow motion over gaps", "cine" }, { "Sound", "sound" }, { "Show pictures a second", "fps" } } for i, o in ipairs(rows) do local x, y = 60, 108 + (i - 1) * 46 text(o[1], x, y + 7, 20, NAVY) local on = S[o[2]] == 1 if tab(330, y, 84, 38, on and "On" or "Off", on and 0x2FA866 or 0xE3D8C4, on and 0xFFFFFF or NAVY, 17, nil, i * .05) then S[o[2]] = on and 0 or 1 keep() end end
  text("Graphics", 450, 115, 20, NAVY) if tab(600, 108, 140, 38, ({ "Auto", "Rich", "Smooth" })[S.gfx], AIR, 0xFFFFFF, 17, nil, .1) then S.gfx = S.gfx % 3 + 1 stay, rose = nil, nil detail = S.gfx == 3 and 0 or 2 keep() end text("Auto lowers detail to stay smooth", 450, 150, 15, GREY)
  text("Zen ride", 450, 190, 20, NAVY) text("No game over", 450, 214, 15, GREY) if tab(600, 188, 140, 42, "Start", AIR, 0xFFFFFF, 20, nil, .15) then begin(true) return end
  rect(60, 262, 680, 2, 0xE3D8C4)
  for i, s in ipairs { "Tap to jump. Hold in the air to turn a backflip, let go to land on the board.", "A clean landing after a big jump gives a boost. A crooked one is game over.", "Red lights mean a chasm: jump at the edge.", "Animals slow you down. Smash a rickshaw and its puller runs after you: stay fast!", "With a wingsuit and full Flow, tap in the air to glide." } do text(s, 60, 248 + i * 34, 17, i == 2 and RED or GREY) end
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
  if st == "menu" then return false elseif st == "run" then st = "pause" hold = false elseif st == "photo" then st = "pause" else if st == "pause" and not zen then finishRun() end st = "menu" auto, zen = true, false P.rel = false world(S.place) end return true
end

-- 16. START AND EVERY PICTURE ---------------------------------------
function Start() if sound and playsound then RECORD = sound("voice.mp3") end IM = {} for _, n in ipairs { "ride", "spin", "fall", "glow", "spark", "fog", "aurora", "near" } do IM[n] = image(n .. ".png") end recall() S.rider = 1 readGoals() ridges() day = .52 light() lightMesh(MA, 0, 9999) lightMesh(MR, 0, 9999) world(S.place) auto = true day = .5 end
tick = 0
even = .0166
function Frame(dt)
  -- the time between two pictures jumps about by a few milliseconds. Evened out, the ride looks smoother
  if dt > 0 then if dt > .05 then even = dt else even = even + (dt - even) * .18 end dt = even end
  if st ~= was_ then if was_ and not (st == "pause" or was_ == "pause" or st == "photo" or was_ == "photo") and st ~= "over" then sweep() end was_ = st opened = clock end
  if voiceOn and st ~= "run" then voiceOff() if voiceT >= 0 then voiceT, beat, note = 0, 0, -1 end end
  clock = clock + dt tick = tick + dt if st ~= held then held = nil end if tick > .3 then tick = 0 if st == "run" then checkGoals() end end SCREENS[st](dt) drawWipe(dt) fpsMark() end

-- 17. THE RIDER AS A MESH, made from the 3D model. v: right, up, towards us, in millimetres. t: three corners and a color
MA = { v = { 783, -33, 94, 767, 0, 95, 723, 40, 117, 723, 57, 126, 677, 93, 129, 517, 263, 154, 277, 353, 261, 270, 360, 350, 277, 377, 350, 277, 407, 350, 270, 413, 350, 277, 433, 350, 273, 477, 350, 260, 493, 350, 257, 477, 350, 247, 473, 350, 233, 503, 350, 193, 553, 350, 170, 570, 350, 140, 580, 350, 80, 573, 350, 37, 557, 350, 17, 530, 350, 10, 487, 350, 17, 433, 350, 27, 407, 350, -30, 360, 336, -40, 343, 330, -40, 307, 315, -113, 223, 230, -183, 67, 49, -200, 3, 95, -407, -70, 238, -457, -97, 236, -473, -117, 232, -467, -177, 235, -443, -207, 238, -403, -237, 201, -397, -257, 74, -373, -280, 85, -317, -293, 51, -323, -320, 46, -323, -373, 47, -330, -380, -85, -473, -397, -185, -563, -397, -279, -680, -367, -291, -737, -363, -225, -727, -397, -154, -670, -427, -100, -620, -437, -79, -543, -433, -61, -160, -387, 116, -140, -403, 115, -117, -403, 112, -90, -377, 115, 510, -307, 259, 633, -263, 192, 687, -233, 134, 710, -210, 181, 707, -190, 195, 580, -270, 279, 327, -300, 131, 320, -293, 201, 320, -277, 196, 310, -270, 199, 310, -247, 191, 283, -217, 162, 253, -137, 159, 247, -70, 209, 207, -33, 305, 183, 60, 204, 213, 97, 229, 233, 137, 290, 233, 187, 258, 247, 203, 242, 290, 203, 188, 350, 190, 195, 410, 170, 174, 467, 140, 150, 660, -37, 120, 673, -83, 115, 690, -90, 114, 707, -67, 115, 743, -77, 106, 767, -73, 100, 783, -53, 95, -160, -130, 235, -160, -217, 209, -173, -280, 174, -167, -300, 176, -170, -350, 133, -190, -353, -85, -197, -347, -56, -187, -300, -72, -200, -253, -77, -250, -197, 95, -257, -167, 157, 87, -93, 113, 100, -147, 213, 140, -177, 221, 160, -210, 83, 160, -257, 66, 180, -293, 68, 180, -313, 83, 150, -323, 15, -47, -343, 31, -60, -317, 131, -43, -123, 255, 257, 327, 288, 60, 370, 350, 140, 83, 213, 293, 337, 237, 243, 373, 350, 230, 420, 350, -290, -243, 116, 127, 183, 350, 663, 47, 156, -30, 63, 350, 10, 197, 350, 233, -70, 212, 240, 317, 350, 147, 470, 350, 387, 263, 224, 127, 390, 350, 183, 357, 350, 180, 387, 350, 250, 317, 350, -50, 80, 350, 67, 250, 350, 10, 290, 350, 37, 457, 350, -317, -217, 156, 83, 337, 350, 183, 287, 350, 177, 397, 350, -63, 80, 350, 203, 233, 350, 113, 387, 350, 207, 453, 350, 80, 260, 350, 137, 390, 350, 127, 333, 350, 37, 297, 350, -77, -283, 196, -73, 80, 350, 103, 260, 350, 203, 320, 350, 67, 297, 350, 597, 50, 147, 153, 420, 350, 67, 387, 350, 3, -50, 86, 87, 363, 350, 93, 153, 350, -17, 77, 350, 177, 407, 350, -123, 123, 333, 210, 327, 350, 40, 37, 229, 73, 410, 350, 233, -187, 141, 157, -130, 253, 323, 270, 243, 203, 373, 350, 233, 250, 350, 210, 280, 350, 150, 360, 350, -317, -230, 140, 187, -117, 261, 40, 90, 301, 50, 57, 240, 350, 203, 207, 217, 333, 350, -127, 90, 329, 243, 280, 309, 60, 333, 350, 233, -317, 195, 227, -333, 157, 220, 307, 350, 197, -283, 104, 240, 343, 350, 110, 253, 350, 43, 467, 350, 257, 353, 350, 110, 360, 350, 197, -113, 256, 527, 210, 176, -337, -387, -92, 207, -177, 181, 87, 393, 350, 247, 403, 350, -90, 10, 350, 20, 380, 347, 100, 307, 350, 253, -297, 225, 170, 313, 350, 353, 247, 234, 367, 310, 210, 83, 160, 350, -260, -153, 185, -273, -177, 102, 227, 450, 350, -267, -280, 21, 30, 353, 350, 40, 390, 350, 127, 290, 350, -333, -267, 108, 233, 383, 350, -110, -13, 337, 130, 370, 350, 180, -123, 257, -80, -273, 202, 97, 380, 350, 80, 380, 350, 167, 257, 350, 260, -210, 107, 120, 253, 350, 160, 120, 263, 73, 167, 350, 90, 503, 350, 203, 427, 350, 333, -307, 134, 27, 313, 350, -137, -257, 210, 620, 40, 149, 207, -107, 249, 83, 287, 350, -270, -263, 41, 137, 230, 350, 223, 183, 272, 80, 420, 350, -573, -423, -86, 170, 370, 350, 77, 77, 275, 420, 183, 187, -263, -143, 199, 157, 403, 350, -380, -123, 278, 220, -143, 238, -277, -333, 77, 170, 160, 350, -23, -80, 54, -293, -210, 116, 60, 240, 350, 230, 363, 350, 530, 133, 171, 227, 287, 350, -47, 243, 350, -120, -17, 330, 257, 383, 350, 53, 307, 350, 167, -160, 244, 50, 353, 350, 187, 330, 350, -530, -427, -59, 77, 357, 350, 267, 267, 279, 153, 387, 350, -627, -430, -83, 60, 397, 350, 47, 403, 350, -370, -407, -20, 127, -343, 121, 120, 373, 350, -93, -203, 244, 237, -263, 199, -267, -133, 208, 227, 317, 350, 90, 430, 350, -160, -47, 138, 233, 330, 350, 440, 237, 205, -180, -373, 8, -97, 60, 350, -313, -247, 116, 47, 200, 350, 230, -220, 127, 367, -313, 198, 190, 370, 350, 163, 177, 350, 253, 340, 350, 217, -70, 248, 177, -183, 179, 190, 433, 350, 640, 93, 152, 23, 73, 266, 100, 227, 350, -240, -237, 7, 497, -303, 251, 213, 267, 350, -457, -410, -62, 247, 383, 350, 27, 243, 350, 137, 140, 326, -693, -397, -163, 87, 27, 350, -660, -407, -159, -77, 180, 350, -220, -17, 130, -70, -230, 215, 57, 280, 350, 230, 267, 350, 330, 217, 222, 167, 213, 350, 243, 363, 350, 140, 247, 350, 117, 100, 272, 237, 297, 350, -73, -367, 64, -140, 137, 168, 167, -137, 250, 237, 220, 295, -133, 143, 184, 83, 313, 350, 273, -313, 227, 117, -123, 225, -7, 80, 350, -323, -173, 236, 113, 400, 350, 230, 347, 350, 197, 340, 350, 3, 17, 154, 200, -127, 249, 210, 160, 324, 207, 143, 320, 137, -143, 238, 100, 390, 350, 253, 287, 293, -407, -397, -105, 170, 413, 350, -107, 183, 350, 643, 60, 155, 107, 343, 350, 203, 290, 350, 370, 273, 229, -67, -240, 205, 60, 317, 350, 50, 293, 350, 57, 383, 350, -243, -303, 38, -27, 280, 350, -267, -247, 90, -297, -237, 117, 93, 350, 350, 197, -253, 112, 363, 237, 229, 477, 197, 191, -293, -267, 107, 40, 273, 350, -37, -40, 308, 77, 467, 350, -97, -253, 217, 267, -267, 217, 597, 37, 137, 103, 293, 350, 110, 467, 350, -307, -343, 65, 417, -300, 157, -297, -187, 136, 217, 293, 350, -43, 113, 350, -10, 53, 347, 627, 13, 140, 123, 353, 350, 197, 210, 350, 420, 297, 185, 217, 377, 350, 197, 103, 259, 77, 397, 350, 73, 197, 350, 193, 253, 350, -73, -157, 263, 387, 293, 210, 213, 443, 350, 27, 300, 350, 90, 270, 350, 713, -60, 116, 197, -227, 106, -310, -397, -4, -283, -380, 83, -240, -327, 50, -270, -123, 214, -227, -307, 10, 160, 240, 350, 700, -20, 130, 63, 360, 350, -97, 77, 350, 250, 267, 291, 147, 373, 350, 237, -157, 171, -80, 107, 350, 243, 463, 350, -157, -233, 202, 57, 73, 261, 337, 273, 241, 257, 370, 350, 133, 403, 350, 227, 337, 350, 157, 0, 350, 193, -157, 244, 217, 250, 350, 0, 340, 350, 50, 500, 350, -370, -177, 289, -550, -427, -64, 173, 83, 237, 340, 197, 201, 567, 143, 170, 97, -97, 198, 187, 307, 350, 40, 307, 350, 383, 310, 199, -90, 103, 350, 113, 87, 264, -237, -63, 182, 130, 280, 350, 220, 203, 326, 220, -83, 234, -37, 90, 350, -380, -253, 90, 213, -100, 244, -343, -250, 129, 93, 63, 333, 113, 277, 350, 337, 243, 238, -220, -367, 38, 173, 423, 350, -30, -30, 303, -130, -17, 323, 120, 310, 350, -220, -110, 174, -67, 257, 350, -230, -373, 51, 137, 377, 350, -367, -260, 96, 220, -160, 193, 67, 230, 350, -523, -407, -181, 293, 327, 252, -103, -330, 158, -87, 63, 350, 70, 287, 350, 230, 477, 350, 3, 70, 289, 193, -173, 196, 30, 393, 347, 210, -207, 128, 170, -333, 112, -440, -140, 264, 220, 460, 350, 190, 123, 303, 143, 167, 350, 603, 97, 163, -283, -257, 109, 93, 250, 350, 147, 260, 350, 153, 277, 350, 37, 400, 350, -250, -343, 72, 247, 300, 350, 243, 433, 350, -3, 93, 350, 637, 33, 153, -330, -253, 114, 97, 330, 350, 347, 220, 224, -587, -417, -153, 157, 437, 350, 143, 383, 350, 247, 247, 285, 230, -107, 234, 210, 307, 350, 183, 317, 350, 220, -60, 216, 47, 227, 350, 660, 67, 152, -623, -417, -136, 210, 353, 350, -163, -20, 124, 210, 187, 330, 220, 343, 350, 87, 373, 350, 120, 237, 350, 233, 277, 350, 667, 77, 146, 143, 400, 350, 127, 423, 350, -33, -80, 65, 80, 273, 350, 73, 310, 350, 283, -283, 223, 253, -277, 213, -77, -83, 312, 703, 73, 126, -487, -410, -101, -3, -353, 54, 43, 287, 350, 180, -140, 250, -3, 230, 350, 197, 330, 350, 227, 373, 350, 40, 150, 350, -80, 217, 350, 97, 367, 350, 30, 417, 350, 53, 173, 350, -60, 67, 350, 40, 367, 350, 210, 340, 350, 90, 303, 350, 153, 190, 350, -370, -127, 278, 93, 77, 284, -653, -420, -99, 220, 127, 283, -117, 183, 331, -43, 283, 343, -700, -407, -131, -407, -157, 283, -157, -257, 194, -337, -397, -19, -30, -20, 311, -143, 63, 119, 753, -30, 112, -113, 107, 350, 747, -57, 112, -247, -283, -2, -50, 297, 307, -50, 20, 350, -243, -390, 14, 483, 247, 184, 220, -247, 169, 370, 260, 231, -287, -303, 62, 40, 333, 350, -253, -227, 85, -67, -250, 198, -370, -397, -57, -360, -127, 276, 197, 280, 350, -33, 300, 323, 133, 263, 350, 240, -207, 117, 7, 383, 348, 220, 233, 350, 210, 367, 350, 130, 7, 350, 150, 250, 350, 333, 303, 236, 187, 230, 350, 190, 510, 350, 227, 150, 308, -7, 360, 350, 223, 353, 350, 10, 367, 350, -7, 310, 346, 37, 507, 350, 100, 203, 350, 293, 247, 238, 153, -43, 350, 190, 143, 326, 17, 357, 350, -63, 100, 350, 243, -230, 180, 123, -87, 319, 123, 153, 350, -610, -427, -86, -213, -377, 23, -383, -223, 229, -673, -410, -125, -223, -280, -40, -323, -393, -9, 207, -163, 229, -190, 13, 34, 73, -340, 49, 213, -113, 244, -267, -313, 69, -160, 3, 89, -717, -387, -178, 177, 103, 269, -57, -260, 186, 113, -103, 268, -203, -317, -57, 217, 430, 350, -87, 0, 350, 223, 440, 350, 180, -173, 229, -350, -127, 273, 110, 137, 341, 357, 287, 232, 180, 267, 350, 107, 317, 350, -310, -237, 121, 320, 237, 238, 223, -97, 236, 197, 400, 350, -290, -353, 79, 530, -283, 197, 27, 270, 350, 693, 7, 132, 650, 47, 156, 177, 200, 350, -287, -163, 204, 157, 367, 350, -303, -220, 130, 160, -173, 229, -287, -190, 109, 43, 253, 350, 590, 150, 159, 3, 153, 350, 510, 180, 182, 193, 297, 350, -73, -357, 88, -103, -123, 288, -7, 293, 350, -150, 97, 115, -120, 150, 341, -110, -163, 266, 73, 367, 350, 183, 187, 350, 610, 23, 136, 240, 450, 350, -303, -383, 56, 10, -353, 60, 67, 377, 350, -317, -383, -2, 213, -217, 118, 323, -313, 188, 80, 297, 350, 137, 120, 291, -263, -330, 73, 693, -70, 116, 253, 450, 350, -297, -227, 117, 263, 457, 350, 140, 100, 238, 303, -307, 211, 177, 363, 350, 90, 260, 350, -400, -247, 80, -280, -223, 114, -523, -420, -62, -100, 207, 350, 190, 423, 350, -563, -417, -149, 727, 17, 115, 617, -257, 275, 433, -307, 226, -387, -240, 173, -543, -410, -203, 160, 413, 350, 687, 87, 127, 267, 310, 286, 247, 353, 350, -7, 67, 350, -107, -260, 215, 50, 340, 350, 183, 130, 305, -93, -147, 276, 117, 297, 350, 237, 353, 350, -117, -280, 210, -193, -367, -45, 410, 217, 211, 127, 453, 350, 50, 393, 350, -17, -57, 76, 47, 380, 350, 107, 457, 350, 170, 67, 231, 90, 557, 350, 127, 247, 350, 213, 530, 350, 83, 347, 350, 137, 360, 350, 7, 320, 350, -120, -267, 213, 237, 287, 350, 230, 233, 327, 623, -250, 272, -77, -73, 319, 240, 270, 347, -67, -207, 226, 227, -210, 121, 13, 303, 350, 23, 87, 297, -340, -127, 270, 110, 150, 350, 157, -147, 245, 783, -33, 94, 723, 57, 126, 517, 263, 154, 277, 353, 261, 273, 477, 350, 260, 493, 350, 247, 473, 350, 193, 553, 350, 140, 580, 350, 80, 573, 350, 17, 530, 350, 27, 407, 350, -30, 360, 336, -40, 307, 315, -113, 223, 230, -200, 3, 95, -407, -70, 238, -473, -117, 232, -467, -177, 235, -373, -280, 85, -317, -293, 51, -323, -373, 47, -563, -397, -279, -737, -363, -225, -707, -410, -131, -620, -437, -79, -183, -387, 30, -117, -403, 112, -73, -373, 64, 510, -307, 259, 633, -263, 192, 710, -210, 181, 707, -190, 195, 580, -270, 279, 327, -300, 131, 253, -137, 159, 247, -70, 209, 207, -33, 305, 183, 50, 350, 233, 137, 290, 247, 203, 242, 350, 190, 195, 467, 140, 150, 660, -37, 120, 683, -90, 114, 707, -67, 115, 767, -73, 100, -160, -130, 235, -170, -350, 133, -190, -353, -85, -193, -270, -77, -257, -167, 157, 87, -93, 113, 100, -147, 213, 160, -210, 83, 180, -313, 83, -47, -343, 31, -60, -293, 177, -43, -123, 255, 263, 330, 282, 243, 373, 350, 63, 370, 350, -20, 77, 350, -33, 77, 350, 293, 340, 235, -87, 87, 350, 680, 70, 143, 237, -77, 215, 40, 417, 350, 100, 510, 350, 73, 177, 350, 223, 390, 350, 190, 300, 350, 227, 400, 350, 127, 250, 350, 387, 263, 224, 187, 357, 350, 33, 297, 350, 197, -120, 250, 670, 57, 153, -133, 103, 165, 80, 100, 302, -280, -240, 115, 160, 380, 350, 177, 377, 350, 223, 413, 350, 233, 277, 350, 253, 330, 289, 73, 307, 350, 90, 360, 350, 50, 27, 317, -287, -233, 116, -373, -233, 194, 173, -200, 130, 660, 47, 157, 160, 433, 350, 223, 427, 350, 97, 387, 350, 237, 327, 350, 100, 437, 350, 243, 273, 310, -350, -387, -106, 227, 303, 350, 203, -207, 129, 103, 257, 350, 203, 243, 350, -327, -253, 114, 127, 387, 350, 347, 200, 203, 653, 33, 157, -70, -280, 191, 117, 377, 350, 253, 360, 350, 203, 327, 350, 263, 407, 350, -307, -213, 141, 177, 433, 350, 130, 137, 327, 67, 390, 350, 327, 247, 241, 150, 400, 350, 133, 343, 350, -10, 77, 350, 117, 323, 350, 227, 343, 350, 167, -187, 165, 273, -267, 217, 217, -153, 233, -53, 13, 350, 260, -213, 117, 553, 157, 173, 593, 47, 143, 333, -307, 134, -77, -273, 200, 57, 323, 350, 190, 170, 346, 40, 67, 248, 150, -330, 66, 70, 287, 350, 20, 380, 347, 70, 243, 350, 53, 487, 350, -277, -330, 77, 60, 233, 350, 40, 393, 350, 57, 243, 350, -167, -80, 139, -160, -263, 190, 213, 363, 350, 107, 403, 350 }, t = { 713, 715, 714, 15786650, 716, 715, 713, 15194010, 792, 716, 713, 13483924, 833, 741, 740, 5979692, 792, 712, 717, 3156775, 717, 833, 740, 1908000, 792, 717, 718, 7887139, 739, 717, 740, 4078392, 833, 773, 741, 5913387, 712, 833, 717, 2039584, 719, 747, 828, 6321539, 711, 833, 712, 7685668, 773, 742, 741, 10453095, 833, 711, 773, 7557952, 711, 710, 797, 11052445, 719, 748, 747, 8671804, 717, 739, 718, 7880222, 773, 711, 797, 13617852, 746, 823, 828, 1052948, 745, 794, 746, 3677970, 737, 736, 691, 11362349, 739, 719, 718, 8142110, 736, 692, 691, 13141840, 784, 794, 745, 2235166, 782, 773, 797, 14407113, 735, 734, 736, 10442025, 823, 746, 725, 2631983, 736, 734, 692, 10836780, 806, 782, 797, 4736836, 739, 748, 719, 7879966, 816, 784, 745, 4465427, 742, 773, 782, 13289145, 837, 742, 706, 987673, 710, 783, 797, 2500651, 734, 800, 692, 12276775, 820, 726, 725, 13672033, 806, 742, 782, 9737362, 800, 734, 822, 9779742, 770, 757, 692, 13790775, 692, 757, 693, 5085624, 794, 784, 816, 5056536, 746, 794, 817, 4663064, 746, 817, 725, 1973276, 800, 770, 692, 13593397, 757, 770, 822, 2186845, 783, 806, 797, 987414, 770, 785, 822, 5920317, 785, 800, 822, 1460824, 821, 757, 822, 2455451, 828, 823, 720, 7826267, 816, 745, 744, 5586481, 817, 794, 820, 10314295, 817, 820, 725, 10972736, 733, 821, 822, 1000553, 757, 821, 693, 4364470, 821, 733, 693, 2390686, 794, 818, 820, 7950620, 706, 742, 707, 4211537, 748, 739, 801, 11880735, 820, 818, 726, 12749887, 710, 709, 783, 1843241, 824, 739, 838, 9713433, 739, 824, 801, 11617309, 823, 725, 720, 8688807, 794, 816, 818, 6698520, 733, 766, 693, 2587808, 742, 837, 738, 592654, 742, 806, 707, 2237743, 721, 723, 722, 13348455, 766, 733, 732, 999264, 806, 783, 707, 1579553, 743, 769, 744, 2237739, 726, 758, 727, 15526628, 819, 837, 706, 1392480, 771, 756, 706, 1655648, 799, 766, 732, 1001580, 769, 758, 726, 15131612, 738, 824, 838, 1261667, 769, 816, 744, 9868429, 738, 837, 749, 933215, 731, 799, 732, 6778739, 818, 769, 726, 14539216, 824, 749, 801, 2517391, 818, 816, 769, 13947078, 783, 709, 707, 2171693, 799, 810, 766, 12630955, 743, 728, 769, 1382432, 731, 810, 799, 11307307, 781, 743, 749, 987156, 738, 749, 824, 1265524, 810, 755, 766, 15390295, 709, 708, 707, 3093827, 758, 728, 727, 15329249, 724, 721, 720, 12226099, 728, 743, 781, 1447968, 837, 819, 749, 1266808, 756, 771, 705, 11899211, 810, 750, 755, 15521610, 728, 758, 769, 3751500, 750, 694, 755, 15719773, 731, 791, 810, 13017119, 756, 819, 706, 1264496, 791, 750, 810, 14861616, 827, 772, 781, 2046292, 826, 731, 730, 5731921, 778, 750, 791, 14992740, 750, 803, 694, 14996058, 704, 836, 705, 11439919, 772, 827, 813, 11572085, 731, 796, 791, 5016708, 827, 781, 813, 1128794, 803, 750, 778, 15127137, 819, 781, 749, 1260380, 754, 756, 705, 13214497, 753, 754, 705, 14070307, 761, 753, 705, 13806882, 836, 834, 705, 10714667, 834, 761, 705, 11372073, 796, 731, 826, 2192003, 793, 778, 791, 12424585, 803, 805, 694, 5785170, 826, 730, 808, 5594148, 730, 729, 808, 4149044, 781, 772, 729, 3224894, 728, 781, 729, 3488585, 729, 772, 808, 7497003, 772, 761, 808, 11502102, 789, 778, 793, 14199193, 778, 789, 815, 13015173, 803, 778, 815, 7165275, 768, 704, 703, 864328, 761, 772, 813, 11699222, 793, 791, 777, 9335653, 791, 796, 777, 4936276, 704, 768, 836, 5000514, 781, 819, 813, 1727362, 765, 826, 808, 1462881, 761, 765, 808, 1000805, 702, 830, 703, 3232106, 830, 768, 703, 998235, 796, 826, 765, 2181969, 835, 830, 702, 2373194, 835, 752, 830, 2039329, 830, 825, 768, 1067113, 752, 825, 830, 1653837, 698, 760, 699, 14646589, 760, 700, 699, 14250550, 700, 760, 701, 13987122, 832, 702, 701, 10172699, 760, 832, 701, 13065257, 832, 760, 790, 12538660, 754, 819, 756, 4947868, 753, 819, 754, 2718365, 819, 753, 813, 2915231, 809, 759, 790, 9055765, 759, 832, 790, 10435097, 832, 759, 702, 9515800, 759, 835, 702, 9271152, 835, 759, 809, 9267550, 752, 788, 780, 2428683, 752, 809, 788, 9468272, 752, 835, 809, 8213063, 763, 793, 777, 8014410, 825, 752, 780, 8018249, 814, 763, 765, 9393991, 795, 814, 765, 9001532, 768, 829, 836, 1000548, 829, 814, 795, 9133110, 761, 795, 765, 7100713, 753, 761, 813, 12557351, 796, 763, 777, 7750209, 763, 796, 765, 8211519, 814, 812, 763, 8999753, 812, 814, 780, 8274489, 829, 831, 836, 1000291, 831, 829, 795, 2248281, 761, 831, 795, 5197885, 825, 779, 768, 6904879, 779, 829, 768, 6576173, 829, 779, 814, 9264950, 779, 825, 780, 9788749, 814, 779, 780, 8079939, 788, 802, 780, 7354667, 802, 812, 780, 2495503, 831, 834, 836, 868450, 834, 831, 761, 2377299, 812, 767, 763, 8932677, 751, 815, 839, 10841699, 767, 804, 763, 3811119, 804, 793, 763, 6176586, 815, 804, 839, 8146246, 804, 767, 839, 9198164, 774, 767, 812, 8866626, 697, 696, 695, 3618358, 805, 697, 695, 4342339, 804, 789, 793, 10383978, 789, 804, 815, 5849670, 751, 764, 805, 1841690, 751, 803, 815, 11897981, 803, 751, 805, 8745841, 802, 798, 812, 6171173, 798, 774, 812, 6959657, 767, 775, 839, 9199192, 774, 775, 767, 1183502, 762, 751, 839, 8475212, 762, 764, 751, 1644568, 775, 762, 839, 1117967, 697, 807, 698, 14251581, 840, 809, 790, 9384726, 809, 840, 788, 8929841, 840, 802, 788, 10057322, 840, 798, 802, 10059120, 787, 807, 697, 7946282, 787, 697, 805, 3947065, 798, 811, 774, 5323055, 811, 775, 774, 854795, 811, 807, 775, 3219480, 840, 811, 798, 8926749, 786, 760, 698, 14514489, 807, 786, 698, 14184243, 760, 786, 790, 12999207, 811, 786, 807, 10632992, 786, 840, 790, 11355165, 786, 811, 840, 10631962, 787, 776, 807, 3091493, 764, 776, 805, 1447189, 776, 787, 805, 1512724, 776, 762, 775, 1052173, 807, 776, 775, 1907224, 46, 478, 47, 15720860, 47, 580, 48, 15720856, 439, 651, 46, 15391646, 296, 580, 47, 15786648, 651, 646, 46, 15260061, 478, 298, 47, 15786651, 646, 468, 46, 15391646, 571, 296, 47, 15786650, 298, 571, 47, 15786650, 46, 468, 478, 15654814, 580, 49, 48, 14864524, 296, 519, 580, 14996886, 45, 496, 439, 13680789, 580, 519, 49, 10651986, 651, 439, 643, 13615253, 296, 571, 519, 14273423, 651, 406, 646, 12957327, 515, 298, 478, 15325851, 468, 646, 233, 12628362, 49, 519, 50, 10188337, 571, 298, 50, 13549449, 298, 515, 50, 11311207, 519, 571, 50, 10518853, 292, 45, 330, 13418132, 439, 496, 643, 12628619, 256, 406, 651, 8741183, 568, 468, 233, 11246711, 256, 651, 643, 9139800, 260, 515, 478, 10325351, 568, 260, 478, 10391658, 646, 406, 233, 9863271, 515, 260, 50, 10253862, 260, 51, 50, 9463835, 51, 568, 233, 7823159, 260, 568, 51, 8150563, 44, 189, 539, 13224391, 52, 51, 233, 8139548, 256, 496, 292, 9667425, 496, 256, 643, 8152643, 406, 52, 233, 7222056, 95, 572, 96, 7623491, 263, 292, 330, 10060646, 93, 664, 94, 2172204, 573, 189, 44, 13158597, 539, 263, 330, 11311749, 256, 292, 52, 8806943, 572, 95, 584, 6571058, 539, 189, 522, 12234402, 292, 263, 52, 8938527, 274, 664, 93, 3028798, 189, 573, 522, 10783869, 96, 572, 289, 7292460, 627, 573, 44, 11511713, 263, 539, 522, 9201238, 572, 584, 384, 8939866, 382, 584, 94, 4401961, 664, 427, 94, 1974824, 380, 263, 522, 7550503, 43, 627, 44, 7566453, 572, 528, 289, 6634272, 573, 380, 522, 7555898, 573, 627, 380, 9534828, 274, 569, 664, 6777448, 341, 528, 572, 9660746, 584, 382, 384, 8216141, 341, 572, 384, 9991260, 664, 569, 427, 2498590, 427, 382, 94, 1645856, 528, 229, 289, 4925976, 627, 624, 380, 7297605, 274, 93, 92, 3289908, 528, 341, 204, 8150080, 229, 528, 204, 4008484, 434, 569, 531, 5917235, 380, 381, 531, 6771506, 382, 341, 384, 7298908, 624, 627, 43, 1644317, 569, 434, 427, 1381139, 341, 578, 204, 6110763, 380, 624, 381, 3944746, 460, 434, 531, 1644827, 229, 343, 289, 6439730, 569, 274, 53, 8282430, 310, 107, 497, 5729659, 531, 569, 53, 7952932, 578, 535, 204, 5190440, 341, 382, 578, 5321255, 43, 42, 358, 4532770, 535, 42, 41, 7819577, 382, 427, 460, 1447190, 427, 434, 460, 1053205, 381, 460, 531, 2236965, 349, 229, 204, 4402722, 358, 42, 535, 8275752, 32, 31, 575, 2705766, 624, 43, 598, 1052950, 343, 537, 289, 8610123, 614, 107, 310, 6052960, 106, 264, 576, 6782347, 537, 97, 289, 10124647, 598, 43, 358, 1579549, 535, 349, 204, 5258037, 382, 632, 578, 5057565, 632, 382, 460, 3547410, 668, 243, 489, 792869, 31, 524, 575, 1389390, 358, 535, 241, 10249007, 241, 535, 578, 9527884, 106, 105, 449, 1909287, 243, 668, 153, 931155, 624, 598, 381, 1381915, 349, 535, 41, 6706248, 632, 241, 578, 10318410, 598, 358, 241, 5323032, 241, 632, 460, 8611105, 598, 241, 460, 3614747, 264, 625, 576, 6648687, 381, 598, 460, 1974051, 104, 103, 181, 1839115, 343, 229, 455, 4605253, 524, 579, 575, 1125963, 41, 40, 208, 11118239, 579, 480, 575, 1383206, 106, 449, 264, 7831950, 421, 40, 39, 11381926, 107, 614, 108, 8669741, 480, 32, 575, 1580329, 243, 153, 99, 921877, 379, 103, 102, 3940627, 105, 104, 181, 657930, 229, 349, 455, 4736323, 53, 274, 92, 8216147, 349, 41, 208, 10065290, 56, 614, 310, 5194027, 436, 40, 421, 9539980, 103, 346, 181, 2692877, 346, 103, 379, 4728340, 617, 524, 31, 994117, 40, 436, 208, 9605775, 343, 642, 537, 12565423, 642, 97, 537, 11842986, 87, 525, 1, 13009741, 525, 2, 1, 13801571, 202, 97, 608, 10725030, 86, 527, 87, 11822897, 116, 343, 455, 12696492, 527, 86, 85, 9061665, 608, 97, 642, 12303025, 527, 525, 87, 12745796, 343, 116, 642, 14538956, 525, 647, 2, 13735001, 647, 3, 2, 13867364, 641, 650, 39, 11250600, 349, 208, 276, 13749182, 349, 116, 455, 12893870, 311, 617, 31, 2376028, 378, 527, 85, 8010781, 208, 436, 423, 4606281, 84, 378, 85, 6828826, 650, 421, 39, 9474189, 208, 465, 276, 10262410, 527, 378, 525, 12020275, 116, 349, 276, 14209733, 608, 642, 244, 8224639, 54, 53, 55, 7747868, 53, 56, 55, 7879453, 83, 82, 633, 8339230, 84, 83, 633, 11428914, 116, 344, 642, 14209733, 642, 635, 244, 11446944, 344, 635, 642, 13222838, 32, 480, 300, 1514279, 344, 116, 276, 14275526, 82, 81, 633, 8602657, 465, 208, 423, 4276286, 448, 628, 379, 6699551, 449, 105, 179, 1974048, 202, 98, 97, 12698820, 635, 344, 594, 9605259, 647, 525, 386, 13075791, 525, 378, 386, 11888947, 650, 436, 421, 4737354, 360, 608, 244, 2106413, 386, 378, 633, 10244389, 614, 56, 441, 8931363, 635, 606, 244, 3421496, 3, 647, 601, 12418382, 217, 544, 162, 10450474, 544, 278, 685, 12624439, 278, 628, 685, 11241253, 81, 386, 633, 10638888, 628, 448, 685, 6373658, 284, 379, 102, 3940886, 635, 594, 606, 2434603, 276, 465, 169, 1776672, 3, 495, 4, 12938554, 489, 243, 109, 1122089, 647, 386, 601, 12549450, 594, 276, 169, 2368808, 108, 614, 441, 8997414, 162, 544, 685, 9530398, 386, 81, 601, 9850663, 178, 105, 181, 592396, 465, 423, 169, 1118743, 346, 533, 181, 4598556, 533, 346, 379, 8276263, 56, 53, 441, 8142109, 448, 162, 685, 6504215, 264, 449, 179, 8020551, 606, 594, 169, 1447965, 601, 81, 364, 10173725, 300, 480, 271, 1382692, 628, 533, 379, 10314034, 81, 622, 364, 9844764, 436, 650, 423, 1382174, 495, 486, 653, 12740919, 3, 118, 495, 13724983, 653, 486, 5, 5983563, 606, 133, 244, 1579810, 544, 217, 565, 13677642, 118, 3, 601, 13198129, 53, 92, 441, 7748380, 133, 360, 244, 1711397, 284, 448, 379, 3810332, 628, 278, 533, 11499830, 202, 608, 604, 8553861, 391, 217, 162, 10841900, 226, 622, 355, 867681, 109, 243, 99, 658191, 278, 544, 565, 12886592, 423, 133, 169, 1053207, 622, 226, 364, 796723, 133, 606, 169, 1382173, 464, 601, 364, 11093022, 486, 286, 5, 3969714, 68, 217, 69, 14462832, 495, 118, 486, 13593143, 150, 226, 355, 933990, 105, 178, 179, 921362, 217, 391, 69, 13538886, 286, 610, 5, 4561847, 464, 118, 601, 11947812, 5, 610, 6, 4628156, 226, 464, 364, 4404268, 98, 202, 201, 4803405, 311, 31, 30, 2641001, 565, 217, 68, 11632212, 608, 360, 604, 4606543, 351, 668, 489, 2184820, 448, 190, 162, 6306327, 416, 300, 271, 1382692, 477, 286, 486, 3508392, 150, 333, 226, 1268097, 629, 63, 223, 8890809, 650, 641, 38, 6974316, 118, 477, 486, 11490617, 247, 150, 355, 867681, 333, 464, 226, 1462128, 247, 355, 80, 866908, 477, 333, 286, 3903149, 333, 477, 602, 2442581, 333, 150, 454, 1730959, 668, 429, 153, 801374, 464, 333, 602, 3291964, 477, 118, 602, 10440497, 118, 464, 602, 10898214, 441, 92, 91, 7288348, 323, 160, 153, 1126216, 286, 333, 454, 3705772, 533, 267, 181, 3874836, 610, 286, 454, 3180200, 533, 278, 565, 10249534, 150, 247, 454, 1334402, 145, 108, 441, 12209958, 610, 188, 6, 4298936, 607, 284, 102, 5581587, 202, 604, 201, 987156, 409, 610, 454, 4493230, 416, 271, 432, 987673, 267, 178, 181, 1511695, 247, 80, 612, 1201275, 284, 446, 448, 6829592, 247, 409, 454, 2192794, 437, 391, 162, 8408095, 446, 190, 448, 6633494, 409, 188, 610, 3837101, 61, 60, 59, 13546351, 79, 236, 80, 932185, 108, 145, 582, 11553315, 133, 423, 570, 921364, 188, 532, 6, 4299192, 190, 437, 162, 7226137, 98, 201, 432, 987156, 38, 641, 37, 1909035, 629, 223, 279, 8294808, 63, 629, 64, 6520204, 409, 247, 612, 1929366, 80, 348, 612, 1268094, 532, 367, 6, 4759741, 99, 410, 100, 7500914, 319, 360, 133, 1645862, 236, 348, 80, 867680, 188, 409, 612, 3245992, 423, 650, 570, 1053207, 101, 607, 102, 4663060, 430, 480, 579, 1590628, 629, 279, 179, 7564370, 663, 441, 91, 10237720, 271, 88, 432, 658448, 533, 565, 267, 8077349, 348, 188, 612, 2455707, 153, 297, 99, 1118743, 300, 416, 33, 4672089, 532, 188, 348, 2983079, 323, 153, 523, 800857, 193, 579, 524, 1064803, 201, 237, 432, 1250329, 354, 565, 68, 10379066, 90, 225, 91, 9450007, 524, 617, 175, 2179162, 663, 145, 441, 11748382, 88, 98, 432, 658190, 391, 240, 69, 13211998, 354, 68, 67, 12158551, 383, 416, 432, 2698035, 236, 79, 665, 866135, 316, 629, 179, 6118749, 367, 532, 273, 4298164, 604, 360, 319, 855571, 521, 225, 90, 9187864, 178, 316, 179, 2238254, 532, 348, 273, 2916772, 79, 78, 665, 867164, 237, 268, 432, 1513502, 359, 649, 279, 8355200, 348, 236, 273, 1532552, 408, 78, 77, 4544100, 145, 213, 582, 12143909, 480, 430, 271, 1656425, 213, 538, 582, 7421741, 604, 237, 201, 789777, 413, 367, 374, 4232886, 64, 66, 65, 3487552, 268, 383, 432, 1776931, 225, 663, 91, 9581334, 565, 354, 267, 8931621, 58, 681, 59, 12822129, 64, 629, 638, 3752782, 681, 61, 59, 13151327, 472, 70, 69, 15328991, 240, 391, 437, 9137495, 273, 236, 665, 1533580, 408, 173, 78, 799827, 190, 574, 437, 7955020, 650, 38, 570, 1513760, 290, 359, 599, 8625062, 66, 354, 67, 12093255, 225, 521, 394, 2567223, 446, 574, 190, 6837057, 213, 145, 663, 11814430, 304, 408, 77, 10986393, 237, 604, 268, 1118743, 78, 173, 665, 801373, 124, 367, 273, 4888756, 179, 279, 57, 10381352, 617, 311, 158, 2441559, 538, 213, 353, 1260880, 196, 178, 267, 1118225, 367, 124, 374, 5282487, 413, 374, 199, 9615301, 538, 353, 337, 1599888, 66, 64, 492, 3026739, 629, 316, 638, 5070444, 268, 604, 383, 1579552, 657, 213, 663, 11027234, 267, 354, 493, 9726490, 173, 408, 304, 4479081, 566, 410, 99, 3948355, 240, 472, 69, 14670803, 494, 489, 109, 1991817, 225, 678, 663, 9254940, 213, 657, 353, 1846325, 290, 649, 359, 9469778, 492, 64, 638, 2631983, 410, 317, 100, 7172208, 121, 475, 70, 15592679, 196, 267, 493, 2366223, 337, 353, 301, 1798552, 607, 588, 284, 9273975, 678, 657, 663, 8141089, 66, 492, 354, 6572326, 225, 657, 678, 2237478, 124, 273, 665, 2522786, 657, 225, 353, 930382, 337, 301, 684, 2325667, 196, 316, 178, 1184277, 595, 304, 77, 11240742, 173, 347, 665, 1267324, 374, 591, 199, 15658214, 467, 173, 304, 10461341, 354, 492, 493, 3482898, 266, 394, 89, 1197676, 596, 121, 70, 15657957, 225, 394, 266, 1133425, 173, 467, 347, 3958913, 574, 240, 437, 12104103, 492, 196, 493, 2367780, 316, 492, 638, 2434603, 88, 271, 615, 932958, 124, 336, 374, 5281456, 560, 595, 77, 12291864, 347, 124, 665, 1928594, 160, 297, 153, 1514018, 688, 416, 383, 3487554, 38, 37, 570, 1645604, 588, 401, 446, 11841188, 446, 401, 574, 12236203, 336, 591, 374, 14935264, 353, 225, 266, 1400196, 671, 407, 72, 7562809, 327, 101, 100, 7960692, 405, 133, 570, 1250587, 196, 492, 316, 1776672, 353, 266, 301, 2061464, 121, 283, 475, 12829113, 317, 327, 100, 7106672, 591, 550, 199, 15522689, 472, 596, 70, 15460577, 319, 133, 405, 1316380, 112, 407, 671, 2050388, 517, 314, 311, 2310233, 121, 596, 419, 13684423, 550, 113, 199, 15653719, 467, 304, 426, 13289147, 279, 649, 57, 10780205, 534, 124, 347, 4030112, 336, 124, 534, 5542058, 311, 314, 158, 3427164, 301, 266, 684, 999265, 429, 668, 351, 2387089, 467, 198, 347, 12895165, 112, 637, 407, 1191483, 604, 688, 383, 2105898, 317, 410, 583, 5658972, 416, 688, 33, 4803930, 351, 489, 682, 1265780, 369, 73, 72, 3888469, 198, 534, 347, 12240326, 283, 121, 419, 10394776, 489, 494, 682, 1262173, 690, 607, 101, 10723480, 198, 467, 426, 14341836, 304, 595, 426, 13217635, 407, 369, 72, 4085848, 153, 429, 523, 1986930, 396, 336, 534, 15263198, 253, 588, 607, 12368047, 336, 396, 591, 15394264, 690, 101, 327, 10657945, 198, 396, 534, 15065562, 290, 599, 57, 10584117, 396, 550, 591, 15455829, 88, 619, 89, 1130596, 688, 604, 319, 1381917, 560, 77, 471, 11765527, 574, 401, 240, 13157562, 396, 198, 426, 14667425, 596, 422, 419, 6711147, 422, 596, 472, 15000026, 77, 76, 471, 11635490, 317, 163, 327, 2829873, 253, 401, 588, 14144458, 472, 240, 577, 15329247, 595, 164, 426, 14597675, 690, 253, 607, 13354942, 560, 164, 595, 14267940, 619, 266, 89, 933474, 550, 396, 164, 15389257, 164, 396, 426, 15059255, 422, 472, 577, 14802904, 637, 112, 308, 6643530, 550, 440, 113, 15720049, 422, 283, 419, 3554119, 517, 311, 30, 4744046, 323, 363, 160, 1325402, 70, 475, 71, 14407887, 62, 58, 57, 12160562, 550, 164, 440, 15521615, 35, 450, 36, 2698811, 240, 401, 324, 14539216, 450, 35, 34, 3225412, 240, 324, 577, 15131611, 266, 373, 684, 1268096, 287, 172, 160, 997721, 599, 62, 57, 9011288, 163, 690, 327, 7697778, 227, 422, 577, 9737363, 499, 401, 253, 14736595, 271, 494, 615, 1066602, 648, 681, 58, 12815200, 450, 34, 33, 3422535, 312, 253, 690, 14605008, 422, 227, 283, 3093312, 401, 499, 324, 14670801, 312, 499, 253, 14802387, 407, 637, 581, 4015396, 373, 109, 684, 1994901, 62, 648, 58, 12615754, 317, 583, 163, 1250844, 312, 690, 163, 9999499, 112, 415, 308, 7695441, 324, 187, 577, 12039598, 570, 37, 520, 1316638, 227, 187, 283, 2764090, 499, 212, 324, 11710115, 37, 36, 520, 2369587, 499, 312, 212, 9802121, 212, 312, 163, 2303274, 560, 258, 164, 14399781, 193, 430, 579, 1527925, 369, 407, 581, 9924381, 283, 187, 170, 2303537, 187, 324, 170, 2829619, 395, 172, 287, 4020333, 324, 212, 170, 1974567, 682, 494, 271, 801114, 475, 283, 71, 6777974, 581, 637, 219, 3943704, 212, 163, 170, 1513761, 369, 516, 73, 8611880, 619, 373, 266, 1466502, 172, 395, 235, 3691625, 440, 110, 113, 15653724, 175, 617, 158, 2506840, 688, 319, 589, 1908775, 239, 450, 33, 4277845, 164, 654, 440, 15455301, 548, 566, 99, 1316380, 36, 450, 520, 1974573, 583, 410, 566, 1382173, 445, 287, 160, 997979, 671, 72, 400, 4936287, 110, 7, 113, 15653979, 250, 682, 271, 1133682, 589, 540, 33, 4935518, 619, 88, 615, 1063000, 540, 239, 33, 4804189, 219, 637, 631, 6638109, 373, 660, 109, 1064798, 548, 112, 671, 4475478, 275, 524, 175, 1527668, 319, 405, 589, 2303535, 405, 570, 520, 1316380, 637, 308, 631, 9334829, 258, 560, 471, 13741088, 73, 516, 74, 3692124, 619, 660, 373, 2650002, 258, 654, 164, 15059249, 424, 415, 112, 2040624, 297, 548, 99, 1382176, 530, 323, 523, 1331315, 172, 297, 160, 2040879, 109, 660, 615, 868451, 275, 193, 524, 1199477, 415, 514, 308, 11048057, 76, 313, 471, 13148708, 681, 648, 62, 11557177, 450, 239, 520, 2171693, 418, 76, 75, 13544494, 654, 110, 440, 15455567, 395, 287, 171, 11510919, 660, 619, 615, 1195612, 514, 235, 308, 11244407, 452, 369, 581, 6184515, 163, 566, 170, 1184795, 581, 219, 659, 2173740, 235, 395, 171, 11707523, 405, 540, 589, 3224639, 553, 231, 75, 7700819, 239, 513, 520, 4145744, 163, 583, 566, 987416, 513, 540, 405, 3422275, 369, 452, 516, 1461863, 424, 172, 235, 1779768, 513, 405, 520, 3093054, 530, 363, 323, 1664653, 445, 687, 287, 10656664, 618, 314, 517, 9407592, 389, 258, 471, 13940009, 494, 109, 615, 1135223, 231, 418, 75, 12887863, 553, 75, 74, 7699533, 314, 618, 158, 9407612, 654, 258, 329, 14861360, 400, 72, 71, 3751758, 561, 283, 170, 1842985, 258, 389, 329, 14531883, 418, 313, 76, 13412395, 287, 687, 171, 11572311, 363, 445, 160, 1392734, 452, 581, 659, 1000027, 295, 219, 631, 7297831, 514, 415, 424, 4408908, 516, 553, 74, 3497060, 529, 433, 30, 12033101, 235, 590, 308, 11633431, 514, 424, 235, 1974828, 389, 176, 329, 10856788, 424, 112, 548, 3685450, 7, 110, 282, 15390299, 283, 561, 71, 2764605, 308, 590, 631, 11501847, 231, 553, 325, 3896693, 516, 452, 326, 3168615, 313, 680, 471, 12428611, 644, 517, 30, 10981963, 553, 516, 326, 9663529, 219, 242, 659, 3154700, 429, 351, 523, 2325153, 172, 424, 297, 2172466, 654, 128, 110, 15323741, 155, 235, 171, 11699478, 481, 231, 325, 9009720, 166, 389, 471, 5936517, 231, 481, 418, 3900039, 461, 654, 329, 14927165, 566, 561, 170, 1184796, 433, 504, 30, 12229688, 504, 644, 30, 12952889, 548, 671, 400, 5001312, 562, 452, 659, 6051115, 687, 445, 463, 11840152, 295, 242, 219, 6571808, 29, 542, 529, 2705767, 683, 176, 389, 5870736, 171, 687, 503, 11699222, 452, 562, 326, 10450461, 325, 553, 326, 8745516, 590, 295, 631, 11436053, 185, 7, 282, 12035173, 185, 8, 7, 13219936, 680, 166, 471, 5213326, 235, 155, 590, 11633686, 351, 586, 523, 2193564, 562, 325, 326, 7107148, 546, 313, 418, 7769458, 546, 680, 313, 11443526, 542, 518, 529, 5859424, 586, 351, 682, 1863316, 242, 562, 659, 4013329, 557, 542, 29, 1192530, 250, 210, 682, 1597833, 656, 445, 363, 4616596, 461, 128, 654, 14993239, 110, 272, 282, 13476727, 128, 122, 110, 14661519, 122, 272, 110, 14330516, 166, 683, 389, 5805203, 463, 445, 318, 13487042, 445, 656, 318, 10529454, 557, 29, 28, 796995, 679, 461, 329, 10527594, 503, 687, 611, 11699478, 687, 463, 611, 12556577, 325, 562, 242, 2904142, 529, 518, 433, 11769670, 155, 171, 503, 11633686, 481, 325, 621, 2647674, 561, 400, 71, 2698554, 210, 586, 682, 1796238, 481, 366, 418, 1928333, 176, 683, 485, 9084790, 679, 176, 485, 7507855, 210, 430, 193, 1663110, 586, 530, 523, 935015, 526, 175, 158, 11448492, 403, 28, 27, 1194589, 518, 542, 342, 10914624, 295, 590, 567, 10122787, 566, 548, 561, 1513762, 542, 557, 616, 1850446, 618, 517, 332, 12032587, 342, 542, 616, 9204280, 618, 414, 158, 11898923, 325, 242, 621, 1925500, 453, 295, 567, 1922925, 295, 453, 242, 9268771, 366, 546, 418, 2126223, 557, 28, 403, 532790, 546, 166, 680, 3180706, 526, 388, 175, 10725287, 388, 275, 175, 2710909, 366, 481, 621, 1530489, 517, 644, 332, 12097853, 414, 526, 158, 11901538, 297, 424, 548, 2566968, 545, 554, 27, 3296354, 554, 403, 27, 1128796, 210, 193, 586, 867422, 299, 618, 332, 12096804, 618, 299, 392, 12556062, 414, 618, 392, 12226844, 590, 689, 567, 5595728, 155, 689, 590, 8417327, 545, 447, 194, 2047320, 518, 249, 433, 11900720, 518, 342, 249, 11637298, 447, 206, 194, 925228, 556, 545, 194, 2770009, 26, 447, 545, 2444911, 557, 686, 616, 1853535, 686, 557, 677, 1000809, 677, 557, 403, 933212, 509, 563, 194, 1523035, 563, 556, 194, 1389906, 206, 509, 194, 1778728, 683, 303, 485, 10720851, 683, 166, 303, 5278355, 363, 530, 119, 2192538, 656, 363, 119, 6524063, 459, 206, 447, 4665392, 26, 459, 447, 6250863, 556, 554, 545, 1785694, 122, 128, 461, 14199190, 309, 122, 461, 13475215, 193, 530, 586, 935531, 672, 21, 20, 13856052, 21, 672, 22, 14119222, 552, 19, 18, 14778947, 19, 552, 20, 14778689, 674, 552, 18, 14647875, 636, 13, 12, 4343112, 674, 17, 552, 14318914, 331, 428, 157, 5128252, 238, 331, 157, 3288363, 151, 469, 428, 11685158, 299, 644, 504, 13807401, 644, 299, 332, 13280806, 120, 299, 500, 14597676, 561, 548, 400, 1711398, 469, 285, 428, 12012580, 15, 14, 13, 3749944, 636, 15, 13, 4539975, 433, 249, 504, 13873967, 249, 299, 504, 14466605, 299, 249, 500, 14729777, 151, 652, 238, 8793878, 331, 652, 428, 4074278, 652, 151, 428, 8992795, 597, 115, 209, 1381138, 597, 222, 115, 1973532, 11, 462, 12, 3750459, 277, 120, 476, 10121495, 277, 438, 371, 7493147, 438, 277, 476, 1655893, 611, 299, 120, 14004514, 17, 444, 552, 14055487, 444, 451, 552, 14383422, 249, 342, 500, 11636263, 672, 404, 22, 13986866, 335, 473, 361, 8342854, 473, 411, 148, 4729398, 438, 288, 371, 8544023, 547, 555, 479, 9393739, 9, 8, 397, 7297636, 222, 585, 115, 3092014, 645, 597, 157, 2956569, 597, 645, 222, 3091241, 222, 645, 285, 5127481, 428, 645, 157, 7158314, 285, 645, 428, 10174241, 136, 238, 157, 2497562, 597, 136, 157, 1710359, 306, 114, 397, 9402482, 114, 502, 209, 9921370, 9, 251, 10, 5919325, 251, 9, 397, 4866375, 245, 438, 476, 867675, 245, 130, 438, 868450, 503, 611, 120, 12621338, 414, 388, 526, 12828599, 623, 634, 462, 4276288, 634, 636, 12, 4672078, 462, 634, 12, 3947579, 252, 491, 149, 7954466, 228, 377, 490, 7823145, 205, 536, 403, 934244, 536, 677, 403, 934243, 536, 205, 658, 1067116, 177, 536, 658, 1067364, 563, 205, 403, 933987, 554, 563, 403, 665922, 563, 509, 205, 1000296, 670, 270, 352, 11552286, 411, 474, 148, 3218468, 474, 411, 197, 4205616, 613, 473, 335, 8213587, 473, 613, 411, 6374479, 453, 567, 117, 1133422, 512, 453, 117, 1200497, 288, 559, 371, 3952450, 484, 559, 288, 1983315, 130, 456, 438, 999777, 456, 288, 438, 3229776, 246, 547, 502, 9788755, 547, 246, 555, 10051156, 246, 114, 306, 12618107, 321, 555, 662, 12751757, 321, 182, 399, 10912896, 182, 321, 662, 11964041, 368, 547, 165, 4075053, 547, 368, 502, 8081482, 502, 368, 209, 4403245, 368, 597, 209, 920588, 597, 368, 165, 920588, 185, 306, 397, 4403513, 8, 185, 397, 7164765, 322, 501, 255, 7230293, 474, 501, 148, 2562591, 501, 474, 255, 5456454, 126, 322, 255, 9395287, 322, 126, 479, 9263443, 587, 462, 115, 3223085, 585, 587, 115, 2498333, 587, 623, 462, 4473667, 136, 259, 238, 1709846, 547, 280, 165, 6374208, 280, 547, 479, 9724249, 126, 280, 479, 9790301, 192, 11, 10, 2566186, 462, 192, 115, 1776153, 11, 192, 462, 1775897, 115, 192, 209, 1512725, 167, 335, 361, 3809566, 303, 166, 402, 3308183, 443, 228, 490, 3754831, 245, 609, 130, 868449, 609, 245, 476, 1392983, 507, 277, 371, 8938005, 277, 507, 120, 10844950, 507, 503, 120, 11436566, 193, 275, 442, 1333889, 393, 634, 623, 4736325, 634, 393, 636, 4473922, 444, 393, 451, 11884082, 451, 393, 203, 8209460, 393, 623, 203, 4537916, 134, 177, 675, 9788493, 177, 134, 491, 9789004, 252, 339, 412, 8741911, 339, 252, 149, 7166760, 252, 338, 491, 6185031, 338, 536, 177, 1789287, 338, 252, 412, 6772539, 536, 338, 412, 1066594, 491, 630, 149, 10058789, 630, 443, 149, 3362894, 443, 630, 228, 7695931, 205, 254, 658, 1197417, 509, 254, 205, 1065572, 224, 686, 677, 867420, 224, 536, 412, 1133938, 536, 224, 677, 999264, 686, 131, 616, 6444330, 131, 342, 616, 8940843, 339, 144, 412, 9333269, 144, 339, 498, 7234098, 556, 563, 554, 996180, 666, 123, 469, 13459499, 123, 285, 469, 13459755, 24, 132, 25, 9844507, 151, 488, 469, 12209697, 488, 666, 469, 12538403, 666, 488, 670, 12407075, 488, 270, 670, 11552286, 404, 558, 22, 13131049, 558, 23, 22, 12670759, 23, 558, 24, 10764317, 453, 281, 242, 9792536, 281, 453, 512, 8416044, 242, 281, 621, 3564643, 603, 366, 621, 5141602, 281, 603, 621, 5788486, 603, 281, 512, 8152624, 385, 216, 551, 4146241, 216, 372, 551, 6441257, 216, 385, 549, 5787969, 230, 512, 117, 1001578, 559, 230, 117, 935014, 484, 230, 559, 867418, 141, 456, 130, 1263194, 377, 141, 490, 4608331, 183, 484, 288, 6707243, 456, 183, 288, 8875036, 168, 255, 197, 8998469, 168, 126, 255, 9196108, 228, 356, 377, 9330739, 207, 431, 197, 9525320, 138, 366, 551, 4087377, 138, 372, 402, 1851999, 372, 138, 551, 3295821, 185, 655, 306, 5388352, 655, 182, 662, 6902613, 182, 655, 282, 5456201, 510, 501, 322, 7362392, 510, 322, 479, 8541261, 375, 451, 203, 10043685, 587, 375, 203, 6368287, 375, 222, 285, 6042916, 375, 585, 222, 4406066, 375, 587, 585, 6108451, 259, 127, 234, 789002, 127, 280, 234, 789002, 127, 136, 597, 1183759, 127, 597, 165, 920331, 280, 127, 165, 1117710, 192, 293, 209, 3353129, 114, 293, 397, 11899270, 293, 251, 397, 8153448, 248, 167, 361, 4400421, 167, 248, 485, 8340812, 372, 291, 402, 7093822, 291, 303, 402, 4799808, 303, 291, 485, 5520954, 291, 167, 485, 7946819, 609, 302, 130, 934757, 302, 443, 490, 1393504, 141, 302, 490, 1459814, 302, 141, 130, 999520, 339, 302, 498, 1329508, 443, 302, 149, 1459812, 302, 339, 149, 1524570, 294, 609, 476, 8479265, 294, 120, 500, 11043357, 120, 294, 476, 9924889, 611, 362, 299, 14201891, 392, 362, 564, 13938721, 299, 362, 392, 14004514, 220, 507, 371, 1852246, 507, 220, 503, 11173654, 463, 362, 611, 14004257, 16, 393, 444, 9258285, 16, 444, 17, 11950384, 134, 315, 491, 9788489, 315, 630, 491, 10385457, 387, 257, 177, 8280657, 177, 257, 675, 9198414, 620, 257, 387, 4337452, 600, 144, 498, 2444634, 294, 600, 609, 4802103, 600, 294, 500, 9530652, 342, 600, 500, 10517794, 131, 600, 342, 8874021, 224, 376, 686, 2245708, 376, 131, 686, 5851431, 376, 224, 412, 5332559, 144, 376, 412, 9597470, 376, 600, 131, 6835225, 221, 672, 20, 14316343, 221, 404, 672, 13855025, 404, 221, 352, 12670245, 552, 221, 20, 14646588, 123, 221, 552, 14382391, 357, 666, 670, 12472611, 357, 123, 666, 13459499, 357, 221, 123, 13854510, 221, 357, 352, 13130536, 184, 404, 352, 11684128, 132, 184, 352, 10435097, 184, 132, 24, 9975320, 184, 558, 404, 12012577, 558, 184, 24, 10369563, 620, 215, 483, 4922128, 487, 151, 238, 9581849, 259, 487, 238, 5779490, 487, 470, 142, 9072229, 487, 259, 470, 2170654, 248, 309, 679, 8676456, 309, 180, 269, 12420215, 122, 309, 269, 13476506, 180, 309, 361, 10513761, 309, 248, 361, 5976879, 366, 305, 551, 8741152, 603, 305, 366, 8218415, 305, 385, 551, 1000025, 305, 230, 385, 867675, 305, 603, 512, 1854563, 230, 305, 512, 934242, 411, 135, 197, 4993849, 613, 135, 411, 6439495, 385, 307, 549, 2768454, 230, 307, 385, 800592, 640, 141, 377, 7430190, 141, 640, 456, 5005918, 605, 259, 234, 789259, 676, 390, 168, 8077626, 390, 605, 168, 3547422, 259, 390, 470, 2232846, 605, 390, 259, 855053, 211, 676, 365, 5516070, 265, 211, 365, 4398616, 417, 425, 207, 5714992, 356, 425, 377, 9722697, 661, 431, 207, 8472638, 425, 661, 207, 6042929, 661, 425, 356, 5519156, 546, 138, 402, 1531262, 501, 159, 148, 2824223, 510, 159, 501, 2563104, 159, 473, 148, 4532533, 159, 180, 473, 7884367, 180, 159, 269, 8542551, 555, 482, 479, 8933448, 482, 510, 479, 8148565, 482, 321, 399, 9596778, 321, 482, 555, 10908524, 140, 375, 285, 10766889, 375, 140, 451, 12605228, 123, 140, 285, 13722926, 451, 140, 552, 14250809, 140, 123, 552, 14382391, 272, 122, 269, 14068385, 182, 272, 399, 11963782, 272, 182, 282, 8810598, 146, 508, 442, 10397350, 388, 146, 442, 10462372, 146, 392, 564, 13082405, 146, 414, 392, 12490294, 146, 388, 414, 13420735, 463, 420, 362, 14136097, 362, 420, 564, 13872673, 567, 689, 117, 1133420, 689, 155, 117, 1067370, 315, 466, 593, 6830902, 466, 315, 134, 8671556, 466, 334, 593, 8145477, 315, 511, 630, 9724232, 630, 511, 228, 9858867, 511, 356, 228, 9526601, 143, 431, 593, 8802372, 334, 143, 593, 8473411, 143, 334, 365, 8077366, 143, 676, 168, 8668989, 676, 143, 365, 7683637, 143, 168, 197, 8997953, 431, 143, 197, 9132367, 466, 345, 334, 7159613, 345, 466, 134, 6242623, 186, 265, 365, 2167568, 334, 186, 365, 3283735, 345, 186, 334, 4071710, 111, 620, 387, 1117711, 111, 669, 340, 2036498, 669, 111, 509, 1249813, 254, 111, 387, 2303015, 111, 254, 509, 1581610, 350, 302, 609, 868963, 302, 350, 498, 935273, 600, 350, 609, 1065052, 350, 600, 498, 1066342, 191, 215, 370, 10126714, 191, 328, 214, 10520702, 215, 191, 214, 9863801, 488, 320, 270, 10566681, 191, 320, 328, 8404268, 139, 265, 214, 9466213, 328, 139, 214, 10589837, 320, 139, 328, 9325108, 667, 261, 340, 10391432, 206, 667, 669, 6240304, 669, 667, 340, 7027246, 667, 262, 261, 9529952, 261, 161, 370, 7743252, 161, 191, 370, 8136723, 262, 161, 261, 8072474, 216, 592, 372, 6436402, 458, 592, 216, 9327172, 592, 458, 135, 9853512, 135, 458, 197, 10051149, 458, 207, 197, 9919820, 458, 417, 207, 8078139, 673, 230, 484, 932698, 673, 307, 230, 2112331, 168, 639, 126, 8998983, 605, 639, 168, 7094844, 639, 605, 234, 3417123, 280, 639, 234, 3153951, 639, 280, 126, 8212813, 435, 390, 676, 4464407, 211, 435, 676, 7288110, 390, 435, 470, 5185811, 470, 435, 142, 7491143, 435, 211, 265, 7087639, 425, 147, 377, 9529129, 147, 425, 183, 9397796, 147, 640, 377, 9267739, 147, 183, 456, 8807706, 640, 147, 456, 9005344, 174, 159, 510, 2956580, 174, 482, 399, 5521475, 482, 174, 510, 4470845, 159, 174, 269, 5124669, 272, 174, 399, 7427927, 174, 272, 269, 10845560, 137, 146, 564, 14275785, 119, 530, 508, 2388886, 530, 193, 442, 1334660, 508, 530, 442, 1994129, 420, 156, 119, 14407887, 156, 463, 318, 14406849, 156, 420, 463, 12820296, 129, 119, 508, 12434357, 129, 420, 119, 14407630, 137, 129, 508, 13684165, 420, 129, 564, 13020018, 129, 137, 564, 14473423, 220, 200, 503, 7760448, 200, 155, 503, 8153395, 559, 200, 371, 933982, 200, 220, 371, 934497, 200, 559, 117, 935270, 155, 200, 117, 1001063, 511, 195, 356, 6175796, 195, 661, 356, 4270118, 195, 315, 593, 5254697, 195, 511, 315, 7488830, 431, 195, 593, 7947068, 661, 195, 431, 6108208, 154, 620, 483, 723210, 620, 154, 257, 1051918, 257, 154, 675, 4074281, 154, 345, 675, 1380112, 626, 215, 620, 3937550, 111, 626, 620, 920332, 626, 111, 340, 3085328, 398, 487, 142, 9453095, 398, 320, 488, 9843991, 398, 488, 151, 10961437, 487, 398, 151, 9909784, 125, 139, 320, 9599085, 125, 398, 142, 9003863, 398, 125, 320, 9056025, 139, 125, 265, 10655630, 435, 125, 142, 10260101, 125, 435, 265, 8803653, 132, 506, 25, 9122842, 506, 262, 459, 9066571, 506, 161, 262, 7874324, 161, 232, 191, 8595987, 320, 232, 270, 10040855, 232, 320, 191, 8924180, 270, 232, 352, 10960667, 232, 132, 352, 10434841, 232, 506, 132, 9646614, 506, 232, 161, 8530451, 541, 592, 135, 7553595, 592, 541, 372, 8537918, 541, 613, 335, 7948612, 541, 135, 613, 9131083, 541, 291, 372, 9195589, 291, 541, 167, 7815232, 457, 216, 549, 8476993, 457, 458, 216, 8604481, 307, 457, 549, 7623988, 183, 218, 484, 6903853, 218, 673, 484, 5920319, 425, 218, 183, 9461559, 156, 656, 119, 12566457, 656, 156, 318, 14144716, 505, 186, 345, 854538, 154, 505, 345, 591881, 265, 505, 214, 6627858, 186, 505, 265, 1969675, 505, 483, 214, 5381137, 215, 152, 370, 10128002, 626, 152, 215, 7816762, 152, 261, 370, 9730415, 261, 152, 340, 10259331, 152, 626, 340, 8212034, 26, 506, 459, 9271159, 506, 26, 25, 8010541, 543, 425, 417, 7622729, 543, 218, 425, 9657160, 458, 543, 417, 6502964, 457, 543, 458, 7685438, 218, 543, 673, 9002286, 673, 543, 307, 8673834, 543, 457, 307, 9329219, 254, 387, 177, 6507338, 254, 177, 658, 3360089, 393, 16, 636, 5323320, 16, 15, 636, 4470840, 138, 546, 366, 1860224, 166, 546, 402, 2192533, 206, 669, 509, 2236963, 459, 262, 206, 10258560, 262, 667, 206, 9862260 } }
MR = { v = { -67, 863, 295, -90, 837, 299, -93, 793, 308, -77, 730, 310, -53, 703, 304, -47, 670, 292, -27, 630, 161, -57, 617, 140, -93, 580, 173, -110, 537, 165, -107, 510, 289, -157, 460, 291, -323, 327, 283, -340, 303, 283, -387, 83, 302, -410, 27, 303, -403, 3, 298, -417, -27, 296, -420, -77, 299, -400, -110, 300, -370, -113, 299, -367, -123, 156, -417, -183, 154, -420, -237, 155, -367, -337, 89, -370, -380, 21, -363, -397, 28, -323, -430, 30, -300, -467, -58, -320, -583, 23, -377, -587, -142, -540, -577, -268, -730, -507, -253, -727, -540, -177, -703, -563, -142, -653, -590, -109, -563, -607, -84, 523, -637, 228, 637, -617, 170, 700, -593, 101, 723, -577, 129, 730, -553, 157, 587, -613, 244, 330, -603, 151, 330, -577, 165, 323, -573, 169, 327, -553, 163, 317, -530, 157, 303, -520, 145, 290, -380, 156, 303, -360, 149, 303, -330, 137, 280, -300, 178, 280, -153, 255, 250, -107, 240, 180, 47, 31, 167, 133, -28, 167, 247, 38, 173, 260, 108, 190, 263, 104, 197, 283, 118, 203, 380, 183, 213, 387, 9, 260, 390, -8, 300, 380, -26, 380, 330, -75, 500, 240, -105, 510, 223, -114, 553, 190, -115, 573, 193, -104, 613, 147, -93, 623, 147, -93, 633, 160, -101, 653, 153, -136, 677, 157, -145, 683, 163, -147, 677, 197, -147, 623, 253, -115, 627, 277, -116, 557, 327, -103, 417, 460, -66, 273, 540, 45, 213, 587, 104, 160, 603, 289, 163, 640, 334, 177, 653, 338, 167, 677, 335, 177, 683, 309, 187, 707, 299, 187, 737, 305, 160, 753, 329, 160, 767, 350, 180, 797, 350, 180, 817, 350, 163, 847, 346, 157, 850, 344, 147, 833, 350, 137, 833, 350, 97, 877, 331, 53, 897, 312, 13, 897, 297, -80, -30, 47, -20, -17, 20, 33, -20, 60, 130, -173, 264, 150, -237, 246, 160, -313, 172, 150, -320, 125, 140, -353, 140, 150, -380, 151, 167, -400, 141, 177, -450, 79, 177, -550, 35, 187, -570, 39, 183, -600, 72, -170, -593, -115, -173, -583, -136, -193, -580, -80, -190, -557, -87, -180, -543, -101, -177, -500, -99, -213, -387, -14, -210, -337, 25, -220, -317, 16, -257, -290, 89, -277, -227, 165, -100, -40, 60, -157, 290, 241, -157, 260, 99, -180, 177, 34, -197, 67, 51, -290, -40, 116, -300, -43, 287, -303, -13, 302, -287, 30, 303, -287, 60, 302, -230, 240, 287, -170, 287, 286, 103, 577, 304, 43, 753, 350, 0, 557, 283, -33, 673, 307, 40, 313, 226, -147, 320, 300, 150, 750, 340, 30, 660, 347, -60, 107, 97, 0, 740, 350, -167, 430, 307, -280, -360, 72, 113, 573, 300, 117, 423, 241, 47, 483, 298, 73, 743, 350, 80, 697, 350, 23, 717, 350, 187, -340, 180, 0, 690, 344, 300, 500, 39, 47, 73, 62, 273, -353, 171, 43, 597, 308, 147, 527, 271, 127, 693, 350, 133, 307, 153, 120, 687, 350, 57, 597, 317, 63, 590, 313, 147, 633, 324, 140, 440, 243, 93, 820, 350, 153, 460, 244, -90, 353, 293, -170, 390, 322, -70, 310, 234, 117, 730, 350, 157, 563, 251, 37, 543, 291, 70, 773, 350, 257, 400, 2, 20, 797, 350, -20, 517, 289, 93, 810, 350, -17, 710, 345, -243, -597, -5, 47, 450, 294, 120, 763, 350, 123, 550, 283, 63, 533, 304, 153, 717, 332, 560, 317, -100, 237, -607, 157, 273, -503, 77, -27, 653, 304, 200, -347, 184, 60, 720, 350, 300, 487, 44, 147, 667, 341, -30, 727, 350, 163, 467, 233, 110, 640, 345, 237, 450, 70, 20, 763, 350, 7, 640, 327, 87, 660, 350, 563, 307, -97, -57, 97, 93, 173, -613, 81, 23, 737, 350, 233, -393, 181, -40, 753, 350, 173, 473, 215, -53, 87, 91, -27, 573, 261, 150, 370, 204, 127, 313, 159, -30, 243, 185, 103, 747, 350, -267, -350, 69, 297, 470, 48, 57, 637, 348, 390, 337, -67, -47, 67, 87, 123, 123, 31, -53, 720, 330, 63, 757, 350, 37, 697, 350, -220, 383, 305, 97, 553, 287, 150, 697, 337, 130, 747, 350, 210, -500, 68, 37, 450, 293, 3, 723, 350, 40, 67, 62, 123, 613, 324, 177, 583, 121, -270, -543, 53, -243, -540, 41, -23, 740, 350, 170, 33, 69, -53, 543, 242, 3, 573, 261, 540, 313, -84, 130, 517, 284, 90, 723, 350, 107, 480, 283, -10, 37, 79, 143, 580, 292, -260, -343, 66, 103, 330, 199, -227, -607, -5, 133, 713, 350, 180, 333, 171, 237, -363, 186, 287, -567, 186, -300, -593, 33, 197, 570, 126, -287, -367, 71, -137, 353, 318, 267, -427, 119, 57, 557, 272, 563, 297, -91, 410, 450, -57, 43, 773, 350, 160, 23, 99, 400, 340, -60, -273, -393, 68, 113, 290, 154, -90, 177, 122, -20, 290, 222, -303, 177, 320, 180, 453, 223, -247, -317, 33, -113, -43, 76, -363, -370, 22, 117, 803, 350, -57, 733, 337, 263, -340, 175, -17, 590, 234, -263, -417, 46, -197, 420, 295, -23, 320, 245, 90, 800, 350, 360, -617, 147, 293, 460, 48, 90, 400, 250, 403, 440, -44, -277, -210, 173, 127, 630, 330, 47, 147, 100, 150, 10, 128, -107, 33, 85, 13, 663, 341, 140, 643, 334, 110, 73, 59, 160, 577, 239, 37, 623, 328, 100, 613, 334, 77, 623, 344, 97, 680, 350, 60, 740, 350, 20, 517, 298, 550, 237, -86, 187, 430, 222, -13, 640, 320, 10, 617, 297, 177, 427, 230, 117, 820, 350, 220, -517, 79, -227, -97, 148, -23, 440, 320, -307, -373, 69, 167, 737, 317, 287, 450, 47, 140, -163, 269, -267, -480, -54, -293, -373, 69, 10, 470, 299, 143, 547, 272, 393, 430, -33, 227, -400, 176, 67, 250, 160, 143, 563, 269, 143, 760, 350, -250, -377, 63, -33, 613, 130, 330, 500, 3, 480, 297, -70, 87, 737, 350, 117, 843, 350, 237, 413, 28, 187, 560, 137, 273, -327, 166, 110, 717, 350, 43, 743, 350, 260, 433, 46, 113, 700, 350, -43, 737, 350, 143, 617, 314, 223, -527, 90, 140, 0, 144, 277, 440, 46, 210, 523, 135, 273, -160, 263, 60, 440, 284, -297, -533, 40, 53, 760, 350, 173, 323, 171, 117, 540, 292, 37, 763, 350, -10, 683, 339, 90, 593, 321, 87, 310, 196, 200, 523, 143, 157, 413, 233, 13, 747, 350, 47, 397, 271, 167, 277, 136, -27, 557, 271, -303, -63, 290, 530, 263, -82, -320, 57, 325, 260, -413, 135, -57, 567, 219, -57, 27, 67, 197, -383, 181, -377, 80, 310, 173, 507, 202, 53, 543, 292, 127, 563, 285, -343, 187, 308, -20, 600, 205, -147, 117, 63, 233, -350, 187, -360, 0, 316, -103, 327, 259, 387, 420, -27, -367, 77, 318, 213, -363, 186, -343, -380, 44, 93, 90, 49, -410, -597, -75, -13, 617, 191, 130, 487, 266, 67, 670, 350, 120, 207, 78, 250, -477, 89, 257, -170, 278, -70, 723, 314, -323, -393, 57, 43, 727, 350, 67, 290, 193, -160, -597, -74, 73, 547, 293, -100, 133, 99, 113, 367, 214, -357, 73, 324, -237, -333, 39, 150, -137, 265, 177, -367, 173, -180, 363, 323, 30, -600, -6, 27, 753, 350, 93, 780, 350, 20, 343, 254, 23, 640, 331, 163, 707, 316, -233, 250, 295, -63, 117, 101, 273, -563, 184, 20, 627, 321, 43, 510, 303, -587, -590, -122, 10, 103, 91, -37, 583, 232, -17, 730, 350, 167, 90, -38, 243, -177, 286, -557, -600, -87, 430, 330, -60, -293, 243, 318, -193, 397, 313, -347, 70, 326, 30, 167, 116, 340, -613, 98, 467, 370, -62, 583, 193, -100, 163, 373, 211, -3, 730, 350, 110, 430, 251, 60, 40, 66, -317, -600, -29, -43, 717, 338, 380, 413, -24, 10, 793, 350, 140, 687, 350, 17, 683, 350, -3, 760, 350, 27, 570, 267, 127, 663, 350, 7, 510, 293, -250, 317, 318, 80, 797, 350, 53, 750, 350, 153, 677, 340, 107, -50, 167, -250, -560, 50, 0, 307, 233, 47, 430, 280, 10, 557, 283, 107, 667, 350, -110, 320, 250, -23, 670, 323, 503, -630, 218, 87, 120, 63, 153, -613, 84, 10, 733, 350, 33, 743, 350, -130, 380, 325, 137, 153, 28, 193, 307, 139, 27, 557, 273, -20, 690, 330, -180, -23, 117, 87, 423, 261, -60, 327, 250, 110, 560, 288, 80, 563, 271, 580, 263, -85, -237, -463, -40, -267, -363, 65, 150, 650, 339, 147, 260, 127, -233, -477, -56, 570, 270, -84, -290, -557, 50, 127, 590, 307, -250, -497, -28, -153, 347, 319, -313, -133, 180, 37, 487, 299, -130, 330, 298, 373, 407, -23, 233, -180, 291, 157, 357, 202, 127, 833, 350, 10, 453, 298, 23, 540, 294, -243, 310, 319, -230, -383, 35, -697, -553, -157, -657, -563, -194, 73, 733, 350, -30, 717, 350, -250, -350, 56, 243, -567, 161, 643, 203, -120, -313, 103, 323, 137, 700, 350, 53, 580, 279, -367, -167, 185, 77, 603, 329, 157, 303, 168, -277, -373, 67, 113, 620, 332, 260, -397, 165, -70, 133, 108, 247, -487, 81, -87, 90, 85, 213, 410, 45, -323, 103, 324, 180, 343, 179, 197, -360, 182, -63, 717, 317, -90, 530, 175, -80, 63, 82, -50, 610, 145, -13, 577, 265, 177, 390, 214, 127, 387, 214, 190, -417, 128, 200, 367, 180, 187, -357, 177, 170, -97, 250, -203, -607, -5, 17, 330, 247, -37, 307, 234, -53, 530, 277, 287, -320, 144, 167, -353, 161, -230, 400, 286, -323, -200, 206, 133, 577, 296, -33, 533, 275, 160, -620, 103, -33, 363, 276, 247, -433, 126, 197, 460, 157, -177, -610, 6, -3, 787, 350, 0, 173, 128, 130, 800, 350, -333, -207, 209, 120, 750, 350, 10, 67, 77, 13, -603, -1, -10, 747, 350, 333, -620, 157, 253, -613, 139, 50, 620, 333, -40, 573, 243, -290, 297, 317, 320, 503, 12, 0, 500, 294, 197, -410, 142, -343, -60, 311, 320, 413, 8, -7, -610, 30, 3, 750, 350, 10, 757, 350, -343, -73, 307, -110, 347, 300, -320, -87, 155, -350, 123, 318, 27, 807, 350, 103, 803, 350, -17, 130, 109, 127, 330, 174, 110, 690, 350, 50, 793, 350, 277, 467, 60, 117, 607, 323, 157, 443, 243, -110, 297, 206, 57, 330, 231, 550, 257, -82, 67, 67, 56, 143, 590, 297, 317, 460, 31, -237, 303, 318, 173, 717, 314, 57, 770, 350, 67, 787, 350, 73, 803, 350, 163, 723, 320, 70, 310, 207, 133, 97, 12, 43, 123, 90, 220, -240, 273, 113, 743, 350, 280, -483, 65, 173, -193, 291, -320, -277, 177, -157, 250, 91, 103, 703, 350, 127, 470, 269, -147, 377, 325, 147, 290, 156, 320, -623, 156, 187, 530, 166, 27, 700, 350, 97, 670, 350, 157, 620, 311, -630, -583, -118, 350, 373, -40, 13, 647, 332, 133, 553, 276, 313, -617, 157, 127, 817, 350, 30, 613, 315, 530, 240, -91, 60, 703, 350, -100, 73, 76, 617, -603, 243, 40, 633, 337, 103, 733, 350, 153, 320, 178, 47, 710, 350, 17, 600, 272, 33, 593, 279, 257, -530, 156, 3, 677, 343, 250, 413, 23, -297, 50, 310, -217, 410, 288, 277, 407, 10, 73, 207, 120, -150, -597, -50, -323, -383, 59, 273, 427, 36, -77, -600, -9, 100, 657, 350, -283, -83, 154, 13, 567, 267, 130, -617, 88, 167, 567, 228, 153, 640, 328, -337, -23, 313, -210, -450, -52, 37, 303, 220, -343, 43, 333, -147, 87, 57, 157, 590, 282, -267, 347, 301, 127, 447, 260, 187, -170, 295, 43, -620, 69, -70, 760, 328, -17, 537, 282, 417, 377, -46, 107, 317, 184, 243, -353, 184, -160, 363, 324, 50, -607, 48, 117, 590, 310, 193, 410, 209, -197, 317, 317, -297, -387, 66, 297, 433, 32, 33, 727, 350, 217, -353, 187, 100, 447, 279, 117, 513, 292, 77, 583, 309, 110, 790, 350, -293, -410, 62, 110, 827, 350, 497, 327, -67, 223, -413, 147, 140, 203, 47, -140, 200, 95, -213, 280, 305, 117, 103, 30, 13, 863, 350, -37, 703, 322, -357, -240, 202, 110, 267, 138, -20, 840, 350, -93, 310, 230, -307, -437, -3, 103, 817, 350, -287, -430, 18, -247, -330, 43, 110, 190, 78, -673, -570, -128, -290, 257, 319, -330, 77, 326, 150, 603, 301, 137, 607, 312, -67, 863, 295, -90, 837, 299, -93, 793, 308, -27, 630, 161, -93, 580, 173, -107, 510, 289, -340, 303, 283, -410, 27, 303, -420, -77, 299, -400, -110, 300, -367, -123, 156, -417, -183, 154, -420, -237, 155, -367, -337, 89, -363, -397, 28, -300, -467, -58, -320, -583, 23, -540, -577, -268, -730, -507, -253, -727, -540, -177, -653, -590, -109, -563, -607, -84, 523, -637, 228, 700, -593, 101, 730, -553, 157, 587, -613, 244, 330, -603, 151, 297, -473, 56, 303, -330, 137, 280, -300, 178, 280, -153, 255, 180, 47, 31, 167, 247, 38, 197, 283, 118, 203, 380, 183, 260, 390, -8, 380, 330, -75, 543, 197, -116, 573, 193, -104, 613, 147, -93, 677, 157, -145, 677, 197, -147, 623, 253, -115, 627, 277, -116, 417, 460, -66, 160, 603, 289, 177, 653, 338, 167, 677, 335, 187, 707, 299, 187, 737, 305, 160, 753, 329, 180, 797, 350, 163, 847, 346, 137, 833, 350, 53, 897, 312, -80, -30, 47, 33, -20, 60, 130, -173, 264, 160, -297, 196, 140, -353, 140, 177, -450, 79, 183, -600, 72, -170, -593, -115, -193, -580, -80, -177, -500, -99, -213, -387, -14, -210, -337, 25, -257, -290, 89, -277, -227, 165, -157, 290, 241, -197, 67, 51, -300, -43, 287, -287, 60, 302, -230, 240, 287, 43, 753, 350, 103, 577, 304, 127, 763, 350, 30, 620, 321, 180, 583, 120, -183, 407, 313, 40, 313, 226, 157, 677, 340, 100, 637, 347, 153, 393, 221, -237, -360, 53, 293, -333, 145, 13, 743, 350, 50, 493, 299, 90, 717, 350, 287, 477, 56, 0, 557, 283, 173, 577, 132, -40, 120, 105, 13, 700, 350, -100, 337, 276, 203, -380, 184, 127, 693, 350, 593, 283, -99, -43, 727, 348, -20, 743, 350, 50, 543, 291, 77, 827, 350, 13, 313, 235, 280, -503, 71, 127, 550, 281, -353, 50, 332, 203, 483, 136, 50, 450, 294, 127, 487, 269, 87, 743, 350, 70, 773, 350, -20, 687, 330, 87, 817, 350, 130, 330, 170, 50, 723, 350, 583, 283, -93, 10, 710, 350, 67, 683, 350, 253, -417, 136, 97, 777, 350, 7, 650, 331, -17, 723, 350, -27, 573, 261, -243, -597, -5, 10, 67, 77, 117, 723, 350, -20, 520, 287, 503, 270, -81, -67, 740, 326, 123, 123, 31, -247, -363, 58, 213, -517, 74, 157, 717, 329, 140, 737, 350, 237, -607, 157, -60, 727, 326, 147, 633, 324, -303, -437, -1, -63, 110, 98, -147, 343, 316, -57, 523, 295, 113, 297, 160, 60, 580, 280, 320, 497, 17, 293, 467, 49, -327, -367, 73, -313, -373, 69, -43, 50, 87, -367, 127, 305, -240, -573, 54 }, t = { 708, 711, 709, 14009484, 711, 710, 709, 13680774, 708, 712, 711, 12228979, 730, 732, 731, 10574379, 729, 733, 732, 13340249, 730, 729, 732, 11890235, 712, 708, 707, 13418643, 733, 788, 734, 14054974, 806, 729, 728, 10698781, 806, 733, 729, 13198384, 788, 733, 806, 14184761, 818, 806, 728, 8799532, 727, 818, 728, 798538, 788, 806, 735, 4956093, 806, 818, 735, 4363186, 818, 727, 735, 1665165, 814, 754, 753, 2829874, 706, 756, 755, 9128222, 754, 840, 755, 7225392, 840, 706, 755, 11894088, 727, 835, 735, 2127515, 706, 828, 756, 6437657, 814, 712, 707, 11965282, 726, 835, 727, 865103, 754, 814, 840, 2040101, 828, 706, 705, 7096871, 835, 834, 735, 4955321, 706, 840, 707, 8473386, 825, 814, 753, 7046805, 828, 821, 756, 11511706, 756, 775, 757, 14539215, 840, 814, 707, 1973794, 837, 828, 705, 11447720, 821, 775, 756, 14407370, 726, 780, 835, 14407626, 820, 723, 722, 3702431, 752, 825, 753, 5663612, 820, 722, 747, 3883856, 780, 834, 835, 15263197, 828, 837, 821, 13683904, 814, 713, 712, 10186531, 775, 758, 757, 14802387, 815, 820, 747, 1981005, 836, 837, 705, 3159097, 780, 726, 797, 13873708, 838, 746, 761, 1977655, 704, 836, 705, 6382695, 746, 838, 747, 526603, 834, 780, 769, 15588192, 758, 775, 821, 11184550, 820, 815, 783, 2717078, 837, 758, 821, 1842725, 838, 815, 747, 1321267, 822, 752, 751, 4072211, 832, 723, 820, 1525610, 758, 837, 836, 1053208, 829, 838, 761, 3103869, 704, 758, 836, 987416, 718, 794, 809, 12880183, 815, 838, 783, 2388117, 794, 718, 717, 13014876, 794, 822, 809, 9724706, 822, 751, 809, 6370070, 838, 829, 783, 4095638, 822, 794, 825, 8537897, 752, 822, 825, 986895, 726, 725, 797, 11442760, 769, 780, 797, 15323451, 723, 832, 724, 2386308, 719, 718, 809, 13341779, 758, 704, 759, 1447967, 722, 748, 747, 1908779, 771, 820, 783, 1266292, 794, 717, 825, 3287849, 713, 814, 825, 7831144, 746, 762, 761, 3750727, 782, 769, 797, 14077026, 751, 786, 809, 6436120, 786, 751, 750, 7434090, 704, 703, 759, 1250589, 771, 832, 820, 1529205, 776, 719, 809, 15131610, 783, 829, 760, 1330542, 832, 804, 724, 5986080, 776, 720, 719, 15132128, 786, 776, 809, 14868181, 804, 725, 724, 3962721, 703, 702, 759, 2040365, 759, 702, 701, 2501174, 759, 762, 746, 2763571, 714, 716, 715, 12492886, 720, 776, 786, 6119270, 749, 786, 750, 7304052, 717, 713, 825, 8225925, 725, 774, 797, 4492941, 782, 736, 769, 15191623, 795, 782, 797, 4561305, 748, 722, 721, 4672346, 771, 804, 832, 10132891, 749, 720, 786, 1316382, 793, 771, 783, 1398909, 713, 716, 714, 12291640, 725, 804, 774, 8419620, 793, 783, 760, 998493, 813, 695, 694, 1393248, 759, 701, 762, 3948105, 797, 774, 799, 3377783, 720, 749, 721, 1908778, 774, 804, 798, 11572007, 795, 797, 799, 3444109, 804, 771, 798, 14070049, 782, 795, 736, 6978141, 749, 748, 721, 1382175, 813, 831, 695, 1722185, 701, 699, 762, 11165229, 768, 813, 694, 8149315, 785, 793, 760, 9868934, 699, 701, 700, 8142623, 771, 793, 798, 14004257, 695, 831, 696, 1258821, 774, 798, 799, 6387539, 793, 785, 798, 13148190, 811, 768, 694, 9656648, 826, 802, 694, 1184275, 802, 811, 694, 10512211, 813, 781, 817, 2522776, 830, 785, 760, 3829900, 764, 770, 760, 1664652, 813, 817, 831, 7502942, 778, 795, 799, 3049617, 781, 833, 791, 9860169, 785, 817, 798, 14729775, 817, 785, 831, 15323718, 817, 781, 791, 3116192, 831, 785, 696, 15125302, 798, 778, 799, 2590111, 781, 813, 768, 8873550, 770, 830, 760, 2981793, 795, 778, 791, 2853283, 764, 839, 697, 2059667, 795, 766, 736, 8213057, 833, 766, 791, 9788491, 778, 817, 791, 8163949, 766, 795, 791, 7826011, 785, 770, 696, 14993974, 817, 778, 798, 2916222, 770, 764, 697, 2522016, 781, 768, 833, 9788492, 699, 698, 762, 11560500, 764, 763, 839, 2455967, 691, 693, 692, 11553315, 785, 830, 770, 14802388, 736, 766, 827, 11300192, 796, 763, 762, 13196588, 698, 796, 762, 12014376, 766, 833, 773, 9261123, 739, 823, 740, 6179413, 763, 796, 839, 2718111, 796, 698, 839, 11029542, 833, 768, 773, 7355703, 736, 827, 737, 9854814, 691, 790, 693, 10960925, 792, 691, 745, 14317113, 823, 741, 740, 8680562, 823, 739, 738, 8476006, 827, 766, 773, 10970967, 790, 819, 693, 9909785, 792, 777, 691, 13196842, 777, 790, 691, 11487776, 827, 772, 737, 14133397, 811, 808, 768, 8998213, 823, 738, 772, 8216675, 789, 802, 826, 8602419, 823, 824, 741, 13342857, 811, 802, 784, 8347472, 744, 792, 745, 14647106, 787, 772, 827, 11765374, 772, 738, 737, 14530735, 768, 808, 773, 11695456, 823, 772, 787, 10124670, 787, 827, 773, 8870749, 790, 789, 819, 9390391, 789, 812, 802, 6430994, 824, 823, 816, 13474181, 741, 824, 767, 10908787, 816, 823, 787, 11829360, 741, 767, 742, 1973533, 812, 807, 802, 789003, 802, 807, 784, 592138, 808, 811, 784, 8605253, 742, 744, 743, 4605254, 808, 787, 773, 9789525, 812, 789, 790, 11379096, 824, 816, 767, 10907498, 742, 767, 744, 3749943, 803, 792, 744, 14250811, 810, 767, 800, 1315345, 767, 810, 744, 2828069, 810, 803, 744, 6437935, 803, 801, 792, 13722927, 801, 765, 792, 11950380, 810, 801, 803, 4734002, 765, 801, 800, 1643537, 801, 810, 800, 1644053, 805, 765, 800, 5973274, 805, 808, 784, 7617845, 805, 777, 765, 10114624, 765, 777, 792, 12083759, 779, 787, 808, 9987164, 779, 805, 800, 9721936, 805, 779, 808, 11956831, 779, 816, 787, 13079686, 767, 816, 800, 5914944, 816, 779, 800, 12157301, 777, 812, 790, 11906726, 807, 812, 777, 8532505, 807, 805, 784, 723724, 807, 777, 805, 5382420, 32, 493, 33, 14009227, 493, 492, 33, 14140810, 492, 34, 33, 14601868, 414, 493, 32, 14009746, 686, 492, 493, 14075276, 420, 414, 32, 13812113, 34, 492, 35, 10518076, 76, 75, 77, 12285764, 414, 605, 493, 14404500, 420, 32, 383, 13746834, 36, 686, 493, 12627064, 77, 75, 74, 12086325, 492, 686, 35, 10782796, 605, 36, 493, 12627321, 498, 77, 74, 13140808, 498, 78, 77, 13737330, 686, 36, 35, 10845223, 73, 498, 74, 8996128, 428, 78, 498, 13273940, 116, 118, 117, 4211528, 605, 414, 37, 11702120, 73, 428, 498, 12943434, 191, 80, 79, 8024126, 78, 470, 79, 14054203, 304, 69, 68, 9122587, 206, 191, 79, 12939325, 36, 605, 37, 11437869, 67, 612, 68, 1122351, 70, 69, 304, 9319450, 263, 206, 79, 13267518, 428, 470, 78, 12804657, 70, 428, 71, 5187607, 71, 428, 73, 9325606, 414, 420, 37, 11422510, 470, 263, 79, 14053690, 612, 304, 68, 8860958, 428, 70, 304, 9713690, 191, 244, 80, 4629183, 72, 71, 73, 7091225, 244, 191, 206, 5219006, 67, 362, 612, 800341, 263, 244, 206, 4956348, 470, 428, 304, 11685154, 470, 476, 263, 13330486, 612, 577, 304, 9780772, 362, 244, 263, 4494258, 329, 362, 67, 1000295, 476, 577, 263, 6638649, 244, 669, 80, 5216435, 362, 577, 612, 1518906, 577, 362, 263, 1926533, 577, 470, 304, 11817254, 476, 470, 577, 12736552, 329, 67, 66, 733260, 31, 433, 383, 13682864, 37, 420, 383, 11568944, 362, 329, 244, 2060693, 669, 427, 80, 4626614, 80, 427, 81, 4890557, 329, 669, 244, 2193308, 475, 640, 121, 10246180, 421, 329, 66, 866390, 222, 421, 66, 733519, 669, 329, 421, 1599116, 669, 421, 427, 3047072, 118, 116, 540, 9010531, 433, 37, 383, 11701330, 421, 222, 267, 734806, 427, 264, 81, 4693436, 116, 394, 540, 12827808, 479, 475, 121, 13078085, 222, 66, 606, 667210, 222, 651, 267, 1002094, 421, 651, 427, 2061465, 651, 421, 267, 1201273, 640, 122, 121, 11366202, 288, 264, 427, 4627385, 120, 239, 121, 11695429, 651, 222, 606, 934243, 651, 288, 427, 4100528, 475, 317, 471, 7683097, 31, 30, 433, 12697788, 475, 471, 640, 8931101, 239, 120, 119, 8472100, 66, 65, 606, 731972, 475, 479, 317, 9067298, 651, 321, 288, 3378092, 264, 328, 81, 4825793, 394, 629, 540, 12562844, 119, 118, 448, 3091760, 484, 651, 606, 1533065, 321, 651, 378, 2851751, 264, 288, 328, 5087164, 378, 651, 435, 2457506, 683, 317, 29, 5583893, 651, 484, 435, 2062235, 118, 252, 185, 1908515, 118, 526, 252, 7101500, 239, 479, 121, 13144411, 37, 252, 540, 11105570, 526, 118, 540, 10124882, 317, 683, 471, 6632471, 288, 321, 328, 5349049, 29, 317, 347, 10185276, 65, 558, 606, 865360, 418, 588, 57, 3176606, 558, 484, 606, 1199215, 629, 632, 540, 11187897, 640, 471, 281, 8536603, 681, 683, 29, 6568216, 317, 479, 347, 10709567, 418, 57, 56, 5215410, 448, 118, 185, 2105637, 681, 29, 28, 6044700, 321, 378, 580, 3311529, 64, 627, 65, 797507, 378, 435, 580, 2719651, 122, 640, 281, 9457700, 648, 37, 540, 10579741, 65, 627, 558, 733261, 257, 252, 433, 5983287, 328, 321, 580, 3903921, 239, 119, 448, 7028001, 180, 64, 63, 798022, 627, 64, 180, 666179, 435, 558, 580, 1731473, 588, 224, 57, 2983337, 547, 559, 632, 7576745, 252, 257, 185, 3419173, 471, 683, 281, 6173207, 30, 257, 433, 3092790, 224, 461, 57, 4624301, 296, 588, 418, 4610156, 624, 627, 180, 666437, 332, 180, 63, 1653075, 122, 491, 123, 13683134, 57, 461, 671, 2387859, 627, 660, 558, 935272, 624, 180, 332, 4477792, 58, 57, 671, 3306648, 554, 328, 197, 5939130, 328, 554, 82, 9353152, 241, 418, 56, 4870755, 547, 403, 648, 9148837, 479, 238, 347, 10905151, 238, 479, 239, 11499338, 491, 122, 281, 8221025, 631, 627, 624, 2835799, 558, 660, 580, 1665165, 588, 674, 224, 2391201, 328, 580, 197, 5610422, 683, 681, 667, 7627606, 257, 448, 185, 2039587, 627, 631, 660, 999006, 399, 124, 123, 15329249, 511, 332, 63, 10855319, 276, 381, 26, 11250858, 124, 399, 274, 14999766, 667, 681, 28, 8352616, 241, 296, 418, 4935518, 26, 381, 27, 11447978, 159, 554, 197, 14738658, 554, 159, 82, 15524562, 337, 624, 332, 11249823, 559, 547, 648, 9868932, 296, 674, 588, 4017760, 559, 648, 540, 9728308, 631, 624, 337, 11315875, 477, 257, 30, 1118743, 660, 286, 580, 2717080, 403, 655, 648, 7507863, 477, 30, 347, 3351582, 631, 343, 660, 6060425, 391, 28, 27, 11316133, 491, 496, 123, 14802130, 496, 399, 123, 14802129, 580, 220, 197, 12964049, 461, 224, 456, 2779522, 224, 674, 456, 4164008, 660, 343, 315, 9938087, 286, 220, 580, 8234420, 683, 667, 281, 7893353, 286, 660, 315, 10727090, 343, 631, 337, 12762804, 381, 391, 27, 11382185, 25, 276, 26, 10593185, 477, 448, 257, 2039841, 103, 102, 366, 526604, 399, 496, 684, 11316136, 674, 296, 382, 4016214, 124, 274, 125, 15065562, 250, 274, 684, 3422274, 674, 382, 456, 5344161, 238, 477, 347, 10515237, 572, 159, 197, 15460058, 332, 511, 202, 11899682, 337, 332, 202, 11966277, 159, 572, 82, 15456349, 238, 239, 448, 12291897, 326, 491, 281, 12236201, 130, 374, 131, 1259093, 391, 667, 28, 11908013, 343, 337, 572, 14011577, 220, 572, 197, 15263197, 461, 685, 671, 2060436, 315, 343, 572, 14538700, 477, 238, 448, 5521173, 326, 496, 491, 14736336, 286, 315, 572, 14867668, 25, 381, 276, 8882826, 220, 286, 572, 15065561, 103, 248, 104, 526603, 391, 381, 630, 9803153, 296, 578, 382, 3619397, 341, 114, 113, 2364685, 496, 250, 684, 4934737, 248, 103, 366, 460811, 578, 160, 382, 3234670, 685, 461, 456, 1400194, 374, 643, 131, 2047326, 630, 381, 313, 3750458, 382, 160, 456, 2258328, 572, 337, 202, 13610276, 667, 268, 281, 12696752, 268, 326, 281, 13881024, 235, 160, 578, 4427436, 578, 296, 432, 2435122, 232, 310, 113, 8932130, 112, 232, 113, 4138005, 659, 391, 630, 13157303, 235, 578, 432, 1846845, 472, 496, 326, 14276042, 391, 659, 667, 14012871, 274, 250, 125, 3554117, 219, 250, 496, 2500654, 102, 127, 293, 1842724, 374, 130, 672, 1061198, 643, 293, 131, 3488324, 659, 630, 313, 7104867, 472, 326, 505, 14275785, 659, 268, 667, 14539215, 326, 268, 505, 14933972, 102, 293, 366, 1053206, 268, 659, 505, 14736594, 381, 25, 313, 1382432, 659, 318, 505, 8618107, 685, 387, 671, 1390931, 248, 432, 104, 658446, 318, 659, 313, 5197129, 643, 374, 510, 1066346, 310, 341, 113, 7880733, 150, 472, 505, 4671047, 655, 636, 648, 7955267, 472, 150, 219, 1184536, 235, 432, 248, 1655645, 259, 318, 313, 1118741, 259, 150, 505, 1118742, 474, 58, 671, 1789814, 648, 38, 37, 10449177, 150, 259, 313, 790033, 160, 235, 415, 3632782, 160, 589, 456, 2520730, 643, 510, 614, 1852771, 293, 643, 614, 3227988, 546, 235, 248, 3696001, 130, 595, 672, 1191238, 127, 275, 293, 1908517, 193, 509, 592, 11765055, 296, 241, 266, 4869725, 509, 310, 232, 10904873, 235, 546, 415, 4879504, 223, 248, 366, 1458006, 293, 517, 366, 1325136, 592, 509, 388, 8144669, 517, 223, 366, 1859715, 112, 388, 232, 6041365, 208, 457, 115, 5594971, 388, 509, 232, 8275228, 82, 572, 344, 15389762, 291, 685, 456, 1400452, 510, 517, 614, 3896207, 517, 293, 614, 2514818, 589, 160, 415, 3567753, 223, 546, 248, 4424858, 510, 374, 396, 1464960, 387, 474, 671, 1064028, 589, 291, 456, 1130843, 293, 465, 131, 3882310, 415, 546, 223, 2125459, 213, 517, 510, 2513790, 396, 374, 672, 799827, 517, 213, 223, 4951976, 511, 63, 657, 5802652, 572, 202, 344, 14795563, 213, 415, 223, 1862543, 207, 213, 510, 2386574, 115, 114, 192, 723725, 432, 296, 342, 3488071, 261, 592, 388, 9789987, 59, 58, 474, 5735576, 147, 207, 510, 4095387, 636, 457, 536, 9065805, 387, 685, 628, 800084, 293, 275, 465, 2566190, 147, 510, 410, 3767452, 83, 82, 344, 15654251, 510, 396, 410, 2255246, 193, 592, 49, 14728046, 292, 296, 266, 4672088, 568, 589, 415, 1327458, 213, 568, 415, 2520728, 114, 341, 497, 3218707, 207, 568, 213, 3307412, 432, 447, 104, 987415, 112, 538, 388, 6895639, 685, 291, 628, 1724522, 568, 207, 147, 3833239, 425, 291, 589, 2381683, 568, 147, 410, 3501193, 396, 508, 410, 7831425, 208, 115, 192, 1250327, 250, 219, 594, 1513503, 509, 193, 622, 13676870, 568, 425, 589, 1267580, 270, 396, 672, 933216, 310, 509, 622, 12684091, 508, 568, 410, 933471, 219, 150, 594, 1250330, 594, 150, 313, 987415, 341, 310, 622, 11365950, 270, 508, 396, 1067371, 296, 292, 342, 4408917, 250, 594, 125, 1842726, 538, 261, 388, 7687448, 25, 594, 313, 987159, 291, 425, 628, 2515316, 511, 305, 202, 13084203, 55, 241, 56, 5462893, 261, 50, 592, 13009979, 275, 311, 465, 2763826, 474, 387, 678, 997980, 542, 568, 508, 1267838, 59, 359, 60, 9084576, 112, 111, 522, 4334611, 258, 237, 83, 15587412, 670, 538, 112, 6566935, 425, 568, 542, 1731216, 670, 112, 522, 5647380, 270, 542, 508, 1663367, 114, 497, 192, 789774, 387, 628, 323, 1395304, 60, 359, 61, 1993612, 202, 539, 344, 14993713, 425, 542, 628, 1260375, 258, 83, 344, 15587670, 592, 48, 49, 14267008, 359, 59, 474, 7573402, 678, 387, 323, 1261663, 622, 193, 49, 10972492, 432, 342, 447, 2501174, 550, 208, 192, 2369837, 592, 50, 48, 13671514, 538, 364, 261, 9133597, 311, 132, 465, 4408656, 237, 258, 333, 15455577, 41, 40, 42, 13085545, 595, 575, 672, 1257288, 359, 462, 61, 5600870, 575, 595, 129, 1519687, 333, 258, 344, 15455835, 536, 550, 600, 6445894, 38, 648, 536, 10315807, 63, 62, 657, 3505550, 549, 426, 285, 8035502, 426, 549, 44, 8496307, 341, 622, 497, 8011813, 628, 542, 323, 1000808, 538, 670, 364, 5318674, 266, 241, 55, 5067620, 364, 50, 261, 10182955, 111, 556, 522, 5057307, 355, 333, 344, 15389514, 8, 327, 518, 1318955, 556, 670, 522, 6241577, 311, 634, 132, 4211536, 599, 359, 474, 1861504, 599, 474, 678, 996676, 575, 270, 672, 864331, 108, 531, 109, 7304309, 7, 327, 8, 990250, 594, 126, 125, 2303535, 539, 355, 344, 15257399, 542, 270, 217, 933727, 462, 359, 504, 12292639, 355, 601, 333, 14273889, 334, 530, 52, 15197405, 677, 25, 24, 1316382, 269, 599, 678, 598061, 305, 539, 202, 13610801, 531, 110, 109, 7764087, 550, 609, 600, 6910580, 364, 507, 50, 10850429, 51, 161, 52, 15526627, 497, 550, 192, 986898, 364, 670, 322, 8283475, 531, 108, 107, 7238260, 9, 8, 518, 2376030, 530, 53, 52, 14539732, 359, 599, 504, 11503389, 269, 165, 599, 596506, 44, 549, 600, 7965840, 110, 401, 111, 7434090, 556, 111, 367, 8157039, 609, 44, 600, 7178388, 322, 670, 556, 7430743, 269, 216, 165, 929348, 292, 266, 55, 4935519, 594, 25, 677, 987416, 542, 217, 323, 1067113, 161, 334, 52, 15526370, 305, 511, 657, 5214360, 51, 50, 161, 15065561, 599, 165, 504, 9660179, 349, 462, 504, 12031532, 609, 46, 44, 2698549, 507, 364, 210, 10589060, 349, 254, 462, 2782862, 327, 7, 384, 2105886, 256, 609, 550, 2236966, 481, 634, 311, 4408913, 110, 531, 401, 10066065, 497, 411, 550, 1905941, 411, 622, 49, 10576439, 393, 269, 678, 1727096, 44, 46, 45, 3225151, 237, 333, 637, 14863963, 530, 334, 53, 7566456, 38, 536, 600, 10771751, 48, 256, 49, 12026969, 634, 481, 564, 4145229, 165, 216, 618, 1186848, 254, 523, 462, 2061710, 393, 678, 323, 1332087, 564, 481, 22, 3422278, 447, 105, 104, 789777, 364, 322, 210, 11775395, 50, 507, 161, 14473422, 111, 401, 367, 11315617, 216, 269, 652, 2706008, 165, 618, 504, 6380314, 322, 556, 367, 11644324, 40, 615, 42, 12690007, 622, 411, 497, 8274207, 481, 311, 289, 3487553, 355, 539, 369, 14271296, 47, 256, 48, 12290132, 327, 416, 518, 1461612, 411, 256, 550, 2563350, 531, 524, 401, 12105130, 601, 355, 369, 11843677, 618, 216, 569, 2307384, 23, 677, 24, 1711656, 334, 161, 279, 10197913, 10, 9, 516, 1061714, 256, 46, 609, 2960172, 270, 575, 217, 799827, 39, 615, 40, 12558702, 531, 107, 157, 2303532, 237, 84, 83, 15389777, 256, 411, 49, 11632456, 618, 349, 504, 3830655, 216, 652, 569, 7632501, 524, 531, 157, 4737867, 256, 47, 46, 10907957, 481, 502, 22, 3488072, 285, 455, 600, 8946011, 507, 255, 161, 15000024, 292, 525, 342, 4343124, 373, 327, 384, 6906417, 334, 279, 375, 1908776, 334, 375, 53, 3027262, 523, 254, 513, 4094595, 161, 653, 279, 13618375, 524, 514, 401, 14012870, 333, 601, 637, 8038024, 255, 507, 210, 13683649, 269, 354, 652, 5072248, 401, 514, 367, 14802388, 365, 9, 518, 1392221, 210, 322, 367, 14078665, 195, 524, 157, 855570, 502, 677, 23, 2106159, 514, 524, 195, 7499884, 354, 269, 393, 1860483, 254, 349, 486, 1864331, 126, 533, 289, 1776932, 279, 653, 375, 2960946, 128, 575, 129, 2177616, 380, 210, 367, 15000024, 514, 380, 367, 15197403, 486, 349, 618, 1731720, 544, 126, 594, 2171690, 662, 514, 195, 3420979, 254, 486, 513, 2257291, 255, 210, 380, 15065561, 486, 618, 569, 2375237, 514, 662, 380, 13025976, 652, 251, 569, 9079431, 662, 195, 375, 1184535, 653, 255, 375, 10197396, 662, 255, 380, 13025976, 533, 481, 289, 3816519, 255, 662, 375, 4539461, 132, 634, 361, 4145229, 342, 525, 447, 3422278, 217, 641, 323, 1134710, 9, 365, 516, 796739, 327, 373, 416, 1397108, 429, 523, 513, 13148196, 481, 533, 502, 3816777, 641, 393, 323, 1532036, 539, 212, 369, 8299132, 520, 62, 523, 12361528, 354, 251, 652, 13025718, 126, 544, 533, 2566449, 251, 397, 569, 11243058, 544, 594, 677, 1842726, 297, 237, 637, 11778938, 397, 486, 569, 7692058, 486, 429, 513, 12622113, 273, 212, 539, 5081467, 587, 354, 393, 5601676, 544, 677, 502, 3224641, 416, 365, 518, 1065315, 634, 564, 361, 9064249, 533, 544, 502, 3487812, 305, 273, 539, 4692642, 455, 38, 600, 10714414, 520, 523, 429, 12361267, 62, 520, 657, 2260119, 21, 564, 22, 4273719, 486, 215, 429, 10778387, 525, 292, 55, 4803933, 215, 486, 397, 6703375, 641, 587, 393, 4945033, 251, 354, 576, 13418410, 157, 107, 590, 921622, 575, 175, 217, 801114, 271, 641, 217, 1399936, 11, 10, 516, 1257541, 521, 215, 397, 7232293, 354, 587, 576, 12828598, 365, 242, 516, 1460057, 195, 157, 590, 1053209, 53, 375, 590, 1777192, 163, 601, 369, 5019790, 528, 271, 217, 1267065, 297, 644, 237, 12955984, 39, 38, 43, 12292410, 375, 195, 590, 1316383, 251, 576, 397, 13806624, 601, 177, 637, 3709104, 215, 356, 429, 2512218, 212, 200, 369, 3380657, 521, 356, 215, 4140558, 587, 641, 143, 12499891, 520, 308, 657, 2327195, 175, 528, 217, 1264751, 615, 39, 43, 12289080, 356, 520, 429, 1930379, 308, 305, 657, 12560960, 576, 587, 143, 13486270, 620, 373, 384, 8939064, 680, 175, 575, 1261404, 273, 200, 212, 2648448, 373, 280, 416, 1659247, 7, 306, 384, 5387569, 449, 641, 271, 5404811, 273, 305, 308, 13741869, 520, 356, 308, 2194837, 287, 521, 397, 14004001, 525, 400, 447, 2501175, 453, 680, 575, 2047579, 356, 521, 152, 7495985, 320, 177, 601, 3116969, 38, 455, 43, 10716213, 107, 106, 590, 921622, 644, 84, 237, 14004810, 132, 361, 133, 8020307, 242, 529, 516, 10979906, 641, 527, 143, 13287865, 416, 552, 365, 1594484, 53, 345, 54, 3620173, 576, 287, 397, 14070049, 447, 400, 105, 1382175, 574, 273, 308, 10920538, 574, 200, 273, 2983579, 283, 449, 271, 9672855, 641, 449, 527, 12959928, 200, 385, 369, 3115941, 528, 283, 271, 8555919, 152, 521, 287, 14268201, 356, 574, 308, 13281833, 320, 601, 163, 3181220, 620, 280, 373, 9793346, 576, 143, 406, 13148193, 170, 356, 152, 5132070, 177, 297, 637, 3906737, 528, 175, 467, 10329238, 389, 345, 53, 3488587, 574, 356, 170, 6181926, 200, 574, 172, 1726062, 377, 175, 680, 8489354, 527, 449, 283, 13354679, 280, 214, 416, 3691353, 143, 527, 406, 13082144, 389, 53, 590, 2303538, 283, 528, 467, 12499373, 574, 170, 172, 1922404, 360, 242, 365, 6512179, 552, 360, 365, 6122329, 214, 552, 416, 3101792, 453, 377, 680, 10527649, 529, 11, 516, 13416520, 385, 200, 172, 2920104, 175, 377, 467, 11644064, 170, 152, 646, 5400918, 527, 283, 406, 12689695, 575, 128, 144, 2774133, 170, 646, 172, 1923952, 152, 287, 466, 14531624, 385, 245, 369, 2522252, 287, 576, 358, 14070049, 431, 152, 466, 13346082, 361, 564, 557, 9915941, 453, 575, 144, 2775162, 358, 576, 406, 14070048, 245, 163, 369, 3312024, 345, 55, 54, 5265514, 307, 620, 384, 9329743, 519, 214, 280, 8021306, 519, 280, 243, 6642735, 562, 564, 21, 7947565, 280, 620, 243, 9924673, 537, 283, 467, 12029722, 564, 562, 557, 9523245, 646, 597, 172, 2585721, 283, 537, 406, 13345565, 552, 214, 360, 9207092, 597, 385, 172, 3510690, 345, 389, 55, 4936032, 297, 177, 249, 4947077, 287, 358, 466, 14927149, 306, 7, 194, 3351586, 647, 525, 55, 4343381, 360, 535, 242, 4351078, 646, 431, 663, 10912289, 663, 431, 466, 7107928, 242, 535, 529, 9474659, 440, 635, 243, 9792323, 214, 519, 360, 5733998, 400, 316, 105, 987415, 620, 440, 243, 9789005, 537, 358, 406, 13740830, 593, 106, 105, 1119002, 467, 377, 173, 11832366, 389, 419, 55, 4672603, 463, 635, 440, 9991477, 453, 483, 377, 12302771, 597, 646, 663, 11704108, 141, 519, 243, 2517375, 106, 593, 590, 1184794, 647, 400, 525, 2961725, 358, 450, 466, 14597931, 177, 324, 249, 3112090, 635, 141, 243, 3304815, 262, 463, 440, 9988159, 644, 297, 249, 7294787, 307, 384, 204, 9262408, 608, 324, 320, 3182755, 419, 485, 55, 4803930, 620, 621, 440, 9788749, 501, 262, 440, 9788492, 385, 597, 247, 13480259, 537, 467, 173, 11633943, 519, 141, 360, 2785693, 262, 501, 469, 9788492, 463, 451, 635, 6845784, 346, 663, 466, 1992316, 316, 593, 105, 1316382, 450, 346, 466, 8420685, 621, 501, 440, 9788492, 485, 647, 55, 4409172, 128, 138, 144, 1263468, 650, 535, 360, 1663866, 647, 316, 400, 2238001, 324, 608, 371, 3959414, 597, 663, 247, 10198362, 188, 608, 320, 12169815, 451, 141, 635, 3634297, 350, 320, 163, 10264917, 463, 262, 178, 12492082, 262, 469, 395, 9723468, 141, 650, 360, 2524064, 419, 389, 590, 2763831, 384, 306, 204, 9328712, 535, 182, 529, 14731335, 664, 385, 247, 9998661, 245, 385, 664, 11967805, 608, 188, 371, 10130238, 535, 650, 182, 8228191, 483, 453, 144, 8556694, 350, 188, 320, 13087051, 245, 350, 163, 12231233, 358, 488, 450, 14927407, 534, 324, 371, 4014404, 485, 419, 590, 2829881, 451, 463, 489, 3638936, 395, 469, 229, 7891559, 377, 563, 173, 11831835, 593, 316, 647, 1053210, 593, 485, 590, 2237487, 188, 468, 371, 9731632, 324, 534, 249, 6832962, 262, 395, 370, 8421468, 377, 483, 563, 12959415, 186, 346, 450, 1926784, 463, 178, 489, 10593119, 501, 665, 469, 9262664, 650, 141, 489, 3116969, 663, 153, 247, 2589598, 141, 451, 489, 2917791, 346, 153, 663, 2126734, 469, 139, 229, 9329741, 188, 350, 468, 7838586, 650, 442, 182, 3440518, 501, 621, 162, 9131591, 620, 611, 621, 9000522, 233, 186, 450, 2058881, 358, 537, 312, 14465573, 468, 350, 229, 3572121, 350, 245, 664, 9018483, 442, 650, 489, 2192528, 13, 532, 645, 2980769, 488, 233, 450, 7113053, 350, 664, 229, 2984610, 664, 395, 229, 2918562, 468, 151, 371, 5783093, 282, 626, 12, 14665355, 182, 442, 555, 7640952, 186, 153, 346, 1862536, 593, 647, 485, 2764089, 189, 664, 247, 2721182, 139, 468, 229, 8346189, 644, 579, 689, 7949125, 532, 626, 228, 3246508, 151, 534, 371, 5386800, 178, 303, 489, 5805458, 13, 553, 14, 1992590, 611, 620, 307, 8605254, 665, 139, 469, 7092789, 413, 178, 370, 12429377, 153, 186, 233, 2259091, 534, 579, 249, 11432293, 153, 189, 247, 2392478, 529, 182, 312, 15521620, 303, 442, 489, 3047315, 11, 529, 312, 15455819, 442, 482, 555, 9078858, 409, 673, 137, 1265524, 361, 557, 133, 11822897, 312, 537, 173, 12752666, 395, 189, 370, 2982810, 189, 395, 664, 2852770, 488, 358, 312, 14993198, 303, 482, 442, 9996352, 482, 153, 233, 2324629, 319, 233, 488, 11380835, 482, 233, 319, 2784388, 303, 178, 413, 12626492, 139, 151, 468, 5058604, 482, 319, 555, 11637553, 532, 228, 645, 2588581, 149, 282, 12, 14862394, 372, 15, 14, 1855348, 423, 626, 282, 10991803, 189, 413, 370, 4296345, 482, 303, 413, 10258503, 478, 579, 534, 12550767, 153, 482, 413, 2257549, 11, 312, 12, 15059511, 422, 409, 137, 2719649, 84, 689, 604, 11758958, 553, 13, 645, 2917287, 639, 134, 133, 11429429, 501, 168, 665, 5779499, 621, 611, 162, 5846836, 151, 478, 534, 10116947, 142, 194, 6, 986640, 182, 555, 312, 15455311, 144, 138, 658, 1400711, 167, 501, 162, 5518124, 189, 153, 413, 2719901, 562, 20, 19, 10968108, 562, 21, 20, 10375974, 18, 557, 19, 11626035, 626, 423, 228, 3247021, 138, 673, 658, 1001580, 422, 372, 14, 1861261, 579, 690, 689, 10970455, 167, 168, 501, 3875616, 557, 639, 133, 12152118, 17, 376, 18, 8209707, 555, 319, 312, 15323459, 151, 139, 656, 6304816, 149, 423, 282, 15066073, 136, 135, 625, 3752498, 15, 368, 16, 11553061, 579, 478, 690, 12418667, 483, 260, 563, 14078665, 480, 483, 144, 3634063, 557, 562, 19, 11954739, 478, 151, 656, 10970456, 5, 676, 6, 1513242, 319, 488, 312, 15257403, 376, 17, 16, 6502699, 563, 460, 173, 13608991, 409, 581, 673, 1930136, 553, 687, 14, 1464189, 582, 90, 89, 6771036, 687, 422, 14, 3112867, 676, 142, 6, 855311, 460, 149, 12, 15125302, 18, 376, 557, 11626550, 228, 443, 645, 2192281, 88, 408, 89, 9267064, 272, 422, 137, 2258844, 689, 340, 604, 11431797, 690, 340, 689, 12285818, 15, 372, 565, 1794184, 368, 15, 565, 1861005, 408, 582, 89, 7490137, 639, 376, 134, 8799781, 368, 379, 16, 11487267, 687, 409, 422, 3967400, 412, 611, 307, 5779758, 581, 409, 687, 2060694, 142, 454, 194, 2628891, 85, 84, 604, 12024438, 260, 483, 480, 12763322, 665, 353, 139, 7946296, 312, 460, 12, 15059251, 139, 353, 656, 8735295, 443, 553, 645, 4297393, 480, 144, 658, 1930136, 582, 314, 90, 5194571, 363, 136, 625, 1388870, 460, 312, 173, 14531622, 134, 642, 135, 13393451, 135, 363, 625, 9325614, 376, 639, 557, 11955511, 673, 581, 658, 1465473, 478, 573, 690, 11957345, 443, 228, 658, 2192795, 423, 402, 228, 4362673, 679, 1, 101, 13460784, 174, 423, 149, 15065048, 260, 460, 563, 13546308, 2, 1, 679, 12933929, 412, 307, 204, 9064001, 372, 272, 565, 2390173, 379, 368, 565, 1994389, 228, 402, 658, 3771822, 649, 4, 3, 9779486, 272, 372, 422, 2190995, 454, 306, 194, 7424575, 340, 169, 604, 8866889, 582, 408, 586, 5387842, 136, 688, 499, 3312300, 340, 690, 236, 10119013, 515, 225, 5, 7548189, 314, 582, 586, 5852243, 314, 91, 90, 8747902, 376, 642, 134, 13458987, 665, 168, 503, 5319463, 642, 376, 16, 12473127, 363, 688, 136, 1928593, 553, 443, 490, 5741493, 581, 553, 490, 5150386, 353, 573, 656, 11036502, 553, 581, 687, 2784672, 581, 490, 658, 1991561, 460, 174, 149, 14796598, 379, 642, 16, 12078884, 611, 551, 162, 3940896, 2, 679, 3, 11684386, 423, 174, 402, 11977410, 551, 167, 162, 4072225, 675, 101, 100, 13857336, 690, 573, 236, 9525070, 464, 142, 676, 723724, 353, 665, 503, 7552566, 402, 480, 658, 2851492, 398, 379, 565, 2192796, 168, 167, 503, 3875359, 464, 454, 142, 1841177, 272, 499, 565, 2191767, 654, 260, 480, 13158595, 278, 390, 4, 10652032, 169, 638, 604, 3875874, 88, 230, 408, 7688027, 642, 363, 135, 13393195, 434, 676, 5, 5316629, 298, 611, 412, 2825243, 499, 512, 565, 5873336, 512, 398, 565, 3377323, 402, 654, 480, 5935273, 654, 598, 260, 15065818, 278, 515, 390, 11117984, 408, 190, 586, 7692901, 260, 598, 460, 14140035, 169, 340, 290, 6831670, 290, 340, 236, 8342595, 174, 654, 402, 12830658, 225, 434, 5, 7679518, 174, 598, 654, 15328734, 638, 85, 604, 7095878, 688, 512, 499, 5807800, 598, 174, 460, 14731154, 398, 512, 688, 3574443, 649, 278, 4, 8795166, 398, 642, 379, 8339498, 424, 398, 688, 1132132, 145, 314, 586, 11176584, 611, 298, 551, 4334883, 363, 424, 688, 1259858, 573, 353, 299, 11431513, 573, 506, 236, 7750458, 167, 551, 503, 6239022, 230, 88, 87, 8938099, 278, 225, 515, 11114896, 398, 424, 642, 6371630, 299, 353, 503, 10379599, 638, 169, 295, 6305072, 424, 363, 642, 11096619, 230, 190, 408, 11243146, 145, 91, 314, 13282213, 454, 623, 306, 10840662, 541, 649, 3, 10567196, 616, 298, 412, 3678496, 506, 290, 236, 9591891, 169, 290, 295, 6042670, 306, 294, 204, 11695969, 506, 573, 299, 11497568, 407, 616, 412, 3547167, 607, 407, 204, 6110774, 190, 145, 586, 11567225, 454, 464, 352, 6901577, 99, 171, 100, 14581570, 675, 679, 101, 14184757, 184, 464, 676, 657931, 298, 616, 551, 6107953, 294, 607, 204, 10842462, 473, 638, 295, 10447197, 85, 638, 473, 7425092, 306, 623, 294, 11433311, 623, 454, 352, 10052436, 551, 300, 503, 9195845, 300, 299, 503, 10708561, 506, 201, 290, 12616816, 679, 541, 3, 11684385, 290, 201, 295, 12221033, 434, 495, 676, 7218967, 407, 607, 146, 7160891, 506, 299, 201, 12287078, 171, 675, 100, 14580798, 85, 473, 86, 12355444, 230, 87, 446, 13281440, 473, 87, 86, 14530215, 198, 473, 295, 13671823, 278, 649, 211, 9318937, 616, 407, 146, 7618876, 473, 198, 87, 14398890, 339, 225, 278, 10983311, 495, 184, 676, 3741199, 87, 198, 446, 14729657, 616, 221, 551, 8406848, 225, 339, 434, 11248283, 145, 325, 91, 11833998, 190, 230, 500, 11505803, 464, 184, 158, 789260, 146, 607, 294, 8144704, 190, 231, 145, 13013637, 299, 300, 201, 11301213, 441, 198, 295, 11765119, 221, 300, 551, 10050125, 158, 623, 352, 7101528, 437, 230, 446, 11112588, 649, 541, 211, 10500890, 201, 441, 295, 10907494, 91, 325, 92, 8087912, 331, 171, 99, 14449986, 198, 437, 446, 11766917, 190, 500, 253, 11895412, 231, 190, 253, 13210496, 221, 616, 146, 9261382, 294, 623, 438, 5849403, 339, 278, 211, 9057823, 623, 158, 438, 4404792, 500, 230, 437, 5978948, 146, 294, 438, 7159611, 339, 199, 434, 11115668, 199, 495, 434, 9064255, 201, 300, 633, 10577751, 184, 234, 158, 723467, 97, 96, 95, 3750460, 231, 325, 145, 9266790, 198, 441, 437, 8408669, 300, 221, 205, 12221796, 98, 96, 97, 3684410, 633, 300, 205, 11695970, 602, 158, 156, 657931, 158, 602, 438, 1839633, 158, 234, 156, 657675, 201, 452, 441, 8145241, 201, 633, 452, 7359561, 386, 221, 146, 11234135, 184, 430, 234, 7874579, 184, 495, 417, 7612181, 97, 95, 94, 4671046, 227, 146, 438, 8408388, 386, 146, 227, 9985362, 221, 386, 205, 13143925, 675, 585, 566, 14118707, 679, 675, 566, 13920816, 585, 571, 566, 13854767, 584, 571, 585, 13393964, 583, 584, 179, 10634020, 584, 583, 571, 11946530, 171, 585, 675, 14382392, 171, 331, 668, 14251581, 584, 405, 179, 4271907, 436, 679, 566, 13459755, 436, 541, 679, 12735781, 441, 166, 437, 6764871, 583, 265, 571, 11815203, 682, 171, 668, 13724728, 444, 584, 585, 10176297, 444, 405, 584, 4470058, 331, 487, 668, 13725759, 610, 543, 277, 5196873, 543, 93, 92, 2763050, 543, 610, 97, 3815224, 543, 97, 94, 4802889, 93, 543, 94, 4144959, 596, 301, 155, 8737354, 140, 348, 445, 11577760, 348, 265, 583, 11361344, 348, 140, 351, 12891049, 265, 348, 351, 11031609, 164, 500, 437, 4466481, 166, 164, 437, 5057333, 164, 166, 338, 3744297, 164, 338, 253, 5589583, 500, 164, 253, 3810862, 452, 166, 441, 6632771, 181, 436, 566, 13196841, 571, 181, 566, 13327913, 265, 181, 571, 13196328, 309, 610, 277, 4338996, 682, 309, 277, 4731435, 309, 682, 668, 11230005, 487, 309, 668, 12804665, 309, 487, 610, 8208433, 171, 183, 585, 13855027, 682, 183, 171, 11885874, 610, 98, 97, 3617329, 98, 487, 331, 6308146, 325, 543, 92, 1973790, 543, 325, 187, 1644310, 148, 548, 560, 11299418, 570, 596, 338, 9331809, 596, 570, 301, 10053729, 166, 570, 338, 4799040, 570, 452, 301, 7493978, 452, 570, 166, 4992568, 336, 140, 445, 11500390, 619, 602, 156, 1643025, 619, 156, 661, 1971219, 392, 619, 661, 4860196, 602, 227, 438, 5516582, 227, 619, 613, 8866109, 619, 227, 602, 4268829, 613, 196, 155, 12088161, 619, 196, 613, 10115146, 196, 619, 392, 7946296, 246, 596, 155, 12879990, 196, 246, 155, 12418153, 246, 196, 494, 11037533, 348, 226, 445, 6574410, 226, 583, 179, 6967875, 226, 348, 583, 9735033, 176, 335, 617, 12751750, 335, 246, 617, 12487036, 246, 335, 596, 13344401, 596, 335, 338, 11829365, 338, 335, 253, 10842986, 335, 176, 253, 13409417, 633, 205, 603, 12354414, 452, 633, 603, 8147789, 567, 682, 277, 4142385, 567, 183, 682, 6504239, 176, 231, 253, 12487807, 325, 231, 187, 1775640, 140, 404, 351, 12167839, 436, 203, 541, 12078626, 181, 203, 436, 12407589, 404, 203, 351, 10637360, 203, 404, 561, 9713950, 203, 265, 351, 10370077, 203, 181, 265, 11946785, 439, 561, 560, 10238492, 548, 439, 560, 9387295, 203, 439, 541, 11224095, 439, 203, 561, 9778969, 541, 439, 211, 10830108, 439, 548, 211, 10040856, 548, 240, 211, 9254171, 240, 548, 417, 11639440, 196, 302, 494, 6306614, 226, 302, 445, 7155484, 302, 196, 392, 8341309, 302, 336, 445, 9649957, 336, 302, 392, 8337181, 187, 218, 405, 1512467, 386, 613, 155, 11431516, 386, 227, 613, 10838866, 301, 386, 155, 9526867, 666, 567, 277, 4078393, 666, 187, 405, 2301982, 543, 666, 277, 2696741, 666, 543, 187, 2170653, 567, 284, 183, 8864553, 284, 444, 585, 10637615, 183, 284, 585, 12935471, 444, 284, 405, 7031356, 284, 666, 405, 4402983, 666, 284, 567, 4271913, 336, 459, 140, 10450276, 459, 404, 140, 11906467, 561, 357, 560, 11233363, 404, 357, 561, 11242879, 357, 148, 560, 11839648, 548, 430, 417, 11706520, 148, 430, 548, 12300198, 302, 154, 494, 1445646, 154, 302, 226, 2036497, 154, 226, 179, 1183502, 405, 154, 179, 1578003, 218, 154, 405, 1380881, 545, 218, 187, 1315346, 209, 459, 661, 10173986, 156, 209, 661, 4332048, 459, 209, 404, 12493206, 209, 357, 404, 11512739, 330, 246, 494, 9526100, 154, 330, 494, 4205096, 246, 330, 617, 10644581, 330, 218, 617, 7292739, 330, 154, 218, 1380624, 545, 591, 218, 4076082, 591, 176, 617, 10974574, 218, 591, 617, 8345685, 591, 231, 176, 9988710, 591, 545, 231, 7096905, 234, 458, 156, 7086866, 458, 209, 156, 8728344, 458, 430, 148, 11966345, 430, 458, 234, 9981496, 357, 458, 148, 11973033, 209, 458, 357, 11833734, 240, 339, 211, 9187608, 199, 339, 240, 11112069, 199, 240, 417, 11446432, 495, 199, 417, 9596000, 386, 301, 603, 11238508, 459, 336, 392, 8072474, 459, 392, 661, 6367258 } }

-- 18. THE VOICE, taken apart: eleven signs for every thirtieth of a second
VOICE = "81B060:-F+&:K8:3;A8{535W9S>Ky;s;>6baBT>@?u:5,CT:97^4w449632.3c/+4'4B:5..+/2,%5D:9G0..1-&5D<?3@_8::95UbJ>NG?XAH:R^K5PHJ>JL6ZJR9NSG;KR7[9WJMVJ@GR7Z9TKGWD5AD7FV>L>v;b?;5B;5,8j0^/.4;;7F0907/'24;2619/H+';46400y,2,'63;2H.C-3.(6=:4G/</m-(D68664;2G-(68;380C.G.);453H18+y*'5F3AD9=7;7)BZ7X@D9>E;4Dg9b.FN=Z=;9VNFCAY<.B>9~DAY;O;.?@8zYCCDL>:A=8cC@X=M;6>H8A-C`8M8c85,68252/0<.'88;454F-A,&5;86G/</A.&5891G/;-A-%550482H/E,%6816<4@483'2:67B482:1'67;0+28/30%6681H-4.A+%66H-8-4-q+%6840J,;,9+$64;/J-8,s+'65I->,K+9,&62I.C,3-=+%648/I.C-@-%<>E70997B3+Da9c.D|9s;<:lE_sA.FQ=@9r.HP<G;E@C9fDE;?q;>=;9cOHD@p;6=K9uYKDMNE.LR8nNN.KK>CDKIH-DL<4=1<?-DH8L7e61978TMNmD.Hw<?7pKDA?-A5=A3[6SI:=7^862JS051b-_-15-z*s*8*x(<{+4+q)y)9)59+4*q)b)`(+=.7.C,9+0+&>B5AG:;6d254L=FF=A4b274><:E3_1:1.4KC7;8f363.CE3H;DE5[382@C1E/;.J-,B-9-,/2-@*%9-*/1,6)D($:745+420?+'448,*/L*:+%..8+L*=*P)%2BH191A-|,,1IF;d18/@..2C55e/91H.,9H2>57@5G089B1@G9@6510/28,D+Q*).%4/x)K)7*.*$53G,u*w)A*$6/0*4(K(x'&@.,02/x*9*&>01/*/8*A)&*,.(######$0+#########-)6(4(####%4YFD,=y3a5.5_GI>Jc>P5?5K=Gt?b>F>:3F`>1>5<{320.*+-)2)6)%0/6*++2))+&1:D.7.J+>*'4>B626:3=1-5V?I8EA?D869d7XAEDC<@A8lMGBD:EW==8ja@.Ff>;=9-Oe<z7N5p421/f+,._*l*&|)r(N(H(0)1x*v(.)|(N(0:*y)1*,*A),7,K)0*-*z()7/0-L*)-<)&7B>8D103@.(@<1:975/<,(1>92@05+*,$3C::B570b.*A?2B9;H142+01>.E.8.A+%0371=/Y+;,$60/.*.B(:($0672=-*0,,&,/0-6+3**+$--6+V)G(1($0CC36/-12/*0=68C5=1P,*C000c,.-A*%E91783?2a++8?F9?413D.-1?@6G4806.+,/6-E*2*C)%65-3J//,;**7KABt8K8-;78XBDw>bG.>28mm:.@E:H998vCD.@M8a4:8xCHM>.D;968tBKM>.B;898uBEMA-@r4;7]k>L=-=f2884L.m-`,,/)75*,=)M(:)$773,;)K(5($794/A-E+<)$7790D,4,L)$76:22/G)<*$73K*<*I*.*$71;+K*N*/*$7/;+L*N)d'(7.;)y(+*u(&8303D/>/B.&7>>14/00;-(6<<1/0B.G,'/991512-;*$4;95?4.3<1*8?3>>:C5.1,36D1>0.19/(-20.D*3*?*%60-0D*0*>)$62,+9)2)A($-8<.2,6+X)&,0@*:)6)D($3*-*L(I'##$-2E/205.J*%1?I/D/?,,.&10`*7*H)C)$5919C2:1?/(5>9;B9>300+B<9;5<=3F-+3170D.?,;,$=-I*?*:*C*$;0K-5,=+3,$3*H)Q):)C)$2):)H(####$31A(,)K'##$,260n*H*2*$,05.O*m*@)$6,-+*+3)D($36;+8)I(5)$5*++-*/)2)$6?4/+0I,?*$6@J/80G.=.$6N??D98:G7+7oB?@89:>658I.DM7B>53*8`L<5>-@G8/7}K<5;t6U6.6R2G8;?9I5(1:9,6,H+*-$AA7A-:<5?4'7`CCA>J<9:/6XIJ8H?DDB06aJE_8S6D7-3ID66613;1'3QC:77A1E0)6]8AR9I:?9,6R?9I7R2,7*6bHE8>F6d414`FC7CO<H:AP=5?,?26k/77-+.2+4*J+%,26/4.J-d*+6[G>3:<8c544K=DEB`@68;3NCC;?68A2-2G:8B7+971'3RC?;@{1+7+2NJ<:<B;y6.2KIDA5:5a2.3?a1I1*5A-&28G5^2@291'7>>8E604{0*6>B7<5{1:1)=0+3-08-3-$###########"
