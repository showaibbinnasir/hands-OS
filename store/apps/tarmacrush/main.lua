-- TARMAC RUSH. A chase-view street racer for hands OS, in the spirit of the phone racers of the 2000s.
-- Section 1 holds the numbers that are easiest to change. Everything the game can use is in GUIDE.md.

-- 1. CARS AND TRACKS ------------------------------------------------
-- top: km/h. acc, grip and nos: 1 is normal. price: 0 means you start with it
local CARS = {
  { id = "kitsu",    make = "KITSU",    name = "RS-4 Tuner",   class = "D", top = 158, acc = 1.00, grip = 1.05, nos = 1.00, price = 0,     c = 0xFFA200 },
  { id = "bruiser",  make = "BRUISER",  name = "427 Magnum",   class = "C", top = 166, acc = 1.12, grip = 0.94, nos = 1.10, price = 6000,  c = 0xF0480F },
  { id = "norden",   make = "NORDEN",   name = "GT 660",       class = "B", top = 174, acc = 1.20, grip = 1.18, nos = 1.10, price = 14000, c = 0x2F7DFF },
  { id = "vantora",  make = "VANTORA",  name = "Spettro 77",   class = "A", top = 182, acc = 1.32, grip = 1.22, nos = 1.25, price = 28000, c = 0x6FDB1C },
  { id = "aurelion", make = "AURELION", name = "X1 Hyper",     class = "S", top = 190, acc = 1.50, grip = 1.32, nos = 1.45, price = 50000, c = 0x23D8FF },
}
local LIMIT = 200                                              -- km/h. Nobody goes faster, not even with nitro
-- pace: how fast the rivals are, km/h. pay: money for first place
-- road: { segments, curve, hill, "t" for a tunnel }. Curve: minus is left. Around 1000 segments is half a minute
local TRACKS = {
  { name = "Palm Coast", sub = "Sunset sprint", laps = 2, pace = 143, pay = 2500, cars = 9, look = "coast", c = 0xFF8A3C,
    road = { {60,0,0}, {70,.011,2}, {40,0,0}, {60,-.016,-2}, {50,0,3}, {90,.018,0}, {40,0,-3}, {70,-.02,0}, {30,0,0}, {60,.014,4}, {60,-.014,-4}, {70,0,0}, {80,-.012,2}, {50,.02,-2}, {60,0,0} } },
  { name = "Neon City", sub = "Midnight run", laps = 2, pace = 155, pay = 4200, cars = 12, look = "city", c = 0xFF3FA4,
    road = { {60,0,0}, {50,.02,0}, {40,0,2}, {50,-.022,-2}, {80,0,0,"t"}, {50,-.02,0}, {30,0,0}, {60,.024,3}, {60,0,-3}, {40,-.024,0}, {40,.024,0}, {70,0,2}, {70,-.014,-2}, {60,.018,0}, {60,0,0} } },
  { name = "Alpine Pass", sub = "Hairpins and tunnels", laps = 2, pace = 166, pay = 6500, cars = 11, look = "alps", c = 0x6FC3FF,
    road = { {50,0,0}, {60,.022,5}, {40,-.026,5}, {70,0,0,"t"}, {50,.026,-5}, {40,0,-5}, {60,-.024,4}, {40,.018,4}, {80,-.012,0,"t"}, {50,.028,-4}, {50,-.022,-4}, {60,0,3}, {60,.02,-3}, {50,-.02,0}, {50,0,0} } },
  { name = "Dune Canyon", sub = "Flat out in the heat", laps = 3, pace = 177, pay = 9000, cars = 13, look = "dune", c = 0xE8743B,
    road = { {70,0,0}, {60,-.018,4}, {60,.024,-4}, {40,0,5}, {50,-.026,-5}, {60,.012,0}, {70,0,4,"t"}, {50,-.024,-4}, {50,.028,3}, {60,0,-3}, {60,-.02,0}, {40,.02,0}, {60,0,0} } },
}
-- the colors of each place. sky: top, middle, horizon. land and road: two shades that alternate. rum: the edge of the road
local LOOK = {
  coast = { sky = {0x3B2A78,0xD9508A,0xFFC46B}, fog = 0xF2A277, land = {0xE0B577,0xD5A768}, road = {0x55505E,0x504B59}, rum = {0xF4F1EA,0xE8483C}, line = 0xFFF3D6, sea = {0x2E7FA8,0x3A8EB4}, wall = 0x6B4B52, tun = {0x4A3A46,0x40323D} },
  city  = { sky = {0x070620,0x2A1458,0xC23A86}, fog = 0x4A2464, land = {0x1B1A2E,0x211F36}, road = {0x2B2C3B,0x272836}, rum = {0x29E0FF,0xFF3FA4}, line = 0xCFE6FF, wall = 0x2A2747, tun = {0x37406A,0x2A3052}, night = true },
  alps  = { sky = {0x2C6FD0,0x79B4EE,0xE4F2FC}, fog = 0xC9DEEE, land = {0x5C9C52,0x529149}, road = {0x62666E,0x5C6068}, rum = {0xF6F8FA,0xD93A36}, line = 0xFFFFFF, wall = 0x7C8794, tun = {0x565F6B,0x49515C} },
  dune  = { sky = {0x3F7FC4,0xF1B27A,0xFFE2B0}, fog = 0xF0C190, land = {0xD98A50,0xCF7F47}, road = {0x6A5A58,0x645452}, rum = {0xFFF0D8,0xB8402A}, line = 0xFFE9B8, wall = 0xB0603E, tun = {0x7A4636,0x6A3B2E} },
}
local UPS = { { "Engine", 1500 }, { "Grip", 1200 }, { "Nitro", 1000 } }          -- the three upgrades and what the first step costs
local PRIZE = { 1, .65, .45, .25, .15, .1 }                                    -- share of the money for places 1 to 6
local NAMES = { "Rook", "Mika", "Dax", "Vesna", "Ozzy" }

-- 2. PICTURES -------------------------------------------------------
-- made together with the pictures: how big every sprite is
local SIZE = {
  kitsu = { { 150, 113 }, { 102, 85 }, { 76, 64 }, { 43, 36 } },
  bruiser = { { 163, 114 }, { 113, 84 }, { 85, 63 }, { 48, 35 } },
  norden = { { 154, 111 }, { 108, 82 }, { 81, 62 }, { 46, 35 } },
  vantora = { { 166, 111 }, { 117, 82 }, { 88, 62 }, { 49, 35 } },
  aurelion = { { 170, 112 }, { 129, 83 }, { 96, 62 }, { 54, 35 } },
  sedan = { { 137, 110 }, { 104, 84 }, { 78, 63 }, { 44, 35 } },
  van = { { 164, 158 }, { 125, 120 }, { 93, 90 }, { 52, 50 } },
  palm = { { 150, 104, 1, 0, 1, "palm1" }, { 102, 71, 2, 0, 0.68, "palm2" }, { 102, 71, 2, 1, 0.46, "palm2" }, { 45, 31, 3, 0, 0.3, "palm3" }, { 45, 31, 3, 1, 0.2, "palm3" }, { 45, 31, 3, 2, 0.13, "palm3" } },
  pine = { { 96, 170, 1, 0, 1, "pine1" }, { 65, 116, 2, 0, 0.68, "pine2" }, { 65, 116, 2, 1, 0.46, "pine2" }, { 29, 51, 3, 0, 0.3, "pine3" }, { 29, 51, 3, 1, 0.2, "pine3" }, { 29, 51, 3, 2, 0.13, "pine3" } },
  cact = { { 62, 100, 1, 0, 1, "cact1" }, { 38, 62, 2, 0, 0.62, "cact2" }, { 38, 62, 2, 1, 0.38, "cact2" }, { 15, 24, 2, 0, 0.24, "cact3" }, { 15, 24, 2, 1, 0.15, "cact3" } },
  rock = { { 100, 58, 1, 0, 1, "rock1" }, { 62, 36, 2, 0, 0.62, "rock2" }, { 62, 36, 2, 1, 0.38, "rock2" }, { 24, 14, 2, 0, 0.24, "rock3" }, { 24, 14, 2, 1, 0.15, "rock3" } },
}
local PTS = {      -- per car and frame: two tail lights, two exhausts
  { { { -35.7, -51.8 }, { 58, -58.8 }, { -13.9, -18.7 }, { 40.1, -23.7 } }, { { -48.6, -54.8 }, { 48.6, -54.8 }, { -28.1, -20.4 }, { 28.1, -20.4 } }, { { -58, -58.8 }, { 35.7, -51.8 }, { -40.1, -23.7 }, { 13.9, -18.7 } } },
  { { { -24.5, -49.4 }, { 50.8, -55.5 }, { -25.1, -17.2 }, { 53.6, -24.9 } }, { { -39.3, -51.7 }, { 39.3, -51.7 }, { -41.1, -20 }, { 41.1, -20 } }, { { -50.8, -55.5 }, { 24.5, -49.4 }, { -53.6, -24.9 }, { 25.1, -17.2 } } },
  { { { -29.2, -47.9 }, { 55.2, -54.7 }, { 2.4, -25.4 }, { 27.2, -27.8 } }, { { -44, -50.7 }, { 44, -50.7 }, { -13, -25.7 }, { 13, -25.7 } }, { { -55.2, -54.7 }, { 29.2, -47.9 }, { -27.2, -27.8 }, { -2.4, -25.4 } } },
  { { { -36.7, -50.3 }, { 57.2, -57.9 }, { 5.7, -39.9 }, { 19.1, -41.1 } }, { { -48.9, -53.4 }, { 48.9, -53.4 }, { -7, -39.6 }, { 7, -39.6 } }, { { -57, -57.9 }, { 36.9, -50.3 }, { -18.9, -41.1 }, { -5.5, -39.9 } } },
  { { { -35.2, -47.2 }, { 57.2, -54.9 }, { 9.1, -58.6 }, { 15.9, -59.2 } }, { { -48.2, -50.3 }, { 48.2, -50.3 }, { -3.6, -58.1 }, { 3.6, -58.1 } }, { { -57.2, -54.9 }, { 35.2, -47.2 }, { -15.9, -59.2 }, { -9.1, -58.6 } } },
}
local HERO = { { 220, 116 }, { 220, 101 }, { 220, 104 }, { 220, 94 }, { 220, 96 } }
local NAMES_P = { "alps", "aurelion", "aurelion2", "aurelion3", "aurelion4", "aurelionH", "bruiser", "bruiser2", "bruiser3", "bruiser4", "bruiserH", "cact1", "cact2", "cact3", "city", "glow", "kitsu", "kitsu2", "kitsu3", "kitsu4", "kitsuH", "mesa", "norden", "norden2", "norden3", "norden4", "nordenH", "palm1", "palm2", "palm3", "pine1", "pine2", "pine3", "rock1", "rock2", "rock3", "sedan", "sedan2", "sedan3", "sedan4", "van2", "van3", "van4", "vantora", "vantora2", "vantora3", "vantora4", "vantoraH" }
local SC = { 1, .76, .57, .43, .32, .24, .17, .12 }
local rect, rrect, circle, ring, line, tri, text, draw, sprite, tone = rect, rrect, circle, ring, line, tri, text, draw, sprite, tone
local floor, abs, min, max, rnd, sin, pi = floor, abs, min, max, rnd, sin, pi
local WHITE, BLACK, PANEL, GOLD, CYAN, RED = 0xFFFFFF, 0x000000, 0x0B1020, 0xFFC23A, 0x23D8FF, 0xFF3B2E
local I, todo, loaded = {}, {}, 0

-- 3. WHAT IS SAVED --------------------------------------------------
local S = { cash = 0, car = 1, track = 1, open = 1, wheel = 0, sound = 1, view = 0, own = { 1, 0, 0, 0, 0 }, up = {}, best = { 0, 0, 0, 0 } }
for i = 1, 15 do S.up[i] = 0 end
local function store()
  local t = { 2, S.cash, S.car, S.track, S.open, S.wheel, S.sound }
  for _, l in ipairs { S.own, S.up, S.best } do for _, v in ipairs(l) do t[#t + 1] = v end end
  t[#t + 1] = S.view save(table.concat(t, ","))
end
local function restore()
  local t = {} for v in (load() or ""):gmatch("[^,]+") do t[#t + 1] = floor(tonumber(v) or 0) end
  if #t < 31 then return end
  S.cash, S.car, S.track, S.open, S.wheel, S.sound = t[2], max(1, min(5, t[3])), max(1, min(4, t[4])), max(1, min(4, t[5])), t[6], t[7]
  for i = 1, 5 do S.own[i] = t[7 + i] end for i = 1, 15 do S.up[i] = t[12 + i] end for i = 1, 4 do S.best[i] = t[1] >= 2 and t[27 + i] or 0 end S.view = t[32] == 1 and 1 or 0
  if S.own[S.car] == 0 then S.car = 1 end
end
local function level(car, k) return S.up[(car - 1) * 3 + k] end
local function snd(a, b, ms, n, v) if S.sound == 1 then tone(a, b, ms, n, v) end end
-- the board has one kind of voice: a sliding pulse mixed with noise. Every sound here is several of them, some a little later
local later = {}
local function after(t, a, b, ms, n, v) later[#later + 1] = { t, a, b, ms, n, v } end
local function sounds(dt) for i = #later, 1, -1 do local q = later[i] q[1] = q[1] - dt if q[1] <= 0 then snd(q[2], q[3], q[4], q[5], q[6]) table.remove(later, i) end end end
local FX = {
  coin = function() snd(1976, 1976, 70, 0, .16) after(.07, 2637, 2637, 340, 0, .17) after(.07, 5290, 5274, 200, 0, .05) end,                      -- two bright notes and a shimmer
  can = function() snd(3200, 6500, 260, .93, .3) after(.05, 523, 523, 90, 0, .15) after(.12, 784, 784, 90, 0, .15) after(.19, 1046, 1046, 260, 0, .17) end,   -- a valve opens, then three notes
  nitro = function() snd(60, 34, 700, .55, .5) snd(900, 3600, 520, .9, .34) after(.12, 120, 210, 600, .7, .22) end,
  shift = function() snd(95, 48, 70, .5, .26) after(.05, 2600, 700, 130, .96, .13) end,                                                           -- a clunk and the turbo letting go
  crash = function() snd(120, 32, 240, .45, .5) snd(2400, 300, 150, .97, .34) after(.05, 612, 588, 160, .3, .16) after(.09, 1730, 1500, 130, .5, .1) end,
  smash = function() snd(90, 26, 420, .4, .55) snd(3000, 200, 300, .98, .38) after(.08, 840, 790, 260, .25, .18) after(.16, 2210, 1900, 260, .55, .14) after(.3, 1400, 1200, 180, .6, .09) end,
  pass = function() snd(420, 150, 240, .86, .3) end,
}
local burst0 = burst local function burst(x, y, c, n) burst0(x, S.view == 1 and y - 85 or y, c, n) end
local function click() snd(520, 760, 60, 0, .2) end

-- 4. BUILDING A TRACK -----------------------------------------------
local CX, YB = 400, 480                                       -- middle and bottom of the view
local FAR, CAMH, HOR, CARY = 128, .833, 190, 440     -- one unit is half the road. The camera sits CAMH above it
local C, Y, T, OB, LEN = {}, {}, {}, {}, 0                   -- per segment: curve, height, tunnel, things beside the road
local LOD = {}                                                -- segments get longer in the distance
do local n = 0 while n <= FAR do LOD[#LOD + 1] = n n = n + (n < 24 and 1 or n < 56 and 2 or 4) end end
local K = { g = { {}, {} }, r = { {}, {} }, m = { {}, {} }, l = {}, s = { {}, {} }, t = { {}, {} } }     -- colors, already mixed with the haze
local function put(i, o) i = i % LEN OB[i] = OB[i] or {} table.insert(OB[i], o) end
local function build(tr)
  C, Y, T, OB, LEN = {}, {}, {}, {}, 0
  local L, h = LOOK[tr.look], 0
  for _, s in ipairs(tr.road) do
    local n, h0 = s[1], h h = h + s[3]
    for i = 0, n - 1 do
      local e = min(1, i / 22, (n - i) / 22) e = e * e * (3 - 2 * e)
      local q = (i + 1) / n
      C[LEN], Y[LEN], T[LEN] = s[2] * e, h0 + (h - h0) * (.5 - .5 * math.cos(q * pi)), s[4] and i > 4 and i < n - 5 LEN = LEN + 1
    end
  end
  for i = 0, LEN - 1 do Y[i] = Y[i] - h * i / LEN end          -- the end meets the start
  for i = 10, LEN - 1 do
    local far = i > 14
    if abs(C[i]) > .015 and i % 6 == 0 and not T[i] then put(i, { "arrow", C[i] > 0 and -1.5 or 1.5, C[i] > 0 and 1 or -1 }) end
    if T[i] then
      if not T[i - 1] then put(i, { "gate", 0 }) end
    elseif not T[(i + 6) % LEN] then
      if tr.look == "coast" then
        if i % 7 == 0 then put(i, { "palm", 2.1 + rnd() * .4, rnd() * .3 + 1.5 }) end
        if i % 11 == 3 then put(i, { "palm", -2.2, 1.6 }) end
        if i % 16 == 9 then put(i, { "palm", 3.6 + rnd(), 1.5 }) end
      elseif tr.look == "city" then
        local b = floor(i / 8) local q = b * 37 % 11
        if i % 8 < 7 then for s = -1, 1, 2 do local z = (b * 53 + s * 17) % 13 if z > 2 then put(i, { "wall", s * 2.7, 1.5 + z * .16, i % 8 == 0, (b + s) % 4, i }) end end end
        if i % 16 == 4 then put(i, { "lamp", -1.55 }) end if i % 16 == 12 then put(i, { "lamp", 1.55 }) end
      elseif tr.look == "alps" then
        if i % 5 == 0 then put(i, { "pine", 2.5 + rnd() * 1.6 }) end if i % 5 == 2 then put(i, { "pine", -2.5 - rnd() * 1.6 }) end
        if i % 4 == 0 and far then put(i, { "rail", 1.32 }) put(i, { "rail", -1.32 }) end
      else
        if i % 13 == 0 then put(i, { "cact", 2.1 + rnd() * 1.6 }) end if i % 17 == 5 then put(i, { "cact", -2.1 - rnd() * 1.6 }) end
        if i % 11 == 4 then put(i, { "rock", 2.4 + rnd() * 2 }) end if i % 9 == 7 then put(i, { "rock", -2.4 - rnd() * 2 }) end
      end
      if i % 90 == 45 and tr.look ~= "city" then put(i, { "board", i % 180 == 45 and 2.5 or -2.5, i // 90 % 5 + 1 }) end
    end
  end
  put(8, { "start", 0 })
  for k, n in ipairs(LOD) do
    local f = min(.92, (n / FAR) ^ .8 * .95)
    for b = 1, 2 do
      local d = n > 40 and .5 or n > 24 and .25 or 0           -- stripes melt together far away, so they don't flicker
      local function two(a, z) return blend(blend(a[b], a[3 - b], d), z or L.fog, f) end
      K.g[b][k], K.r[b][k], K.m[b][k], K.t[b][k] = two(L.land), two(L.road), two(L.rum), two(L.tun, dim(L.fog, .5))
      if L.sea then K.s[b][k] = two(L.sea) end
    end
    K.l[k] = blend(L.line, L.fog, f)
  end
end
local function backdrop(L)                                     -- painted once, then kept with grab()
  grad(0, 0, 800, 110, L.sky[1], L.sky[2]) grad(0, 110, 800, 84, L.sky[2], L.sky[3]) grad(0, 194, 800, 286, L.fog, L.land[1])
  if L == LOOK.coast then
    for i = 6, 1, -1 do circle(520, 150, 34 + i * 13, 0xFFD98A, .07) end circle(520, 150, 36, 0xFFF0C0)
    for _, c in ipairs { {80,60,190}, {250,38,140}, {600,70,220}, {360,96,120} } do rrect(c[1], c[2], c[3], 9, 4, 0xFFB38A, .45) rrect(c[1] + 30, c[2] + 9, c[3] - 70, 6, 3, 0xFF8F9A, .4) end
  elseif L.night then
    for i = 1, 70 do circle(rnd(800), rnd(120), rnd() * 1.3 + .4, WHITE, .3 + rnd() * .6) end
    for i = 4, 1, -1 do circle(620, 62, 24 + i * 9, 0xBFD0FF, .06) end circle(620, 62, 24, 0xF1F4FF) circle(612, 57, 5, 0xD3DAF0) circle(628, 70, 7, 0xD8DFF3)
  else
    local sun = L == LOOK.dune
    for i = 6, 1, -1 do circle(610, 70, 28 + i * 14, 0xFFF6D8, .08) end circle(610, 70, 28, 0xFFFBEA)
    for _, c in ipairs(sun and { {120,50,160}, {330,84,120} } or { {60,54,150}, {260,36,120}, {430,92,170}, {690,110,110} }) do
      local x, y, w = c[1], c[2], c[3] rrect(x, y, w, 16, 8, sun and 0xF6D3AE or 0xEAF3FB) circle(x + w * .35, y + 2, 16, sun and 0xF6D3AE or 0xEAF3FB) circle(x + w * .55, y, 13, sun and 0xF6D3AE or 0xEAF3FB) circle(x + w * .72, y + 5, 9, sun and 0xF6D3AE or 0xEAF3FB)
    end
  end
end

-- 5. THE RACE -------------------------------------------------------
local mode, tr, L = "load", TRACKS[1], LOOK.coast
local pos, px, vx, v, steer, camx, bgx, clock, wait, lap, place, nitro, burn, boost, shake, drift, brake, heat, earned, combo, over, fresh, dtS, tick, gear, spd = 0, 0, 0, 0, 0, 0, 0, 0, 3, 1, 6, .5, false, 0, 0, 0, false, 0, 0, 0, 0, true, 0, 0, 1, 0
local vy, sus, susv, pit, cut, air, engT, slope0 = 0, 0, 0, 0, 0, 0, 0, 0     -- body movement and engine
local cars, items, msg, me, streaks, stats = {}, {}, {}, nil, {}, {}
local KM = 6.25                                                 -- km/h in one unit a second
local function say(s, c) table.insert(msg, 1, { s, c or WHITE, 1.4 }) msg[4] = nil end
local function earn(n) earned = earned + n end
local function traffic(o, ahead)
  o.kind, o.pos, o.v, o.lane = rnd() < .36 and "van" or "sedan", ahead, rnd(68, 98) / KM, rnd(3) * 2 - 4
  o.x, o.tint, o.fly, o.near, o.hit = o.lane * .32, ({ false, 0xE02020, 0x2060E0, 0xFFC400, 0x20262E })[rnd(5)], nil, nil, 0
  if o.kind == "van" then o.tint = nil end
end
local function newrace()
  tr = TRACKS[S.track] L = LOOK[tr.look] build(tr)
  me = CARS[S.car]
  local e, g, n = level(S.car, 1), level(S.car, 2), level(S.car, 3)
  stats = { top = me.top * (1 + e * .013) / KM, acc = me.acc * (1 + e * .07), grip = me.grip * (1 + g * .07), nos = me.nos * (1 + n * .12) }
  pos, px, vx, v, steer, camx, bgx, clock, wait, lap, place = 0, .34, 0, 0, 0, .3, 0, 0, 3.6, 1, 6
  nitro, burn, boost, shake, drift, heat, earned, combo, over, fresh, tick, gear = .5, false, 0, 0, 0, 0, 0, 0, 0, true, 0, 1
  stats.take, stats.miss, stats.drift = 0, 0, 0
  cars, items, msg, streaks, later = {}, {}, {}, {}, {} sus, susv, pit, cut, engT, slope0 = 0, 0, 0, 0, 0, 0
  for i = 1, 5 do                                               -- the grid: five rivals in front of you
    local m = CARS[(S.car + (i - 1) % 4) % 5 + 1]
    cars[i] = { rival = i, kind = m.id, pos = 3.4 + (5 - i) * 1.7, x = i % 2 == 0 and .34 or -.34, lane = 0, v = 0, top = (tr.pace * .55 + stats.top * KM * .45) * (1.062 - i * .032) / KM, hit = 0, wob = rnd() * 6 }
  end
  for i = 1, tr.cars do local o = {} traffic(o, 60 + i * 26 + rnd(12)) cars[#cars + 1] = o end
  for i = 1, floor(LEN / 58) do items[i] = { pos = 40 + i * 58 + rnd(20), x = rnd(-1, 1) * .6, nos = i % 2 == 0, on = true } end
  mode = "race"
end
local function finish()
  local p = place mode = "done" over = 0 burn = false
  local prize = floor(tr.pay * PRIZE[p] / 10 + .5) * 10 stats.prize, stats.place = prize, p
  S.cash = S.cash + prize + earned
  stats.new = S.best[S.track] == 0 or clock * 100 < S.best[S.track]
  if stats.new then S.best[S.track] = floor(clock * 100) end
  if p <= 3 and S.open == S.track and S.open < #TRACKS then S.open = S.open + 1 stats.open = TRACKS[S.open].name else stats.open = nil end
  store() if p <= 3 then snd(523, 523, 140, 0, .3) snd(784, 1046, 500, 0, .3) else snd(400, 200, 400, 0, .3) end
end

-- touch: the left thumb steers, the right thumb has nitro and brake. The gas is automatic
local BL, BR, BN, BB = { 78, 398, 62 }, { 226, 398, 62 }, { 722, 392, 66 }, { 584, 420, 50 }      -- x, y, radius
local still, repaint, paused
local GEAR = { 0, .2, .37, .55, .73, .91 }                     -- share of the top speed where each gear begins
local VOICE = { 1.25, .78, 1.12, 1.4, 1.55 }                   -- how high each engine sings
local want, slideX, slideNow, held, keyN = 0, nil, 0, false, false
local function on(b, x, y, g) return (x - b[1]) ^ 2 + (y - b[2]) ^ 2 < (b[3] + (g or 16)) ^ 2 end
local function hands()
  local t, l, r, n, b, s = { touches() }, false, false, false, false, nil
  for i = 1, #t, 2 do
    local x, y = t[i], t[i + 1]
    if x > 470 and y > 200 then if on(BB, x, y, 14) then b = true else n = true end
    elseif x < 400 and y > 150 then if S.wheel == 1 then s = x elseif x < 152 then l = true else r = true end end
  end
  brake = b
  if n and not keyN and wait <= .6 then
    if burn then burn = false elseif nitro > .12 then burn = true FX.nitro() shake = .3 if wait <= 0 then say("NITRO!", CYAN) end end
  end
  keyN = n
  if S.wheel == 1 then
    if s then if not slideX then slideX = s end slideX = max(s - 90, min(s + 90, slideX)) slideNow = (s - slideX) / 90 want = slideNow else slideX, want = nil, 0 end
  else want = (r and 1 or 0) - (l and 1 or 0) end
end

local function bump(o, side)
  shake = .5 FX.crash() for i = 1, 3 do burst(400 + side * 60, 400, i == 1 and WHITE or GOLD, 5) end
end
local function knock(o)                                         -- a takedown: the other car flies off the road
  o.fly, o.fv, o.fx = 0, 2.6, (o.x >= px and 1 or -1) * (1.2 + rnd()) o.v = min(LIMIT / KM, v * 1.05)
  stats.take = stats.take + 1 local pay = o.police and 300 or o.rival and 150 or 60 earn(pay) nitro = min(1, nitro + .08) heat = heat + 1
  say((o.police and "BUSTED THE COP  $" or "TAKEDOWN  $") .. pay, GOLD) shake = .7 v = v * .97 FX.smash() burst(400, 380, GOLD, 16) burst(400, 380, 0xFF6A2A, 12)
end
local function drive(dt)
  local plz = pos + 1.467                                      -- where the car is. The camera follows 1.467 behind
  local seg = floor(plz) % LEN local c = C[seg] local f = v / stats.top
  -- the engine pushes hard at low speed, the air holds you back at high speed
  local a, offroad = 0, abs(px) > 1.1 and not T[seg]
  local top = stats.top
  if wait > 0 then wait = wait - dt
    if stats.beep ~= math.ceil(wait) then stats.beep = math.ceil(wait) if wait > 0 and wait <= 3 then snd(440, 440, 180, 0, .3) elseif wait <= 0 then snd(880, 880, 420, 0, .35) say("GO!", GRN) end end
  else
    clock = clock + dt cut = max(0, cut - dt)
    if burn then nitro = nitro - dt * .25 / stats.nos if nitro <= 0 or brake then nitro = max(0, nitro) burn = false end top = min(LIMIT / KM, top * (1.15 + .05 * stats.nos)) end
    local tow = false for _, o in ipairs(cars) do local d = o.pos - plz if d > 1 and d < 6 and abs(o.x - px) < .22 and o.v > 14 then tow = true end end       -- the slipstream of a car in front
    if tow then top = top * 1.03 end
    a = (burn and 10.5 or 8.6 * stats.acc) * (1 - (v / top) ^ 2) if cut > 0 and not burn then a = a * .15 end if v > top then a = max(-5, a * 3) end
    if offroad then a = min(a, 3.5) - v * .42 shake = max(shake, f * .2) if rnd() < .3 then burst(400 + rnd(-60, 60), 436, L.land[2], 1) end end
    if brake then a = (abs(steer) > .35 and v > 13) and -2.6 - abs(vx) or -21 end
    a = a - abs(vx) * abs(steer) * .5                           -- tyres that work sideways cost speed
    v = min(LIMIT / KM, max(brake and 0 or 1, v + a * dt))
  end
  pit = pit + (max(-1.4, min(1, a / 9)) - pit) * min(1, dt * 6)  -- the nose dives or lifts
  local sl = (Y[(seg + 1) % LEN] - Y[seg]) susv = susv + (-(sl - slope0) * v * 6 - sus * 130 - susv * 11) * dt slope0 = sl sus = max(-.12, min(.12, sus + susv * dt))      -- springs
  -- steering: the wheel sets where the car wants to go, the tyres need time to get it there
  local rate = (want == 0 or want * steer < 0) and 7.5 or 4.6 + (1 - f) * 2
  steer = steer + max(-rate * dt, min(rate * dt, want - steer))
  local sliding = brake and abs(steer) > .35 and v > 13
  drift = drift + ((sliding and (steer > 0 and 1 or -1) or 0) - drift) * min(1, dt * (sliding and 6 or 4))
  if sliding then nitro = min(1, nitro + dt * .17) stats.drift = stats.drift + dt * v combo = combo + dt if combo > 1 then combo = 0 earn(30) say("DRIFT  $30", CYAN) end else combo = 0 end
  local force = c * v * v * .062 / stats.grip                   -- what the bend does to you
  local turn = steer * (2.15 + stats.grip * .35) * min(1, v / 9) * (sliding and 1.3 or 1) - force * (sliding and .55 or want == 0 and .6 or .85)
  local bite = offroad and 2.6 or sliding and 3 or 8.5 * min(1.25, stats.grip)
  vx = vx + (turn - vx) * min(1, bite * dt) px = px + vx * dt
  stats.squeal = (stats.squeal or 0) - dt
  local slip = sliding and 1 or not offroad and max(0, abs(turn - vx) * .5 + abs(force) * .45 - .75) or brake and v > 8 and .6 or 0
  if slip > .1 and stats.squeal <= 0 and wait <= 0 and mode == "race" then stats.squeal = .1 local h = 760 + rnd(60) + f * 180 snd(h, h - 40, 150, .42, min(.13, .05 + slip * .07)) end
  local edge = T[seg] and 1.12 or 2.2
  if abs(px) > edge then px = px > 0 and edge or -edge if T[seg] then if abs(vx) > .8 then FX.crash() shake = .4 end v = v * (1 - dt * 1.2) if tick % 3 == 0 then burst(400 + (px > 0 and 70 or -70), 410, GOLD, 3) snd(700, 420, 70, .85, .2) end end vx = -vx * .3 end
  camx = camx + (px * .88 - camx) * min(1, dt * 8)
  bgx = bgx + c * v * dt * 34
  pos = pos + v * dt
  boost = boost + ((burn and 1 or 0) - boost) * min(1, dt * 5) shake = max(0, shake - dt * 1.4)
  if not burn then nitro = min(1, nitro + dt * .012) end
  if pos >= lap * LEN and mode == "race" then lap = lap + 1 if lap > tr.laps then lap = tr.laps finish() else say(lap == tr.laps and "FINAL LAP" or "LAP " .. lap, GOLD) snd(660, 990, 260, 0, .3) end end
  -- the other cars
  plz = pos + 1.467
  for _, o in ipairs(cars) do
    local d = o.pos - plz
    if o.fly then
      o.fly = o.fly + o.fv * dt o.fv = o.fv - 6 * dt o.x = o.x + o.fx * dt * 1.6 o.pos = o.pos + o.v * dt
      if o.fly < 0 then o.fly = 0 o.fv = -o.fv * .4 o.v = o.v * .5 end
      o.down = (o.down or 0) + dt
      if o.down > 1.3 then o.down = nil o.fly = nil if o.rival then o.v = o.top * .62 o.x = max(-.7, min(.7, o.x)) elseif o.police then o.gone = true else traffic(o, plz + 110 + rnd(40)) end end
    elseif wait <= 0 then
      if o.rival then
        local t = o.top * (d > 30 and .9 or d > 10 and .96 or d < -30 and 1.26 or d < -7 and 1.15 or 1.02)
        t = t * (1 - abs(C[floor(o.pos) % LEN]) * 3) + sin(clock * .7 + o.wob) * .8
        if place > 1 and t < v * .8 and d < 0 then t = min(o.top * 1.2, v * .97) end
        t = min(t, LIMIT / KM) o.v = o.v + max(-14 * dt, min(9.4 * (1.12 - min(1, o.v / t) ^ 2) * dt, t - o.v))
        for _, q in ipairs(cars) do                             -- look ahead and go around whoever is slower
          local e = q.pos - o.pos if q ~= o and e > 0 and e < 9 and q.v < o.v + 1 and abs(q.x - o.x) < .5 and not q.fly then o.lane = q.x > 0 and q.x - .66 or q.x + .66 if e < 1.3 then o.v = min(o.v, q.v) end end
        end
        if rnd() < dt * .3 then o.lane = rnd(-1, 1) * .55 end
      elseif o.police then
        o.t = o.t - dt o.v = o.v + max(-20 * dt, min(20 * dt, min(LIMIT / KM, d < 2.2 and max(v * 1.12, 16) or v * .8) - o.v))
        o.lane = d > 0 and px or (px > 0 and px - .6 or px + .6) if o.t <= 0 then o.lane = 1.6 o.v = o.v * (1 - dt) if d < -12 or d > 40 then o.gone = true end end
      end
      o.pos = o.pos + o.v * dt
      if o.vx then o.x = o.x + o.vx * dt o.vx = o.vx * (1 - min(1, dt * 5)) end
      o.x = o.x + max(-.8 * dt, min(.8 * dt, (o.lane * (o.rival and 1 or o.police and 1 or .32)) - o.x))
      if not o.rival and not o.police and (d < -14 or d > 190) then traffic(o, plz + 120 + rnd(50)) d = 200 end
      o.hit = max(0, o.hit - dt)
      -- touching you
      local dx, w = o.x - px, o.kind == "van" and .52 or .44
      if abs(d) < .95 and abs(dx) < w and mode == "race" and o.hit == 0 then
        if (burn or boost > .6) and v > o.v + 1.5 then knock(o)
        elseif abs(dx) > w * .62 or abs(v - o.v) < 2.5 then     -- side by side
          local s, m = dx > 0 and 1 or -1, o.kind == "van" and 2.2 or 1      -- both are pushed apart, the heavy one less
          local hit = 1.1 + max(0, vx * s) * .5 vx = -s * hit * (m + .4) / (m + 1) o.vx = s * hit * 2.4 / (m + 1) px = px - s * .05 o.lane = o.rival and o.x + s * .2 or o.lane v = v * .97 o.hit = .3 bump(o, s)
          if o.police then v = v * .88 end
        elseif d > 0 then                                       -- you ran into it: speed is shared by weight, with a little bounce
          local m, dv = o.kind == "van" and 2.2 or 1, v - o.v local w = (v + o.v * m) / (1 + m) v = max(2, w - .3 * dv * m / (1 + m)) o.v = min(LIMIT / KM, w + .3 * dv / (1 + m)) o.pos = plz + 1.05 o.hit = .4 vx = vx - (dx >= 0 and 1 or -1) * .5 pit = -1.4 bump(o, 0) shake = min(.8, .2 + dv * .04) if o.police then earn(-min(earned, 100)) end
        else local w = (v + o.v) / 2 v = min(LIMIT / KM, w * 1.04) o.v = w * .9 o.pos = plz - 1.05 o.hit = .5 bump(o, 0) end
      elseif not o.rival and not o.police and not o.near and d < -.6 and d > -2 and abs(dx) < .72 and v - o.v > 6 and mode == "race" then
        o.near = true stats.miss = stats.miss + 1 earn(25) nitro = min(1, nitro + .05) heat = heat + .5 say("NEAR MISS  $25", WHITE) FX.pass()
      end
    end
  end
  for i = #cars, 1, -1 do if cars[i].gone then table.remove(cars, i) end end
  if heat >= 4 and mode == "race" and f > .6 then heat = -2 cars[#cars + 1] = { police = true, kind = "sedan", pos = plz - 9, x = px > 0 and -.6 or .6, lane = 0, v = v * 1.1, hit = 0, t = 16 } say("POLICE!", 0x5AA0FF) snd(600, 1000, 300, 0, .3) end
  if mode == "race" then place = 1 for i = 1, 5 do if cars[i].pos > plz then place = place + 1 end end end
  for _, o in ipairs(items) do                                  -- things to pick up come back every lap
    local d = (o.pos - plz) % LEN if d > LEN / 2 then d = d - LEN end
    if o.on and abs(d) < .9 and abs(o.x - px) < .34 then o.on = false burst(400, 390, o.nos and CYAN or GOLD, 12) if o.nos then nitro = min(1, nitro + .2) FX.can() else earn(50) say("+ $50", GOLD) FX.coin() end end
    if d < -5 then o.on = true end
  end
  -- the engine. Six gears; the revs climb in each one and drop at every shift. Voices overlap, so the sound never stops
  local G, was = 0, gear for i = 1, 6 do if f * 1.12 > GEAR[i] then G = i end end gear = max(1, min(6, G)) if gear < was and f * 1.12 > GEAR[was] - .03 then gear = was end
  if gear > was and wait <= 0 then cut = .16 if mode == "race" then FX.shift() end end
  local lo = GEAR[gear] * .62 local rev = max(.16, min(1.08, (f * 1.12 - lo) / ((GEAR[gear + 1] or 1.2) - lo)))
  if wait > 0 then rev = .16 + (keyN and .5 or 0) elseif cut > 0 then rev = rev * .8 end
  stats.rev = (stats.rev or .16) + (rev - (stats.rev or .16)) * min(1, dt * 14) engT = engT - dt
  if engT <= 0 and mode == "race" then
    engT = .1 rev = stats.rev local h = (44 + rev * 92) * VOICE[S.car] local on = (brake or cut > 0) and .55 or 1 local w = 1 + (tick % 5 - 2) * .004
    snd(h * w, h * w * 1.02, 205, .14, .2 * on)                -- the firing pulse
    snd(h * .5, h * .51, 205, .32, .2 * on)                    -- the rumble under it
    snd(h * 2.012 / w, h * 2.05, 105, .3, (.03 + .06 * rev) * on)      -- the bright edge at high revs
    if burn then snd(70, 60, 130, .72, .2) end
  end
end

-- 6. DRAWING THE WORLD ----------------------------------------------
local WX, WY, PX, PY, PS = {}, {}, {}, {}, {}                    -- per segment in view: curve offset, height, and where that is on the screen
local buck = {} for i = 0, FAR do buck[i] = {} end
local function level_of(s) return s > .87 and 1 or s > .66 and 2 or s > .5 and 3 or s > .37 and 4 or s > .277 and 5 or s > .2 and 6 or s > .143 and 7 or 8 end
local FILE = { 1, 2, 3, 3, 4, 4, 4, 4 } local CNT, IDX = { 1, 1, 2, 2, 4, 4, 4, 4 }, { 0, 0, 0, 1, 0, 1, 2, 3 }
local function carpic(kind, x, y, s, tint)
  local k, q = level_of(s), SIZE[kind] if kind == "van" and k == 1 then k = 2 end
  if s < .05 then rect(x - 65 * s, y - 80 * s, 130 * s, 80 * s, 0x20242E) return end
  local w, h = q[FILE[k]][1], q[FILE[k]][2] if x + w / 2 < 0 or x - w / 2 > 800 then return end
  if k == 1 then if kind == "sedan" then draw(I.sedan, x - w / 2, y - h + 7) else sprite(I[kind], 3, 1, x - w / 2, y - h + 7) end
  else sprite(I[kind .. FILE[k]], CNT[k], IDX[k], x - w / 2, y - h + 7 * s) end
  if tint then if k == 1 then draw(I.sedan, x - w / 2, y - h + 7, tint, .42) else sprite(I[kind .. FILE[k]], CNT[k], IDX[k], x - w / 2, y - h + 7 * s, tint, .42) end end
end
local function thing(name, x, y, s)                             -- the picture that is closest in size
  local q = SIZE[name] local b, bd = nil, 9 for _, e in ipairs(q) do local d = e[5] > s and e[5] / s or s / e[5] if d < bd then b, bd = e, d end end
  if not b or x + b[1] / 2 < 0 or x - b[1] / 2 > 800 then return end
  sprite(I[b[6]], b[3], b[4], x - b[1] / 2, y - b[2])
end
local function light(x, y, r, c, a) if I.glow then for i = 1, r do draw(I.glow, x - 32, y - 32, c, a) end end end
local AD = { "KITSU", "BRUISER", "NORDEN", "VANTORA", "AURELION" }
local WIN = { [0] = 0xFFD27A, 0x6FE3FF, 0xFF7AC8, 0xFFB06A }
local PAINT = {
  palm = function(o, x, y, s)
    local h, lean = 300 * s * o[3], 22 * s * (o[2] > 0 and -1 or 1) local w = max(2, 15 * s)
    for i = 0, 3 do local q = i / 4 rect(x + lean * q * q - w * (1 - q * .4) / 2, y - h * (q + .25), w * (1 - q * .4), h * .25 + 1, i % 2 == 0 and 0x6E4A34 or 0x7D563C) end
    thing("palm", x + lean, y - h + 58 * min(1, s * 1.6), s * 1.75)
  end,
  pine = function(o, x, y, s) thing("pine", x, y + 2, s * 2.3) end,
  cact = function(o, x, y, s) thing("cact", x, y + 1, s * 2) end,
  rock = function(o, x, y, s) thing("rock", x, y + 2, s * 2.4) end,
  lamp = function(o, x, y, s)
    if x < -90 or x > 890 then return end
    local h, w, d = 470 * s, max(1, 7 * s), o[2] > 0 and -1 or 1 rect(x - w / 2, y - h, w, h, 0x596080) rect(d > 0 and x or x - 90 * s, y - h, 90 * s, w, 0x596080) rect(x + d * 70 * s - 18 * s, y - h, 36 * s, w * 1.5, 0xFFF2C8)
    if s > .12 and s < .8 then light(x + d * 70 * s, y - h + 4, 1, 0xFFD890, .7) end
  end,
  rail = function(o, x, y, s, n)
    if x < -60 or x > 860 or s < .06 then return end
    rect(x - 4 * s, y - 62 * s, 8 * s, 62 * s, 0x9AA3AD) rect(x - 12 * s, y - 70 * s, 24 * s, 16 * s, 0xE6EBF0) if n % 8 < 4 then rect(x - 7 * s, y - 66 * s, 14 * s, 8 * s, RED) end
  end,
  arrow = function(o, x, y, s)
    if x < -60 or x > 860 or s < .05 then return end
    local w, d = 74 * s, o[3] rect(x - 3 * s, y - 60 * s, 6 * s, 60 * s, 0x444A55) rect(x - w / 2, y - 130 * s, w, 74 * s, 0xE8332C) if s > .1 then line(x - 12 * s * d, y - 116 * s, x + 14 * s * d, y - 93 * s, 11 * s, WHITE) line(x + 14 * s * d, y - 93 * s, x - 12 * s * d, y - 70 * s, 11 * s, WHITE) end
  end,
  board = function(o, x, y, s)
    local w, h = 380 * s, 170 * s if x + w / 2 < 0 or x - w / 2 > 800 then return end
    local c = CARS[o[3]].c rect(x - w * .35, y - 150 * s, 10 * s, 150 * s, 0x4A505C) rect(x + w * .33, y - 150 * s, 10 * s, 150 * s, 0x4A505C) rect(x - w / 2, y - 320 * s, w, h, 0x10131C) rect(x - w / 2 + 6 * s, y - 314 * s, w - 12 * s, h - 12 * s, c)
    if s > .11 then local z = 78 * s mid(AD[o[3]], x, y - 320 * s + h * .5, z > 48 and 60 or z, INK) end
  end,
  start = function(o, x, y, s)
    local w, t = 330 * s, 420 * s rect(x - w - 14 * s, y - t, 14 * s, t, 0x2A2F3C) rect(x + w, y - t, 14 * s, t, 0x2A2F3C) rect(x - w - 14 * s, y - t, 2 * w + 28 * s, 84 * s, 0x11151F)
    if s > .05 then local q = (2 * w) / 24 for i = 0, 23 do rect(x - w + i * q, y - t + (i % 2) * 14 * s, q + 1, 14 * s, WHITE) end if s > .14 then mid("TARMAC RUSH", x, y - t + 54 * s, min(60, 62 * s), GOLD) end end
  end,
  gate = function(o, x, y, s, n)                                -- the face of a tunnel, with a hole for the road
    local w, t, c = 390 * s, 400 * s, blend(L.wall, L.fog, min(.8, n / FAR)) local top = y - 760 * s
    rect(0, top, x - w, y - top + 2, c) rect(x + w, top, 800 - x - w, y - top + 2, c) rect(x - w, top, w * 2, y - t - top, c) for i = 0, 2 do rect(0, top + i * 110 * s, 800, 40 * s, i == 0 and tr.look == "alps" and blend(0xF4F8FC, L.fog, min(.8, n / FAR)) or blend(c, i % 2 == 0 and BLACK or WHITE, .1)) end
    rect(x - w - 26 * s, y - t - 26 * s, w * 2 + 52 * s, 26 * s, dim(c, 1.0) == c and blend(c, WHITE, .25) or c) rect(x - w - 26 * s, y - t, 26 * s, t, blend(c, WHITE, .18)) rect(x + w, y - t, 26 * s, t, blend(c, WHITE, .18))
  end,
}
-- a piece of a city wall between two segments: a flat middle and two slanted ends, then the windows
local function wall(o, k, x0, y0, s0, x1, y1, s1, n)
  local X0, X1 = x0 + o[2] * 300 * s0, x1 + o[2] * 300 * s1 local left = o[2] < 0
  if left and X1 < 0 or not left and X1 > 800 then return end
  local t0, t1 = y0 - o[3] * 300 * s0, y1 - o[3] * 300 * s1 local f = min(.8, n / 90)
  local c = blend(({ [0] = 0x2B2752, 0x3A2450, 0x1F3052, 0x33264A })[o[5]], L.fog, f)
  if o[4] then                                                  -- the front, facing you
    local d = 420 * s0 local a, b = left and max(0, X0 - d) or X0, left and X0 or min(800, X0 + d) if b > a then rect(a, t0, b - a, y0 - t0 + 1, dim(c, .72)) rect(a, t0, b - a, max(1, 5 * s0), blend(WIN[o[5]], L.fog, f)) end
  end
  local a, b = min(X0, X1), max(X0, X1) local w = b - a + 1
  rect(a, t1, w, y1 - t1, c)
  if t1 - t0 > 1.5 then tri(X0, t0, X1, t1, X0, t1 + 1, c) end if y0 - y1 > 1.5 then tri(X0, y0, X1, y1, X0, y1 - 1, c) end
  if s1 > .05 and (s1 > .16 or n % 2 == 0) then
    local q, hh, wc = w * .24, 42 * s1, blend(WIN[o[5]], L.fog, f)
    for i = 1, floor(o[3] / .52) do if (o[6] + i * 7) % 5 ~= 0 then local h = (.52 * i - .16) * 300 local u, z = y0 - h * s0, y1 - h * s1 rect(a + q, (u + z) / 2 - hh / 2, w - 2 * q, hh, i == 1 and WHITE or wc, i == 1 and 1 or nil) end end
  end
end
-- the driver's view: hood, dashboard, mirror and a wheel that turns
local function cockpit()
  local c, y = me.c, 338 - pit * 5 + sus * 60 local cx = 400
  rrect(130, y, 540, 56, 28, dim(c, .72)) rrect(178, y + 5, 444, 44, 22, c) rrect(228, y + 8, 344, 10, 5, blend(c, WHITE, .45))        -- the hood
  if S.car == 2 then rect(332, y + 6, 40, 40, 0x14161C) rect(428, y + 6, 40, 40, 0x14161C) elseif S.car > 3 then for i = -1, 1, 2 do rrect(400 + i * 110 - 46, y + 20, 92, 12, 6, dim(c, .4)) end end
  local e = 0x0D1018 tri(-2, 0, 48, 0, -2, 374, e) tri(802, 0, 752, 0, 802, 374, e) rect(0, 0, 800, 7, e)      -- the frame of the windscreen
  rect(0, 368, 800, 20, 0x1B202C) rect(0, 388, 800, 92, 0x12151E) rect(40, 372, 720, 3, 0x343C50) rect(0, 440, 800, 2, dim(c, .7))
  rrect(288, 346, 224, 92, 30, 0x07090E) rrect(292, 350, 216, 84, 27, 0x10151F)                                                    -- instruments
  local r = min(1, stats.rev or 0) for i = 0, 15 do rect(310 + i * 11.4, 359, 9, 10, i / 16 < r and (i > 12 and RED or i > 9 and GOLD or CYAN) or 0x252D3E) end
  mid(floor(v * KM + .5), 396, 391, 40, WHITE) mid("km/h", 462, 391, 12, 0x9AA5BC) mid(gear, 330, 388, 28, GOLD) mid("gear", 330, 407, 12, 0x9AA5BC)
  local a, wy = steer * 1.15 + drift * .3, 526                                                                                     -- the wheel, and two gloves on it
  local function at(q, d) return cx + sin(a + q) * d, wy - math.cos(a + q) * d end
  for i = -1, 1, 2 do local x0, y0 = at(i * 1.6, 14) local x1, y1 = at(i * 1.32, 92) line(x0, y0, x1, y1, 20, 0x2A303E) end
  ring(cx, wy, 106, 19, 0x1E232F) ring(cx, wy, 103, 3, 0x4A5266) circle(cx, wy, 34, 0x262C3A) circle(cx, wy, 22, c)
  local mx, my = at(0, 97) circle(mx, my, 8, c)
  for i = -1, 1, 2 do local gx, gy = at(i * 1.02, 96) line(gx + i * 10, gy + 14, cx + i * 128, 500, 30, 0x242936) circle(gx, gy, 19, 0x343B4B) for k = -1, 1 do local fx, fy = at(i * (1.02 + k * .13), 92) circle(fx, fy, 7, dim(c, .85)) end end
  rrect(296, 44, 208, 52, 18, 0x0A0C12) rrect(301, 49, 198, 42, 14, blend(L.sky[2], L.fog, .5)) rect(306, 72, 188, 18, blend(L.land[1], BLACK, .15))      -- the mirror shows who is behind
  for i = 0, 8 do local w = 14 + i * 13 rect(400 - w / 2, 72 + i * 2, w, 2, L.road[1]) end
  local plz = pos + 1.467 for _, o in ipairs(cars) do local d = plz - o.pos if d > .3 and d < 34 and not o.fly then
    local s = 1 / (1 + d * .28) local x, w, yy = 400 - (o.x - px) * 50 * s, 40 * s, 73 + 16 * s if x - w / 2 > 304 and x + w / 2 < 496 then
      local col = o.police and 0xE9ECEF or o.rival and CARS[(S.car + (o.rival - 1) % 4) % 5 + 1].c or o.tint or 0xD9DDE2 rrect(x - w / 2, yy - w * .5, w, w * .5, w * .15, col) rect(x - w * .33, yy - w * .46, w * .66, w * .16, 0x10151F)
      circle(x - w * .33, yy - w * .16, max(1, w * .08), 0xFFF6D0) circle(x + w * .33, yy - w * .16, max(1, w * .08), 0xFFF6D0) if o.police then rect(x - w * .2, yy - w * .6, w * .4, max(2, w * .1), floor(clock * 8) % 2 == 0 and RED or 0x2F6BFF) end end end end
end
local function mycar()
  local x = CX + (px - camx) * 300 local f, y = v / max(1, stats.top), CARY + (shake > 0 and rnd(-2, 2) * shake * 2 or 0) + sin(clock * 38) * min(1, v / 12) * .7 - sus * 70
  local lean = steer * .75 + vx * .12 + drift * .9 local k = lean > .34 and 3 or lean < -.34 and 1 or 2
  local q, p = SIZE[me.id][1], PTS[S.car][k]
  if abs(drift) > .3 then for i = 1, 5 do circle(x - drift * (20 + i * 9) + rnd(-50, 50), y - 4 - rnd(12), 9 + rnd(12), 0xE8E8EC, .28) end end
  if L.night then rect(x - 120, y - 6, 240, 10, 0x6E86C8, .12) end
  sprite(I[me.id], 3, k - 1, x - q[1] / 2, y - q[2] + 7)
  y = y + 7
  if brake or wait > 0 then for i = 1, 2 do light(x + p[i][1], y + p[i][2], 1, 0xFF2A18, .95) end elseif L.night then for i = 1, 2 do light(x + p[i][1], y + p[i][2], 1, 0xFF2A18, .45) end end
  if burn then for i = 3, 4 do
    local ex, ey, l = x + p[i][1], y + p[i][2], 26 + rnd(16) light(ex, ey + 4, 1, 0x3FB4FF, 1) circle(ex, ey, 9, 0x2F8BFF, .9) tri(ex - 8, ey, ex + 8, ey, ex + rnd(-3, 3), ey + l, 0x49B9FF, .85) circle(ex, ey + 1, 5, 0xE9FBFF) tri(ex - 4, ey, ex + 4, ey, ex, ey + l * .6, WHITE)
  end elseif gear ~= stats.g then stats.g = gear stats.pop = 4 end
  if (stats.pop or 0) > 0 and not burn then stats.pop = stats.pop - 1 for i = 3, 4 do circle(x + p[i][1], y + p[i][2], 4 + rnd(4), 0xFFA23A, .9) end end
end
local function world(dt)
  if fresh or repaint then backdrop(L) grab() fresh = false repaint = nil else paste() end
  local pov = S.view == 1 local CAMH, back = pov and .5 or CAMH, pov and .42 or nil YB = pov and 372 or 480 CX = 400 - vx * (pov and 26 or 7)
  local fov = 440 - boost * (pov and 60 or 92) local hy = HOR + pit * (pov and 5 or 2) + sus * (pov and 90 or 0) + (shake > 0 and rnd(-3, 3) * shake or 0) local zc = back or fov / 300 local NEAR = fov * CAMH / (YB - HOR + 8)
  -- far hills or houses slide sideways in the curves
  local pic, ph = tr.look == "alps" and I.alps or tr.look == "dune" and I.mesa or I.city, tr.look == "dune" and 54 or 66
  local o = floor(bgx + camx * 6 + 400 - CX) % 400 for x = -o, 799, 400 do draw(pic, x, hy - ph + 5, tr.look == "coast" and 0x8A3F78 or -1, tr.look == "coast" and .75 or 1) end
  -- where every segment is on the screen
  local camx = pov and px or camx local cam = pos + 1.467 - zc local base = floor(cam + NEAR) local fr = cam + NEAR - base
  local plz = floor(pos + 1.467) local pf = pos + 1.467 - plz local gy = Y[plz % LEN] + ((Y[(plz + 1) % LEN]) - Y[plz % LEN]) * pf
  local c = C[base % LEN] local x, dx = c * (1 - fr) ^ 2 / 2, c * (1 - fr)
  WX[0] = 0 WY[0] = gy + CAMH - (Y[base % LEN] + (Y[(base + 1) % LEN] - Y[base % LEN]) * fr) local s = fov / NEAR PX[0], PY[0], PS[0] = CX - camx * s, hy + WY[0] * s, s / 300
  for n = 1, FAR do
    local i = (base + n) % LEN s = fov / (NEAR + n - fr)
    WX[n], WY[n] = x, gy + CAMH - Y[i] PX[n], PY[n], PS[n] = CX + (x - camx) * s, hy + WY[n] * s, s / 300
    x = x + dx + C[i] / 2 dx = dx + C[i]
  end
  for _, o in ipairs(cars) do local n = floor(o.pos - cam - NEAR + fr) if n >= 0 and n < FAR and o.pos - cam > (pov and .9 or 1.05) then local b = buck[n] b[#b + 1] = o end end
  for _, o in ipairs(items) do if o.on then local d = (o.pos - cam) % LEN local n = floor(d - NEAR + fr) if n >= 0 and n < 70 then local b = buck[n] b[#b + 1] = o end end end
  -- from far to near, so hills hide what is behind them
  local done, KG, KR, KM_, KS, KT = false, K.g, K.r, K.m, K.s, K.t
  for k = #LOD - 1, 1, -1 do
    local n, m = LOD[k], LOD[k + 1] local i = base + n local b = (i // 3) % 2 + 1 local ti = T[i % LEN]
    local y0, y1 = floor(PY[n] + .5), floor(PY[m] + .5) if y0 > YB or k == 1 then y0 = YB end
    if y1 < y0 then
      local h = PY[n] - PY[m] local gc, rc, mc, lc = KG[b][k], KR[b][k], KM_[b][k], (i // 3) % 4 < 2 and K.l[k] if ti then gc = KT[b][k] end
      local sea = KS[b][k] local ex, es = (PX[n] - PX[m]) / h, (PS[n] - PS[m]) / h * 300 local y = max(y1, 0)
      while y < y0 do
        local st = y < 236 and 1 or 2 if y + st > y0 then st = y0 - y end
        local q = y + st * .5 - PY[m] if q < 0 then q = 0 end local cx, w = PX[m] + ex * q, PS[m] * 300 + es * q
        local l, r, e = cx - w, cx + w, w * .07
        if l - e > 0 then local a = 0 if sea and not ti then a = cx - w * 2.7 if a > 0 then rect(0, y, a, st, sea) else a = 0 end end rect(a, y, l - e - a, st, gc) end
        if r + e < 800 then rect(r + e, y, 800 - r - e, st, gc) end
        if l > 0 then rect(l - e, y, e + 1, st, mc) else l = 0 end if r < 800 then rect(r, y, e + 1, st, mc) else r = 800 end
        rect(l, y, r - l, st, rc)
        if y > 230 then local z = ex * st - es * st * 1.07 if z < 0 then z = -z end if z > 1 then rect(cx - w - e - z, y, z, st, mc, .4) end z = ex * st + es * st * 1.07 if z < 0 then z = -z end if z > 1 then rect(cx + w + e, y, z, st, mc, .4) end end
        if lc and w > 14 then local t = w * .024 if t < 1 then t = 1 end rect(cx - w * .333 - t / 2, y, t, st, lc) rect(cx + w * .333 - t / 2, y, t, st, lc) end
        y = y + st
      end
    end
    if ti then                                                   -- the inside of a tunnel, ring by ring
      local s0, s1, X0, X1 = PS[n] * 300, PS[m] * 300, PX[n], PX[m] local tc = KT[(i // 3) % 2 + 1][k]
      local a0, a1, t0, t1 = X0 - 1.3 * s0, X1 - 1.3 * s1, PY[n] - 1.33 * s0, PY[m] - 1.33 * s1 local b0, b1 = X0 + 1.3 * s0, X1 + 1.3 * s1
      if a1 > 0 then rect(a0, t0, a1 - a0 + 1, PY[m] - t0, tc) if y0 - PY[m] > 2 then tri(a0, PY[n], a1, PY[m], a0, PY[m] - 1, tc) end end
      if b1 < 800 then rect(b1, t0, b0 - b1 + 1, PY[m] - t0, tc) if y0 - PY[m] > 2 then tri(b0, PY[n], b1, PY[m], b0, PY[m] - 1, tc) end end
      if t1 > 0 then rect(a1, max(0, t0), b1 - a1, t1 - max(0, t0) + 1, dim(tc, .8)) end
      if k == 1 then if a0 > 0 then rect(0, 0, a0 + 1, 480, tc) end if b0 < 800 then rect(b0, 0, 800 - b0, 480, tc) end if t0 > 0 then rect(0, 0, 800, t0 + 1, dim(tc, .8)) end end
      if n < 40 then local lc, z0, z1 = L.night and 0x23D8FF or 0xFFC46B, .52 * s0, .52 * s1 if a1 > 0 then line(max(-300, a0), PY[n] - z0, a1, PY[m] - z1, max(1, .028 * s1), lc) end if b1 < 800 then line(min(1100, b0), PY[n] - z0, b1, PY[m] - z1, max(1, .028 * s1), L.night and 0xFF3FA4 or lc) end end
      if i % 6 < 2 then local lw = .13 * s1 if a1 > 0 then rect(a1 - lw * .6, PY[m] - .95 * s1, lw, max(1, .1 * s1), 0xFFF3D0) end if b1 < 800 then rect(b1 - lw * .4, PY[m] - .95 * s1, lw, max(1, .1 * s1), 0xFFF3D0) end if t1 > 0 then rect(X1 - .4 * s1, t1 - max(1, .09 * s1), .8 * s1, max(1, .1 * s1), 0xFFF3D0) end end
    end
    for j = m - 1, n, -1 do
      local ob = OB[(base + j) % LEN]
      if ob and j > 0 then local X, Yy, s = PX[j], PY[j], PS[j] for q = 1, #ob do local o = ob[q] if o[1] == "wall" then if n < 44 or o[4] then wall(o, k, X, Yy, s, PX[min(FAR, j + 1)], PY[min(FAR, j + 1)], PS[min(FAR, j + 1)], j) end elseif s > .025 and (j > 1 or o[1] ~= "gate") then PAINT[o[1]](o, X + o[2] * 300 * s, Yy, s, j) end end end
      if not pov and not done and NEAR + j - fr <= zc then done = true mycar() end
      local bk = buck[j]
      if #bk > 0 then
        if #bk > 1 then table.sort(bk, function(a, b) return a.pos % LEN > b.pos % LEN end) end
        for q = 1, #bk do local o = bk[q] bk[q] = nil
          local z = o.kind and o.pos - cam or (o.pos - cam) % LEN local t = z - NEAR + fr - j local sc = fov / z local s = sc / 300
          local X = CX + (WX[j] + (WX[j + 1] - WX[j]) * t + o.x - camx) * sc local Yy = hy + (WY[j] + (WY[j + 1] - WY[j]) * t) * sc
          if o.kind then
            if o.fly then carpic(o.kind, X, Yy - o.fly * 150 * s, s, o.tint) if s > .2 then for i = 1, 3 do circle(X + rnd(-40, 40) * s, Yy - o.fly * 150 * s - rnd(60) * s, rnd(8, 20) * s, i == 1 and 0xFF8A2A or 0x3A3A40, .6) end end
            else
              carpic(o.kind, X, Yy, s, o.tint)
              if o.police and s > .1 then local w = 34 * s local f = floor(clock * 8) % 2 == 0 rect(X - w, Yy - 112 * s, w, 9 * s, f and 0x2F6BFF or 0x122A66) rect(X, Yy - 112 * s, w, 9 * s, f and 0x661212 or RED) light(X + (f and -w / 2 or w / 2), Yy - 108 * s, 1, f and 0x2F6BFF or RED, .9) end
              if o.rival and s > .13 and s < .7 then local w = 15 * s + 9 rrect(X - w, Yy - 150 * s - 18, w * 2, 18, 6, BLACK, .5) mid(NAMES[o.rival], X, Yy - 150 * s - 9, 12, WHITE) end
            end
          elseif X > -40 and X < 840 then
            local h = Yy - (46 + sin(clock * 5 + o.pos) * 6) * s
            if o.nos then rect(X - 22 * s, Yy - 3 * s, 44 * s, 4 * s, BLACK, .3) rrect(X - 17 * s, h - 34 * s, 34 * s, 62 * s, 12 * s, 0x1689E8) rrect(X - 12 * s, h - 28 * s, 8 * s, 48 * s, 4 * s, 0x9BE2FF) rect(X - 8 * s, h - 44 * s, 16 * s, 11 * s, 0xDDE6EE) if s > .3 then mid("N", X + 4 * s, h, 28 * s, WHITE) end
            else circle(X, h, 26 * s, 0xC98A10) circle(X, h, 21 * s, GOLD) if s > .25 then mid("$", X, h, 34 * s, 0x7A4E00) end end
          end
        end
      end
    end
  end
  if pov then cockpit() elseif not done then mycar() end
end
local function hud(dt)
  if boost > .15 or v > 27 then                                 -- streaks of wind
    local a = max(boost, .4) for i = 1, 7 do local g = (clock * 2.6 + i * .37) % 1 local s = i % 2 == 0 and 1 or -1 local d = 170 + g * 300 local y = 60 + (i * 97) % 250 local e = (y - 200) * g * .6 rect(400 + s * d - (s < 0 and 70 * g or 0), y + e, 70 * g + 6, 2, WHITE, .35 * a) end
  end
  if shake > .35 then local a = (shake - .3) * .5 rect(0, 0, 14, 480, RED, a) rect(786, 0, 14, 480, RED, a) end
  -- place and lap
  rrect(92, 14, 168, 62, 16, PANEL, .62) text(place, 108, 17, 48, place == 1 and GOLD or WHITE) text("/6", 108 + textw(place, 48) + 3, 34, 25, 0xAEB8CE) text("LAP " .. lap .. "/" .. tr.laps, 184, 22, 17, 0xAEB8CE) text(("%d:%04.1f"):format(clock // 60, clock % 60), 184, 44, 17, WHITE)
  -- the way to the finish, with everybody on it
  local all = LEN * tr.laps rrect(290, 24, 220, 8, 4, PANEL, .6) for i = 1, 5 do circle(290 + 220 * max(0, min(1, cars[i].pos / all)), 28, 5, CARS[(S.car + (i - 1) % 4) % 5 + 1].c) end circle(290 + 220 * min(1, pos / all), 28, 8, WHITE) circle(290 + 220 * min(1, pos / all), 28, 5, RED)
  if S.view == 0 then text("$" .. earned, 400, 40, 20, GOLD, "center") else text("$" .. earned, 784, 20, 25, GOLD, "right") end
  rrect(528, 14, 88, 34, 17, PANEL, .62) mid(S.view == 1 and "DRIVER" or "CHASE", 572, 31, 15, WHITE)      -- tap to change the view
  -- speed
  if S.view == 0 then
  local cx, cy, f = 716, 84, min(1.2, v * KM / LIMIT * 1.2) circle(cx, cy, 70, PANEL, .62)
  for i = 0, 20 do local a = pi * (.8 + 1.4 * i / 20) local c, s = math.cos(a), sin(a) local lit = i / 20 <= f / 1.2 line(cx + c * 58, cy + s * 58, cx + c * (i % 5 == 0 and 47 or 51), cy + s * (i % 5 == 0 and 47 or 51), 3, lit and (i > 17 and RED or i > 14 and GOLD or CYAN) or 0x3B4560) end
  mid(floor(v * KM + .5), cx, cy - 2, 40, WHITE) mid("km/h", cx, cy + 25, 12, 0xAEB8CE) mid(gear, cx, cy + 48, 20, GOLD)
  end
  -- buttons
  if S.wheel == 1 then
    rrect(30, 372, 250, 56, 28, PANEL, .45) for i = 0, 2 do line(68 + i * 14, 390, 58 + i * 14, 400, 4, WHITE, .5) line(58 + i * 14, 400, 68 + i * 14, 410, 4, WHITE, .5) line(242 - i * 14, 390, 252 - i * 14, 400, 4, WHITE, .5) line(252 - i * 14, 400, 242 - i * 14, 410, 4, WHITE, .5) end circle(155 + steer * 88, 400, 34, WHITE, .85) circle(155 + steer * 88, 400, 27, 0x2A3247)
  else for i, b in ipairs { BL, BR } do local d, p = i == 1 and -1 or 1, (i == 1 and want < 0) or (i == 2 and want > 0) circle(b[1], b[2], b[3], p and WHITE or PANEL, p and .55 or .45) ring(b[1], b[2], b[3], 3, WHITE, .55) line(b[1] - d * 11, b[2] - 25, b[1] + d * 14, b[2], 10, p and INK or WHITE) line(b[1] + d * 14, b[2], b[1] - d * 11, b[2] + 25, 10, p and INK or WHITE) end end
  local b = BB circle(b[1], b[2], b[3], brake and RED or PANEL, brake and .8 or .45) ring(b[1], b[2], b[3], 3, 0xFF7A6E, .8) mid("BRAKE", b[1], b[2] - 7, 15, WHITE) mid("DRIFT", b[1], b[2] + 11, 12, 0xFFC4BE)
  b = BN circle(b[1], b[2], b[3], burn and 0x1E8CFF or PANEL, burn and .8 or .5) local n = floor(nitro * 28 + .5)
  for i = 0, 27 do local a = -pi / 2 + i / 28 * 2 * pi if i < n then circle(b[1] + math.cos(a) * 59, b[2] + sin(a) * 59, 5, nitro > .99 and GOLD or CYAN) end end
  mid("N", b[1] - 13, b[2] - 6, 48, nitro > .12 and WHITE or 0x7A869E) mid("O", b[1] + 15, b[2] - 3, 28, nitro > .12 and WHITE or 0x7A869E) mid("2", b[1] + 31, b[2] + 7, 15, nitro > .12 and WHITE or 0x7A869E) mid("NITRO", b[1], b[2] + 30, 15, CYAN)
  for i = #msg, 1, -1 do local m = msg[i] m[3] = m[3] - dt if m[3] <= 0 then table.remove(msg, i) else local a = min(1, m[3] * 3) local y = i == 1 and 112 or 124 + (i - 1) * 27 if S.view == 1 then y = y + 14 end text(m[1], 402, y + 2, i == 1 and 33 or 22, BLACK, "center", a * .5) text(m[1], 400, y, i == 1 and 33 or 22, m[2], "center", a) end end
  for _, o in ipairs(cars) do if o.police and o.pos < pos + .8 and o.pos > pos - 14 and not o.fly then local x = max(300, min(500, 400 + (o.x - camx) * 260)) local f = floor(clock * 8) % 2 == 0 tri(x - 18, 476, x + 18, 476, x, 452, f and RED or 0x3F7BFF) end end
  if wait > 0 then rrect(290, 130, 220, 74, 37, PANEL, .8) for i = 1, 3 do circle(334 + (i - 1) * 66, 167, 24, wait < 3.6 - i * .9 and RED or 0x2A3247) end elseif clock < .9 then rrect(290, 130, 220, 74, 37, PANEL, .8) for i = 1, 3 do circle(334 + (i - 1) * 66, 167, 24, GRN) end end
end

-- 7. MENUS ----------------------------------------------------------
local look, page, ask = 1, 0, 0
local function room()                                          -- the garage, painted once
  grad(0, 0, 800, 300, 0x0C1024, 0x232B4C) grad(0, 300, 800, 180, 0x141932, 0x060812)
  for i = 0, 9 do rect(i * 90 - 10, 0, 2, 300, 0x323C64, .5) end rect(0, 298, 800, 3, 0x3E4A78)
  for i = 0, 2 do local x = 90 + i * 150 rect(x, 86, 110, 7, 0xF2F6FF) for j = 1, 4 do rect(x - j * 5, 93, 110 + j * 10, 5 * j, 0xC8D6FF, .04) end end
  for i = 5, 1, -1 do rrect(250 - i * 38, 356 - i * 9, i * 76, i * 18, i * 9, blend(0x1A2140, CARS[look].c, .34 - i * .05)) end
end
local function cash() local s = "$" .. S.cash local w = textw(s, 25) + 34 rrect(788 - w, 16, w, 46, 23, 0x1C2442) mid(s, 788 - w / 2, 39, 25, GOLD) end
local function bar(x, y, name, val, more, c) text(name, x, y, 15, 0x9AA5BC) rrect(x + 70, y + 5, 170, 9, 4, 0x2A3353) if more > val then rrect(x + 70, y + 5, 170 * min(1, more), 9, 4, WHITE, .35) end rrect(x + 70, y + 5, 170 * min(1, val), 9, 4, c) end
local function key(x, y, w, h, s, c, tc, size) local r = button(x, y, w, h, s, c, tc, size, 16) if r then click() end return r end
local function go(m) mode = m fresh = true P.sx = -99 end
local MENU = {
  title = function()
    if fresh then
      backdrop(LOOK.city) for x = 0, 799, 400 do draw(I.city, x, 176) end grad(0, 240, 800, 240, 0x2B1D4E, 0x0A0818)
      for i = 0, 11 do local a, b = 400 + (i - 5.5) * 26, 400 + (i - 5.5) * 210 line(a, 242, b, 480, 2, 0xFF3FA4, .35) end for i = 0, 7 do rect(0, 242 + i * i * 4.6, 800, 2, 0xFF3FA4, .3) end
      for i = 4, 1, -1 do rrect(400 - i * 60, 396 - i * 5, i * 120, i * 12, i * 6, 0x05040E, .35) end
      fresh = false grab()
    else paste() end
    local t = now() / 1000 sprite(I.vantora, 3, 0, 72, 292) sprite(I.norden, 3, 2, 574, 292) sprite(I.aurelion, 3, 1, 315, 308)
    text("TARMAC", 404, 66, 60, 0x140A2C, "center") text("TARMAC", 400, 62, 60, WHITE, "center") text("RUSH", 404, 122, 60, 0x140A2C, "center") text("RUSH", 400, 118, 60, GOLD, "center")
    for i = 0, 4 do rect(210 - i * 26, 142 + i * 9, 80 - i * 8, 4, i % 2 == 0 and 0xFF3FA4 or CYAN) rect(510 + i * 34, 142 + i * 9, 80 - i * 8, 4, i % 2 == 0 and 0xFF3FA4 or CYAN) end
    if key(290, 218, 220, 66, "PLAY", GOLD, INK, 33) then look = S.car go("garage") end
    if key(24, 424, 190, 44, S.wheel == 1 and "Steer: slide" or "Steer: arrows", 0x1C2442, WHITE, 17) then S.wheel = 1 - S.wheel store() end
    if key(305, 424, 190, 44, S.view == 1 and "View: driver" or "View: chase", 0x1C2442, WHITE, 17) then S.view = 1 - S.view store() end
    if key(586, 424, 190, 44, S.sound == 1 and "Sound: on" or "Sound: off", 0x1C2442, WHITE, 17) then S.sound = 1 - S.sound store() end
  end,
  garage = function(dt)
    if fresh then room() fresh = false grab() else paste() end
    local c = CARS[look] local own = S.own[look] == 1 ask = max(0, ask - dt)
    text("GARAGE", 96, 24, 28, WHITE) cash()
    text(c.make, 40, 118, 40, WHITE) text(c.name, 42, 164, 22, c.c) rrect(396, 124, 44, 44, 12, c.c) mid(c.class, 418, 146, 28, INK)
    local h = HERO[look] draw(I[c.id .. "H"], 250 - h[1] / 2, 366 - h[2])
    if not own then rrect(170, 376, 160, 34, 17, 0x0B1020, .8) mid("$" .. c.price, 250, 393, 22, S.cash >= c.price and GOLD or COR) end
    if key(20, 262, 58, 70, "<", 0x1C2442, WHITE, 33) then look = (look - 2) % 5 + 1 go("garage") end if key(422, 262, 58, 70, ">", 0x1C2442, WHITE, 33) then look = look % 5 + 1 go("garage") end
    for i = 1, 5 do circle(210 + (i - 1) * 20, 432, i == look and 6 or 4, i == look and CARS[i].c or 0x465078) end
    rrect(500, 78, 280, 300, 22, 0x141A34)
    local e, g, n = level(look, 1), level(look, 2), level(look, 3)
    text(floor(c.top * (1 + e * .013)) .. " km/h", 520, 88, 25, WHITE) text("top speed", 766, 94, 15, 0x9AA5BC, "right")
    bar(520, 126, "Speed", (c.top * (1 + e * .013) - 120) / 80, (c.top * (1 + min(3, e + 1) * .013) - 120) / 80, c.c) bar(520, 148, "Launch", c.acc * (1 + e * .07) / 1.9, 0, c.c) bar(520, 170, "Grip", c.grip * (1 + g * .07) / 1.65, 0, c.c) bar(520, 192, "Nitro", c.nos * (1 + n * .12) / 2, 0, c.c)
    for i, u in ipairs(UPS) do
      local y, l = 222 + (i - 1) * 50, level(look, i) local cost = floor(u[2] * (1 + l * 1.4) * (1 + look * .35) / 100 + .5) * 100
      text(u[1], 520, y + 2, 17, own and WHITE or 0x6A7698) for j = 1, 3 do rrect(520 + (j - 1) * 24, y + 26, 20, 6, 3, j <= l and c.c or 0x2A3353) end
      if l >= 3 then mid("MAX", 715, y + 19, 17, GRN) elseif own then local can = S.cash >= cost if key(654, y, 114, 38, "$" .. cost, can and GOLD or 0x2A3353, can and INK or 0x8C97B4, 17) then if can then S.cash = S.cash - cost S.up[(look - 1) * 3 + i] = l + 1 store() snd(400, 900, 200, .1, .3) end end end
    end
    if own then if key(500, 392, 280, 68, "RACE", GOLD, INK, 33) then S.car = look store() go("track") end
    elseif S.cash >= c.price then if key(500, 392, 280, 68, ask > 0 and "Sure? Tap again" or "BUY  $" .. c.price, GRN, WHITE, 25) then if ask > 0 then ask = 0 S.cash = S.cash - c.price S.own[look] = 1 S.car = look store() snd(523, 1046, 400, 0, .3) go("garage") else ask = 3 end end
    else rrect(500, 392, 280, 68, 16, 0x1C2442) mid("Need $" .. (c.price - S.cash) .. " more", 640, 426, 22, 0x9AA5BC) end
  end,
  track = function()
    if fresh then
      grad(0, 0, 800, 480, 0x131936, 0x070914)
      for i, t in ipairs(TRACKS) do                              -- four small landscapes
        local x, y, l = 20 + (i - 1) % 2 * 386, 84 + (i - 1) // 2 * 156, LOOK[t.look]
        rrect(x - 4, y - 4, 382, 150, 18, i == S.track and GOLD or 0x2A3353) grad(x, y, 374, 60, l.sky[1], l.sky[2]) grad(x, y + 60, 374, 30, l.sky[2], l.sky[3]) grad(x, y + 90, 374, 52, l.land[1], l.land[2]) circle(x + 300, y + 30, 13, l.night and 0xF1F4FF or 0xFFF3C8)
        for j = 0, 13 do local h = 14 + (j * 29 + i * 17) % 26 if t.look == "alps" then tri(x + j * 26, y + 91, x + j * 26 + 18, y + 91 - h * 1.2, x + j * 26 + 36, y + 91, 0x7F9CC4) elseif t.look ~= "coast" then rect(x + j * 26 + 2, y + 91 - h, 22, h, t.look == "city" and 0x1D1842 or 0xB4603F) end end
        for j = 0, 51 do local w = 6 + j * 1.9 rect(x + 270 - (1 - j / 51) ^ 2 * 40 - w / 2, y + 90 + j, w, 1, l.road[1]) if j // 6 % 2 == 0 then rect(x + 270 - (1 - j / 51) ^ 2 * 40 - 1, y + 90 + j, 1 + j // 20, 1, l.line) end end
        for j = 1, 24 do rect(x + (j - 1) * 9, y, 9, 142, 0x070914, .55 - j * .022) end
        if i > S.open then rect(x, y, 374, 142, 0x070914, .72) end
      end fresh = false grab()
    else paste() end
    text("CHOOSE A RACE", 96, 24, 28, WHITE) cash()
    for i, t in ipairs(TRACKS) do local x, y, no = 20 + (i - 1) % 2 * 386, 84 + (i - 1) // 2 * 156, i > S.open
      text(t.name, x + 14, y + 10, 25, no and 0x8C97B4 or WHITE) text(no and "Finish top 3 in " .. TRACKS[i - 1].name or t.sub, x + 14, y + 42, 15, 0xC8D0E4) 
      if not no then text("1st: $" .. t.pay, x + 14, y + 88, 17, GOLD) text(S.best[i] > 0 and ("Best %d:%05.2f"):format(S.best[i] // 6000, S.best[i] / 100 % 60) or t.laps .. " laps, 5 rivals", x + 14, y + 112, 15, WHITE) end
      if P.rel and inside(P.x, P.y, x, y, 374, 142) and inside(P.sx, P.sy, x, y, 374, 142) then if no then snd(200, 150, 120, 0, .2) elseif S.track ~= i then S.track = i click() go("track") return end end
    end
    if key(250, 404, 300, 62, "START ENGINE", GOLD, INK, 28) then store() newrace() end
  end,
}
local ORD = { "1st", "2nd", "3rd", "4th", "5th", "6th" }
local function done(dt)
  over = min(1, over + dt * 3) local e = 1 - (1 - over) ^ 3 local y = 40 + (1 - e) * 60
  rrect(170, y, 460, 400, 28, 0x141A34, .3 + .7 * e) if over < .6 then return end
  mid(ORD[stats.place], 400, y + 44, 60, stats.place == 1 and GOLD or WHITE) mid(stats.place == 1 and "You own this road" or stats.place <= 3 and "On the podium" or "Top 3 opens the next race", 400, y + 88, 20, 0x9AA5BC)
  local function row(i, a, b, c) local q = y + 112 + i * 31 text(a, 210, q, 20, 0xC8D0E4) text(b, 590, q, 20, c or WHITE, "right") end
  row(0, stats.new and "Time, new best" or "Time", ("%d:%05.2f"):format(clock // 60, clock % 60), stats.new and GRN) row(1, "Prize", "$" .. stats.prize, GOLD) row(2, "Takedowns, near misses, pickups", "$" .. earned, GOLD) row(3, "Takedowns / near misses", stats.take .. " / " .. stats.miss)
  if stats.open then rrect(200, y + 246, 400, 40, 14, GRN) mid("New race open: " .. stats.open, 400, y + 266, 20, WHITE) else mid("You have $" .. S.cash, 400, y + 266, 22, WHITE) end
  if key(196, y + 310, 196, 62, "Garage", 0x2A3353, WHITE, 25) then look = S.car go("garage") elseif key(408, y + 310, 196, 62, stats.open and "Next race" or "Race again", GOLD, INK, 25) then if stats.open then S.track = S.open end newrace() end
end

-- 8. WHAT HANDS OS CALLS --------------------------------------------
function Start() restore() look = S.car end
function Back()
  if mode == "race" then mode = "pause" return true elseif mode == "pause" or mode == "done" then go("track") return true elseif mode == "track" then go("garage") return true elseif mode == "garage" then go("title") return true end
  return false
end
function Down(x, y) if mode == "race" and x > 514 and x < 632 and y < 66 then S.view = 1 - S.view click() end end
function Frame(dt)
  if mode == "load" then                                       -- two pictures at a time, so the screen never freezes
    for i = 1, 2 do local n = NAMES_P[loaded + 1] if n then I[n] = image(n .. ".png") loaded = loaded + 1 end end
    cls(0x0A0818) text("TARMAC RUSH", 400, 180, 48, WHITE, "center") rrect(250, 270, 300, 10, 5, 0x2A3353) rrect(250, 270, max(10, 300 * loaded / #NAMES_P), 10, 5, GOLD) if loaded == #NAMES_P then go("title") end return
  end
  tick = tick + 1 sounds(dt)
  if MENU[mode] then MENU[mode](dt) sparks(dt) return end
  if mode == "race" then hands()
    local n = dt > .04 and 2 or 1 for i = 1, n do if mode == "race" then drive(dt / n) end end
  elseif mode == "done" and over < .5 then want, brake, burn = 0, false, false px = px * (1 - dt) drive(dt) end
  if still == mode then paste() if mode == "done" then done(dt) else paused() end sparks(dt) return end      -- behind a card the picture stands still
  still = nil world(dt)
  if mode ~= "done" then hud(mode == "race" and dt or 0) end
  sparks(dt)
  if mode == "done" then over = over + dt rect(0, 0, 800, 480, 0x05070C, min(.6, over * 1.2)) if over >= .5 then over = 0 still = mode grab() end end
  if mode == "pause" then rect(0, 0, 800, 480, 0x05070C, .6) still = mode grab() paused() end
end
paused = function()
    rrect(250, 90, 300, 300, 28, 0x141A34) mid("Paused", 400, 132, 33, WHITE)
    if key(285, 170, 230, 58, "Go on", GOLD, INK, 25) then mode = "race" keyN = true repaint = true elseif key(285, 240, 230, 58, "Start over", 0x2A3353, WHITE, 25) then newrace() elseif key(285, 310, 230, 58, "Leave race", 0x2A3353, WHITE, 25) then go("track") end
end
