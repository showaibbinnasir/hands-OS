-- TOP CORNER. Six-a-side football for hands OS.
-- Touch anywhere on the left half: a joystick appears there and moves your player.
-- Buttons: PASS, SHOOT, BOOST with the ball. SWITCH, TACKLE, BOOST without it.
-- Tap a team-mate: pass. Tap the goal, or flick: shoot. Without the ball, tap: slide in.
-- The screen is 800 x 480. Everything used here is in GUIDE.md.

-- 1. YOUR NUMBERS ---------------------------------------------------
-- the easiest things to change
local HALF = 70                      -- seconds in one half
local RUN = 7.6                      -- how fast everybody runs
local SHOT = 27                      -- how hard a shot is
local LEVELS = {                     -- run: speed, steal: tackling, miss: bad aim, save: how quick the keeper is
  { n = "Easy",   run = .88, steal = 1.2, slide = .5, boost = .05,  miss = 1.5, save = .68 },
  { n = "Normal", run = .94, steal = 1.7, slide = .7,  boost = .12, miss = 1.05, save = .85 },
  { n = "Hard",   run = .97, steal = 2.0, slide = .8,  boost = .16, miss = .95, save = .92 },
}
-- name, short name, shirt, stripes (or nil), shorts, socks, second shirt when both look alike
local TEAMS = {
  { "Bangladesh", "BAN", 0x045A3C, nil,      0xD8344A, 0x045A3C, 0xD8344A },
  { "Argentina",  "ARG", 0xFFFFFF, 0x74B9E8, 0x20242E, 0xFFFFFF, 0x3A4B8C },
  { "Brazil",     "BRA", 0xFFD52E, nil,      0x2B5FC4, 0xFFFFFF, 0x2B5FC4 },
  { "Germany",    "GER", 0xF6F6F4, nil,      0x20242E, 0xF6F6F4, 0x2C3038 },
  { "France",     "FRA", 0x2B3F94, nil,      0xF6F6F4, 0xD8344A, 0xF6F6F4 },
  { "Japan",      "JPN", 0x2F55C8, nil,      0xF6F6F4, 0x2F55C8, 0xF6F6F4 },
  { "Nigeria",    "NGA", 0x2FB56A, 0xF6F6F4, 0xF6F6F4, 0x2FB56A, 0xF6F6F4 },
  { "England",    "ENG", 0xF6F6F4, nil,      0x26305E, 0xF6F6F4, 0xD8344A },
}
-- the players of every country, keeper first. Made-up people: write any names you like here
local NAMES = {
  { "Anik Sarker", "Rafid Talukder", "Tanvir Kabir", "Shuvo Mondal", "Nayeem Bhuiyan", "Imran Sikder" },
  { "Bruno Salvatierra", "Ivan Quiroga", "Nahuel Ferreyra", "Tomas Bustamante", "Ramiro Ledesma", "Ciro Villalba" },
  { "Otavio Brandao", "Caio Sampaio", "Renan Queiroz", "Davi Nogueira", "Igor Valadares", "Luan Peixoto" },
  { "Henrik Vossberg", "Malte Lindner", "Jannik Ostertag", "Till Brenneke", "Falk Reinders", "Moritz Hagedorn" },
  { "Bastien Carpentier", "Loic Marchandeau", "Yanis Delorme", "Remi Fontanel", "Theo Garrigue", "Mathis Vautrin" },
  { "Haruki Mizuno", "Sota Kurihara", "Ren Fujisawa", "Daichi Okabe", "Yuto Shirakawa", "Kaito Narumi" },
  { "Chidi Okonjo", "Emeka Nwadike", "Tunde Adeleke", "Sola Bankole", "Obinna Ezeudu", "Kunle Fashola" },
  { "Harvey Thornbury", "Callum Ashdown", "Ollie Whitcombe", "Dan Hartnell", "Toby Fairclough", "Alfie Marsden" },
}
local NUMBERS = { 1, 4, 5, 8, 9, 10 }
local BOOST, FULL = 1.4, 2.4         -- the booster: how much faster, and how many seconds a full one lasts
local ROUNDS = { "Quarter-final", "Semi-final", "Final" }

-- 2. THE PITCH AND THE CAMERA ---------------------------------------
-- x runs from goal to goal (-34 to 34), z from the near line (-20) to the far line (20), h is height
local PX, PZ, GW, GH = 34, 20, 4.1, 3.3
local D, F, H, HZ = 60, 1080, 21.48, -125
local BIG = 1.24                     -- how big the players are drawn
local cx = 0                         -- where the camera looks
local WHITE, DARK = 0xFFFFFF, 0x10192B
local G1, G2, G3 = 0x3C9A48, 0x46A852, 0x2F8040
if NIGHT then G1, G2, G3 = 0x237A40, 0x2A8849, 0x1A6233 end
local SKIN = { 0xF2C79B, 0xC98B5A, 0x8E5A38, 0xE0AC7E, 0x6E452C, 0xF6D3AE }
local HAIR = { 0x2A1C16, 0x16161C, 0x5A3820, 0x1E1614, 0x101014, 0x8A5A2C }

local function pr(x, z, h)           -- a place on the pitch -> the screen, and how big things are there
  local s = F / (z + D)
  return 400 + (x - cx) * s, HZ + (H - (h or 0)) * s, s
end
local function un(sx, sy)            -- a place on the screen -> the grass
  local s = max(sy - HZ, 270) / H
  return cx + (sx - 400) / s, F / s - D
end
local function clamp(v, a, b) return v < a and a or v > b and b or v end
local function dist(ax, az, bx, bz) local a, b = ax - bx, az - bz return (a * a + b * b) ^ .5 end

-- 3. WHAT THE GAME REMEMBERS ----------------------------------------
local screen = "menu"                -- menu or match
local team, level, cups, stage, wins, seen = 1, 1, 0, 0, 0, 0      -- these are saved
local foes = { 2, 3, 4 }
local all, B, me, S = {}, {}, nil, {}        -- players, ball, the one you move, the match
local R = {}                                 -- the referee
local auto = false                           -- true while a pass is on its way: he runs by himself
local crowd, snd = nil, {}
local hands, stick = {}, nil                 -- all fingers, and the one that is the joystick
local STICK = 40                             -- how far the thumb goes for full speed
local wob, cheer, T = 0, 0, 0                -- net wobble, crowd jumping, time
local HOME = { { -33, 0 }, { -17, -8 }, { -17, 8 }, { -4, 0 }, { 8, -10 }, { 8, 10 } }

local function store() save(table.concat({ team, level, cups, stage, wins, seen, foes[1], foes[2], foes[3] }, ",")) end
local function restore()
  local v = {}
  for n in string.gmatch(load() or "", "%-?%d+") do v[#v + 1] = floor(tonumber(n) or 0) end
  if #v < 9 then return end
  team, level, cups = clamp(v[1], 1, #TEAMS), clamp(v[2], 1, 3), max(0, v[3])
  stage, wins, seen = clamp(v[4], 0, 3), max(0, v[5]), max(0, v[6])
  for i = 1, 3 do foes[i] = clamp(v[6 + i], 1, #TEAMS) end
end

-- 4. SOUNDS ---------------------------------------------------------
local function play(n, v, loop) if snd[n] and screen == "match" then playsound(snd[n], v, loop) end end
local function thump(v) if screen == "match" then tone(170, 70, 60, .25, min(.45, .12 + v * .011)) end end
local function whistle(long) if snd.whistle then play(long and "fulltime" or "whistle", .7) elseif screen == "match" then tone(2300, 2400, long and 600 or 250, .1, .25) end end

-- 5. PLAYERS AND BALL -----------------------------------------------
local function far(a, b)             -- how different two colors look
  return abs((a >> 16) - (b >> 16)) + abs((a >> 8 & 255) - (b >> 8 & 255)) + abs((a & 255) - (b & 255))
end
local function kits(a, b)
  local A, C = TEAMS[a], TEAMS[b]
  S.kit = { { A[3], A[4], A[5], A[6] }, { C[3], C[4], C[5], C[6] } }
  if far(A[3], C[3]) < 210 then
    local c = far(A[3], C[7]) >= 210 and C[7] or 0xF08A24
    S.kit[2] = { c, nil, C[5], c }
  end
end
local function people()
  all, S.gk, S.cards = {}, {}, { {}, {} }
  R = { x = 0, z = 6, vx = 0, vz = 0, fx = 0, fz = -1, ph = 0, stun = 0, slide = 0, skin = SKIN[rnd(6)], hair = HAIR[rnd(6)] }
  for t = 1, 2 do for i = 1, 6 do
    all[#all + 1] = { t = t, i = i, dir = t == 1 and 1 or -1, gk = i == 1, x = 0, z = 0, vx = 0, vz = 0, fx = t == 1 and 1 or -1, fz = 0, ph = i, cd = 0, stun = 0, slide = 0, try = 0, th = 0, hold = 0,
      skin = SKIN[(i * 5 + t * 3 + S.id[t]) % 6 + 1], hair = HAIR[(i * 3 + t + S.id[t]) % 6 + 1], tx = 0, tz = 0, w = i * 1.7 + t,
      name = NAMES[S.id[t]][i], short = string.match(NAMES[S.id[t]][i], "%S+$") }
    if i == 1 then S.gk[t] = all[#all] end
  end end
end
local function kickoff(t)            -- everybody to their places, team t begins
  for _, p in ipairs(all) do
    local h = HOME[p.i]
    p.x, p.z = min(h[1], -2.5) * p.dir, h[2]
    if p.i > 4 then p.x = -4 * p.dir end
    p.vx, p.vz, p.stun, p.slide, p.cd, p.dive, p.fx, p.fz = 0, 0, 0, 0, 0, nil, p.dir, 0
  end
  local taker
  for _, p in ipairs(all) do
    p.down, p.jump, p.boost = nil, nil, nil
    if p.t == t and not p.gk and (not taker or p.i == 4) then taker = p end
  end
  R.x, R.z = 0, 6
  taker.x, taker.z = -.9 * taker.dir, 0
  B = { x = 0, z = 0, h = 0, vx = 0, vz = 0, vh = 0, roll = 0, prot = 1.6, last = t }
  S.mode, S.wait, S.taker, S.say = "ready", 1, taker, nil
  me = nil
end
local function begin(a, b, lv, cup, demo)
  S = { id = { a, b }, g = { 0, 0 }, clock = 0, half = 1, lv = LEVELS[lv], cup = cup, demo = demo, first = rnd(2), mode = "ready", wait = 1, goals = {}, energy = 1 }
  kits(a, b) people() kickoff(S.first)
  cx, cheer, wob = 0, 0, 0
end
local function speedOf(p)
  local v = RUN
  if B.owner == p then v = v * .9 end
  if p == me then v = v * 1.06 elseif p.t == 2 or S.demo then v = v * S.lv.run elseif B.owner ~= p then v = v * .96 end
  if p.boost then v = v * BOOST end
  return v
end
local function steer(p, tx, tz, sp, dt)
  if p.stun > 0 then tx, tz = p.x, p.z end
  if p.slide > 0 then return end
  local dx, dz = tx - p.x, tz - p.z
  local d = (dx * dx + dz * dz) ^ .5
  local vx, vz = 0, 0
  if d > .12 then sp = min(sp, d * 5) vx, vz = dx / d * sp, dz / d * sp end
  local k = min(1, dt * 9)
  p.vx, p.vz = p.vx + (vx - p.vx) * k, p.vz + (vz - p.vz) * k
end
local function near(t, x, z, skip, keeper)   -- the player of team t closest to a place
  local b, bd = nil, 999
  for _, p in ipairs(all) do
    if p.t == t and p ~= skip and (keeper or not p.gk) then local d = dist(p.x, p.z, x, z) if d < bd then b, bd = p, d end end
  end
  return b, bd
end
local function meet(p, sp)           -- where a player can reach a rolling ball
  local k = B.h > .5 and .3 or .85
  for i = 1, 9 do
    local t = i * .18
    local q = (1 - math.exp(-k * t)) / k
    local x, z = B.x + B.vx * q, B.z + B.vz * q
    if dist(p.x, p.z, x, z) <= sp * t + .5 then return clamp(x, -PX, PX), clamp(z, -PZ, PZ), t end
  end
  local q = (1 - math.exp(-k * 1.8)) / k
  return clamp(B.x + B.vx * q, -PX, PX), clamp(B.z + B.vz * q, -PZ, PZ), 2 + dist(p.x, p.z, B.x, B.z) / sp
end

-- 6. KICKING --------------------------------------------------------
local function kick(p, tx, tz, v, vh, to)
  local dx, dz = tx - B.x, tz - B.z
  local d = max(.01, (dx * dx + dz * dz) ^ .5)
  B.owner, B.to, B.last, B.from, B.prot = nil, to, p.t, p, 0
  B.vx, B.vz, B.vh = dx / d * v, dz / d * v, vh or 0
  B.h = max(B.h, .05)
  p.cd, p.kick, p.fx, p.fz, p.hold = .35, .25, dx / d, dz / d, 0
  B.shot = nil
  thump(v)
end
local function pass(p, q)            -- to a team-mate, a little in front of him
  local d = dist(B.x, B.z, q.x, q.z)
  local t = d / 17
  local x, z = clamp(q.x + q.vx * t, -PX + 1, PX - 1), clamp(q.z + q.vz * t, -PZ + 1, PZ - 1)
  d = dist(B.x, B.z, x, z)
  local lob = d > 24 or p.gk and d > 14
  if lob then local f = d / 20 kick(p, x, z, d / f + 2, 10 * f - 1, q) else kick(p, x, z, clamp(6 + d * .95, 10, 27), 0, q) end
end
local function shoot(p, tz, power, miss)
  local gx = p.dir * PX
  local d = dist(B.x, B.z, gx, tz)
  local off = (rnd() + rnd() - 1) * miss
  tz = tz + off * (.6 + d * .075)
  local v = SHOT * power
  local t = -math.log(max(.05, 1 - d * .25 / v)) / .25
  local h = max(.1, .3 + rnd() * 2.3 + (rnd() + rnd() - 1) * miss * (.3 + d * .045))
  kick(p, gx, tz, v, clamp((h + 10 * t * t) / t, 0, 13))
  B.shot = p
end
local function bestPass(p, tight)
  local b, bs = nil, tight and 1.5 or 4
  for _, q in ipairs(all) do
    if q.t == p.t and q ~= p and not q.gk then
      local dx, dz = q.x - p.x, q.z - p.z
      local d = (dx * dx + dz * dz) ^ .5
      if d > 4 and d < 30 then
        local open, lane = 9, 9
        for _, o in ipairs(all) do
          if o.t ~= p.t then
            open = min(open, dist(o.x, o.z, q.x, q.z))
            local k = clamp(((o.x - p.x) * dx + (o.z - p.z) * dz) / (d * d), 0, 1)
            if k > .05 then lane = min(lane, dist(o.x, o.z, p.x + dx * k, p.z + dz * k)) end
          end
        end
        local s = dx * p.dir * .32 + min(open, 6) + min(lane, 3) * 2.2 - d * .12 - 5
        if lane > 1 and s > bs then b, bs = q, s end
      end
    end
  end
  return b
end

-- 7. WHAT YOUR FINGER DOES ------------------------------------------
local function lunge(p, x, z)        -- slide in for the ball
  if p.slide > 0 or p.stun > 0 or p.cd > 0 or p.gk then return end
  local dx, dz = x - p.x, z - p.z
  local d = max(.1, (dx * dx + dz * dz) ^ .5)
  p.slide, p.hit, p.fx, p.fz = .42, nil, dx / d, dz / d
  p.vx, p.vz = p.fx * 13.5, p.fz * 13.5
  if screen == "match" then tone(300, 120, 160, .8, .16) end
end
local function tap(sx, sy)
  if S.demo or S.mode ~= "play" or not me or auto then return end
  local x, z = un(sx, sy)
  if B.owner == me then
    if x > PX - 4 and abs(z) < GW + 5 and B.x > 6 then
      shoot(me, clamp(z, -GW + .5, GW - .5), 1, .75)
    else
      local q, d = near(1, x, z, me, me.gk == false)
      if q and d < 5.5 then pass(me, q)
      else
        x, z = clamp(x, -PX + 1, PX - 1), clamp(z, -PZ + 1, PZ - 1)
        kick(me, x, z, clamp(5 + dist(B.x, B.z, x, z) * .9, 9, 27), 0, (near(1, x, z, me)))
      end
    end
  elseif not B.owner or B.owner.t == 2 then
    local q, d = near(1, x, z, me)
    if q and d < 2.2 and d < dist(x, z, B.x, B.z) then me = q S.picked = true return end      -- tap one of yours: move him
    if dist(x, z, B.x, B.z) < 6 then x, z = B.x + B.vx * .15, B.z + B.vz * .15 end
    lunge(me, x, z)
  end
end
local function flick(dx, dy, fast)
  if S.demo or S.mode ~= "play" or not me or auto then return end
  local bx, by = pr(B.x, B.z)
  local d = (dx * dx + dy * dy) ^ .5
  local x, z = un(bx + dx / d * 60, by + dy / d * 60)
  if B.owner ~= me then lunge(me, me.x + (x - B.x), me.z + (z - B.z)) return end
  local ux, uz = x - B.x, z - B.z
  if ux > .3 then
    local tz = B.z + uz / ux * (PX - B.x)
    if abs(tz) < GW + 4 + (PX - B.x) * .12 and B.x > -4 then
      shoot(me, clamp(tz, -GW + .45, GW - .45), clamp(.9 + fast * .00012, .95, 1.2), .6) return
    end
  end
  local l = (ux * ux + uz * uz) ^ .5
  kick(me, B.x + ux / l * 20, B.z + uz / l * 20, 23, 4.5)
end
-- where the joystick points on the pitch, and how hard it is pushed (0 to 1)
local function aim()
  if not stick or not me then return 0, 0, 0 end
  local dx, dy = stick.x - stick.ox, stick.y - stick.oy
  local d = (dx * dx + dy * dy) ^ .5
  if d < 6 then return 0, 0, 0 end
  local full = STICK                 -- close to the edge of the screen there is less room for the thumb
  if dx < 0 and -dx > abs(dy) then full = min(full, max(8, stick.ox - 2)) end
  if dy > 0 and dy > abs(dx) then full = min(full, max(8, 477 - stick.oy)) end
  local sx, sy = pr(me.x, me.z)
  local x0, z0 = un(sx, sy)
  local x, z = un(sx + dx / d * 30, sy + dy / d * 30)
  x, z = x - x0, z - z0
  local l = max(.001, (x * x + z * z) ^ .5)
  return x / l, z / l, min(1, d / full)
end
local function aimed(p, ax, az)      -- the team-mate the joystick points at
  local b, bs = nil, -99
  for _, q in ipairs(all) do
    if q.t == p.t and q ~= p and not q.gk then
      local d = max(.1, dist(p.x, p.z, q.x, q.z))
      local c = ((q.x - p.x) * ax + (q.z - p.z) * az) / d
      if c > .6 and c * 3 - d * .04 > bs then b, bs = q, c * 3 - d * .04 end
    end
  end
  return b
end
-- the three round buttons
local BUT = { { 548, 428, 38 }, { 640, 428, 38 }, { 742, 424, 46 } }
local lit = { 0, 0, 0 }
local function press(i)
  if S.demo or S.mode ~= "play" or not me then return end
  if i == 3 then                     -- BOOST: on, or off again to save some
    if S.fast then S.fast = false elseif S.energy > .2 then S.fast = true if screen == "match" then tone(300, 900, 180, .1, .25) end end
    return
  end
  if auto then return end            -- the pass is still on its way
  if B.owner == me then
    if i == 1 then
      local ax, az, push = aim()
      local q = push > .3 and aimed(me, ax, az) or bestPass(me, true) or near(1, me.x + 9, me.z, me)
      if q then pass(me, q) end
    elseif B.x > -2 then
      local k = S.gk[2]
      local _, az, push = aim()
      shoot(me, (push > .3 and abs(az) > .45 and (az > 0 and 1 or -1) or k.z > .25 and -1 or k.z < -.25 and 1 or rnd(2) * 2 - 3) * (GW - .7), 1.02, .8)
    else kick(me, B.x + 26, B.z * .6, 24, 6) end
  elseif i == 1 then                 -- SWITCH: the next one, nearest to the ball first
    local l = {}
    for _, p in ipairs(all) do if p.t == 1 and not p.gk then l[#l + 1] = p end end
    table.sort(l, function(a, b) return dist(a.x, a.z, B.x, B.z) < dist(b.x, b.z, B.x, B.z) end)
    S.seen = S.seen or {}
    S.seen[me] = true
    local q
    for _, p in ipairs(l) do if p ~= me and not S.seen[p] then q = p break end end
    if not q then S.seen = { [me] = true } q = l[1] ~= me and l[1] or l[2] end
    if q then me = q S.picked = true tone(600, 760, 45, 0, .2) end
  else                               -- TACKLE
    if dist(me.x, me.z, B.x, B.z) < 9 then lunge(me, B.x + B.vx * .15, B.z + B.vz * .15) else lunge(me, me.x + me.fx, me.z + me.fz) end
  end
end
local function onButton(x, y)
  if screen ~= "match" then return end
  for i = 1, 3 do
    local b = BUT[i]
    if dist(x, y, b[1], b[2]) < b[3] + 7 then lit[i] = .15 press(i) return true end
  end
end
-- every finger on its own: left half = joystick, right half = buttons, taps and flicks
local function landed(f)
  if f.x < 95 and f.y < 95 then f.what = "none"        -- the Back button lives there
  elseif onButton(f.x, f.y) then f.what = "button"
  elseif f.x < 400 and not stick then f.what, f.ox, f.oy, stick = "stick", f.x, f.y, f
  else f.what, f.ox, f.oy, f.t, f.hist = "tap", f.x, f.y, now(), { { f.x, f.y, now() } } end
end
local function moved(f, x, y)
  f.x, f.y = x, y
  if f.what == "stick" then          -- push further and the joystick comes along
    local dx, dy = x - f.ox, y - f.oy
    local d = (dx * dx + dy * dy) ^ .5
    if d > STICK * 1.35 then local k = 1 - STICK * 1.35 / d f.ox, f.oy = f.ox + dx * k, f.oy + dy * k end
  elseif f.what == "tap" then
    f.hist[#f.hist + 1] = { x, y, now() }
    if #f.hist > 8 then table.remove(f.hist, 1) end
  end
end
local function lifted(f)
  if f == stick then stick = nil end
  if f.what ~= "tap" then return end
  local n = now()
  local a = f.hist[1]
  for i = #f.hist, 1, -1 do a = f.hist[i] if n - a[3] > 90 then break end end
  local dx, dy = f.x - a[1], f.y - a[2]
  local v = (dx * dx + dy * dy) ^ .5 / max(.02, (n - a[3]) / 1000)
  if n - f.t < 240 and dist(f.x, f.y, f.ox, f.oy) < 28 then tap(f.x, f.y)
  elseif v > 520 and dx * dx + dy * dy > 1200 then flick(dx, dy, v) end
end
local function fingers()             -- which finger is which? The closest one to where it was
  local q = { touches() }
  for _, f in ipairs(hands) do f.on = false end
  local left = #q // 2
  while left > 0 do
    local b, bi, bd = nil, 0, 240
    for _, f in ipairs(hands) do
      if not f.on then
        for i = 1, #q, 2 do
          if q[i] then local d = dist(q[i], q[i + 1], f.x, f.y) if d < bd then b, bi, bd = f, i, d end end
        end
      end
    end
    if not b then break end
    b.on = true
    moved(b, q[bi], q[bi + 1])
    q[bi] = false left = left - 1
  end
  for i = #hands, 1, -1 do if not hands[i].on then lifted(table.remove(hands, i)) end end
  for i = 1, #q, 2 do
    if q[i] then local f = { x = q[i], y = q[i + 1], on = true } hands[#hands + 1] = f landed(f) end
  end
end

-- 8. HOW THE OTHERS THINK -------------------------------------------
local function think(p, dt)          -- the computer has the ball
  local gx = p.dir * PX
  local dg = dist(p.x, p.z, gx, 0)
  p.th = p.th - dt
  local o, od = near(3 - p.t, p.x, p.z)
  if p.boost then p.boost = p.boost - dt if p.boost <= 0 then p.boost = nil end
  elseif od > 2 and rnd() < S.lv.boost * dt then p.boost = 1.3 end
  if p.th <= 0 and S.mode == "play" then
    if B.pen then
      B.pen = nil shoot(p, (rnd(2) * 2 - 3) * (GW - .8), 1, S.lv.miss * .8) return
    end
    p.th = .2 + rnd() * .2
    local lv = p.t == 2 and S.lv or LEVELS[2]
    if dg < 19 and abs(p.z) < 13 and rnd() < .22 + (19 - dg) * .055 then
      local k = S.gk[3 - p.t]
      shoot(p, (k.z > .3 and -1 or k.z < -.3 and 1 or (rnd(2) * 2 - 3)) * (GW - .8), .9 + rnd() * .15, lv.miss) return
    end
    if od < 3.4 or rnd() < .14 or B.set then
      local q = bestPass(p, od < 2.6 or B.set)
      if q then pass(p, q) return end
    end
    if B.set and abs(p.x) < PX - 6 then B.set = nil end
  end
  local ax, az = gx - p.x, -p.z * (dg < 24 and 1 or .25)
  local l = max(.1, (ax * ax + az * az) ^ .5) ax, az = ax / l, az / l
  if od < 5 and (o.x - p.x) * p.dir > -1 then       -- run around him
    local side = (p.z - o.z >= 0) and 1 or -1
    if abs(p.z) > PZ - 3 then side = p.z > 0 and -1 or 1 end
    az = az + side * (5 - od) * .32
  end
  p.tx, p.tz = clamp(p.x + ax * 5, -PX + .8, PX - .8), clamp(p.z + az * 5, -PZ + 1, PZ - 1)
  steer(p, p.tx, p.tz, speedOf(p), dt)
end
local function keeper(p, dt)
  local gx = -p.dir * PX
  local lv = (p.t == 2 or S.demo) and S.lv.save or .95
  if p.dive then
    p.dive = p.dive - dt
    if p.dive <= 0 then p.dive, p.stun, p.vz = nil, .35, 0 end
    return
  end
  if B.owner == p then
    p.hold = p.hold + dt
    if p ~= me or p.hold > 4 then
      if p.hold > 1 then
        local q = bestPass(p, true) or near(p.t, p.x + p.dir * 16, p.z)
        pass(p, q) return
      end
      steer(p, gx + p.dir * 4, p.z * .8, 3, dt)
    end
    return
  end
  local toward = B.vx * -p.dir
  if not B.owner and toward > 9 and abs(gx - B.x) < 26 then
    local t = max(0, abs(gx - B.x) - .8) / toward
    local z = B.z + B.vz * t
    p.see = (p.see or 0) + dt
    if p.see > .16 / lv and abs(z) < GW + 1.6 then
      z = clamp(z, -GW - .2, GW + .2)
      steer(p, gx + p.dir * .8, z, RUN * .82 * lv, dt)
      local need = z - p.z
      if t < .38 and abs(need) > .9 then
        p.dive, p.vz, p.vx = .5, clamp(need / max(t, .12), -9.5 * lv, 9.5 * lv), 0
        p.fx, p.fz = 0, need > 0 and 1 or -1
      end
      return
    end
  else p.see = 0 end
  local _, od = near(3 - p.t, B.x, B.z)
  if not B.owner and abs(gx - B.x) < 10 and abs(B.z) < 11 and dist(p.x, p.z, B.x, B.z) < od + .5 then
    local x, z = meet(p, RUN) steer(p, x, z, RUN * lv, dt) return
  end
  local dx, dz = B.x - gx, B.z
  local l = max(1, (dx * dx + dz * dz) ^ .5)
  local out = clamp(l * .13, 1, 3.6)
  steer(p, gx + dx / l * out, clamp(dz / l * out * 1.15, -GW + .5, GW - .5), RUN * .75, dt)
end
local function others(p, dt, chase)  -- everybody without the ball
  p.boost = nil
  local o = B.owner
  if B.to == p and not o or chase[p.t] == p then
    local v = speedOf(p)
    if o then steer(p, o.x + o.vx * .2 + (-p.dir) * .5, o.z + o.vz * .2, v, dt)
    else local x, z = meet(p, v) steer(p, x, z, v, dt) end
    return
  end
  local h = HOME[p.i]
  local ours = (o and o.t or B.last) == p.t
  local x = h[1] * p.dir + B.x * .62 + p.dir * (ours and 6 or -4)
  local z = h[2] + B.z * (ours and .18 or .4) + sin(T * .7 + p.w) * 1.8
  if ours then
    if p.i == 5 or p.i == 6 then x = max(x * p.dir, B.x * p.dir + 5 + sin(T * .5 + p.w) * 4) * p.dir end
    x = clamp(x * p.dir, -PX + 4, PX - 6) * p.dir
    local q, d = near(3 - p.t, p.x, p.z)       -- get away from the marker
    if d < 3 then z = z + (p.z - q.z >= 0 and 2.5 or -2.5) end
  else
    local q, d = near(3 - p.t, x, z)           -- stay between him and the goal
    if q and d < 9 then x, z = x + (q.x - p.dir * 2 - x) * .65, z + (q.z * .92 - z) * .65 end
    x = max(x * p.dir, -PX + 4) * p.dir
  end
  if S.pen then x = clamp(x, -PX + 13, PX - 13) end
  steer(p, x, clamp(z, -PZ + 1.5, PZ - 1.5), speedOf(p) * .92, dt)
end

-- 9. THE RULES ------------------------------------------------------
local function own(p, prot)
  B.owner, B.to, B.shot, B.last, B.pen = p, nil, nil, p.t, nil
  B.prot, B.vh, B.h, p.hold, p.th = prot or .3, 0, 0, 0, .12 + rnd() * .15
  if p.gk then B.prot = 99 end
end
local function restart(t, x, z, say) -- the ball went out, or a foul
  S.pen = say == "Penalty"
  S.mode, S.wait, S.say, S.long = "ready", S.pen and 2 or .9, say, 0
  B.owner, B.to, B.shot = nil, nil, nil
  B.vx, B.vz, B.vh, B.last = 0, 0, 0, t
  S.spot = { x, z }
  S.taker = say == "Goal kick" and S.gk[t] or near(t, x, z)
  whistle()
end
local function out()                 -- did it cross a line?
  if abs(B.z) > PZ + .3 then
    restart(3 - B.last, clamp(B.x, -PX + 1, PX - 1), B.z > 0 and PZ - .3 or -PZ + .3, "Kick-in") return true
  end
  if abs(B.x) > PX + .3 then
    local side = B.x > 0 and 1 or -1
    if abs(B.z) < GW and B.h < GH then              -- GOAL
      local t = side == 1 and 1 or 2
      S.g[t] = S.g[t] + 1
      S.mode, S.wait, S.by, S.scored = "goal", 5.2, B.shot or B.from or near(t, B.x, B.z), t
      S.party, S.when = rnd(3), S.gold and "golden goal" or min(90, floor(S.clock / HALF * 45) + 1) .. "'"
      if S.by.t ~= t then S.by = near(t, B.x, B.z) S.og = true else S.og = nil end
      S.goals[#S.goals + 1] = t
      wob, cheer = 1, t == 1 and 3 or 1.4
      play("roar", t == 1 and 1 or .45) whistle()
      if not snd.roar and screen == "match" then tone(500, 1100, 500, .5, .4) end
      B.owner, B.to = nil, nil
      if screen == "match" then for i = 1, 3 do burst(200 + i * 100, 200, S.kit[t][i == 2 and 3 or 1], 22) end end
      return true
    end
    if abs(B.z) < GW + 4 and B.shot then play("ooh", .8) end
    local def = side == 1 and 2 or 1
    if B.last == def then restart(3 - def, side * (PX - .5), B.z > 0 and PZ - .5 or -PZ + .5, "Corner")
    else restart(def, side * (PX - 4), 0, "Goal kick") end
    return true
  end
end
local function roll(dt)              -- the ball on its own
  local n = max(1, math.ceil(dt / .012)) local d = dt / n
  for _ = 1, n do
    local ox = B.x
    B.x, B.z, B.h = B.x + B.vx * d, B.z + B.vz * d, B.h + B.vh * d
    local k = 1 - (B.h > .1 and .25 or .85) * d
    B.vx, B.vz = B.vx * k, B.vz * k
    if B.h ~= 0 or B.vh ~= 0 then
      B.vh = B.vh - 20 * d
      if B.h <= 0 then
        B.h = 0
        if B.vh < -3 then B.vh = -B.vh * .5 B.vx, B.vz = B.vx * .86, B.vz * .86 if screen == "match" and B.vh > 2.5 then tone(120, 80, 30, .1, .1) end else B.vh = 0 end
      end
    end
    if S.mode == "goal" then                         -- caught by the net
      if abs(B.x) > PX + 1.7 then B.x = (B.x > 0 and 1 or -1) * (PX + 1.7) B.vx = -B.vx * .1 end
      if abs(B.z) > GW - .2 then B.z = clamp(B.z, -GW + .2, GW - .2) B.vz = -B.vz * .1 end
      B.vx, B.vz = B.vx * (1 - 5 * d), B.vz * (1 - 5 * d)
    elseif S.mode == "play" then
      if abs(ox) <= PX and abs(B.x) > PX - .05 then  -- post or bar
        local z = abs(B.z)
        if z > GW - .12 and z < GW + .32 and B.h < GH + .2 or z < GW and B.h > GH - .1 and B.h < GH + .35 then
          B.x, B.vx = (B.x > 0 and 1 or -1) * (PX - .1), -B.vx * .55
          B.vz = B.vz * .7 + (rnd() - .5) * 6
          if screen == "match" then tone(900, 700, 180, .05, .4) end
          play("ooh", 1)
        end
      end
      if out() then return end
      local v = (B.vx * B.vx + B.vz * B.vz) ^ .5
      for _, p in ipairs(all) do
        if p.cd <= 0 and p.stun <= 0 and p.try <= 0 then
          local reach = p.gk and (p.dive and 1.5 or 1.15) or (p.slide > 0 and 1.5 or 1.05)
          local top = p.gk and abs(p.x) > PX - 10 and 3.1 or 2.2
          local dx, dz = p.x - B.x, p.z - B.z
          if B.h < top and dx * dx + dz * dz < reach * reach then
            if p.gk and abs(p.x) > PX - 11 then
              if v > 19 and rnd() < .42 then          -- pushed away
                B.vx, B.vz, B.vh = p.dir * (4 + rnd() * 7), (B.z > p.z and 1 or -1) * (6 + rnd() * 6), 3
                B.last, p.cd, B.to = p.t, .5, nil
                thump(20) play("ooh", .8)
              else if v > 15 then play("ooh", .5) end own(p) thump(8) end
              B.shot = nil return
            elseif p == B.to or v < 17 or rnd() < .3 then own(p) return
            else                                      -- too fast: it bounces off him
              p.try = .3
              B.vx, B.vz, B.vh = B.vx * .35 + (rnd() - .5) * 8, B.vz * .35 + (rnd() - .5) * 8, 2 + rnd() * 3
              B.last, B.to = p.t, nil
              thump(10)
            end
          end
        end
      end
    end
  end
end
local function foul(p, o)            -- p kicked o instead of the ball
  local fx, fz = clamp(o.x, -PX + 1, PX - 1), clamp(o.z, -PZ + 1, PZ - 1)
  local say = "Free kick"
  if fx * o.dir > PX - 10 and abs(fz) < 10 then say, fx, fz = "Penalty", o.dir * (PX - 8), 0 end
  o.stun, o.down, o.vx, o.vz = 1.6, true, p.fx * 3, p.fz * 3
  p.slide, p.stun = 0, .4
  thump(14)
  local mates, luck = 0, rnd()
  for _, q in ipairs(all) do if q.t == p.t then mates = mates + 1 end end
  local color = luck < .06 and "red" or luck < .55 and "yellow" or nil
  if color == "yellow" and p.yellow then color = "red" S.second = true else S.second = nil end
  if color == "red" and mates <= 4 then color = "yellow" end      -- never fewer than four
  if not color then restart(o.t, fx, fz, say) return end
  S.mode, S.wait, S.card, S.bad, S.fk = "card", 3.6, color, p, { o.t, fx, fz, say }
  B.owner, B.to, B.shot, B.vx, B.vz, B.vh, B.h = nil, nil, nil, 0, 0, 0, 0
  B.x, B.z = fx, fz
  p.yellow = true
  local l = S.cards[p.t] l[#l + 1] = color
  whistle() play("ooh", .9)
end
local function afterCard()
  if S.card == "red" then
    for i = #all, 1, -1 do if all[i] == S.bad then table.remove(all, i) end end
    if me == S.bad then me = nil end
  end
  S.bad = nil
  restart(S.fk[1], S.fk[2], S.fk[3], S.fk[4])
end
local function tackles(dt)
  local o = B.owner
  if not o or B.prot > 0 then return end
  for _, p in ipairs(all) do
    if p.t ~= o.t and p.cd <= 0 and p.stun <= 0 and not (p.gk and abs(p.x) < PX - 11) then
      if p.slide > 0 then            -- a slide: the ball, or the man?
        local db, dm = dist(p.x, p.z, B.x, B.z), dist(p.x, p.z, o.x, o.z)
        if (db < 1.7 or dm < 1.1) and not p.hit then
          p.hit = true
          local behind = p.fx * o.fx + p.fz * o.fz > .4
          if not o.gk and rnd() < (behind and .5 or db < dm and .05 or .22) then foul(p, o) return end
          o.stun, o.cd = .5, .7
          own(p, .55) p.slide = 0
          thump(9) return
        end
      elseif dist(p.x, p.z, B.x, B.z) < 1.2 then
        local r = p.gk and 5 or p == me and 3.2 or (p.t == 2 or S.demo) and S.lv.steal or 1.3
        if rnd() < r * dt then
          o.stun, o.cd = .5, .7
          own(p, .55) p.slide = 0
          thump(9) return
        end
      end
    end
  end
end
local function finish()              -- the last whistle
  local a, b = S.g[1], S.g[2]
  whistle(true)
  if S.demo then return begin(rnd(#TEAMS), rnd(#TEAMS), 2, nil, true) end
  local line = TEAMS[S.id[1]][1] .. " " .. a .. " - " .. b .. " " .. TEAMS[S.id[2]][1]
  local id, lv, cup = S.id, S.levelno, S.cup
  local function home() screen = "menu" if stopsound then stopsound() end begin(team, rnd(#TEAMS), 2, nil, true) end
  hands, stick, S.mode = {}, nil, "over"
  if a > b then wins = wins + 1 play("roar", 1) end
  if cup then
    if a > b and stage >= 3 then
      cups, stage = cups + 1, 0
      result("Champions!", line, AMB, home) if card then card.go = "Lift the cup" end
      for i = 1, 5 do burst(i * 130, 120, i % 2 == 0 and AMB or S.kit[1][1], 24) end
    elseif a > b then
      stage = stage + 1
      result("Through!", line, GRN, function() S.next = true end) if card then card.go = "Next match" end
    else
      stage = 0
      result("Out of the cup", line, COR, home) if card then card.go = "Menu" end
    end
  else
    result(a > b and "You win!" or a < b and "You lose" or "A draw", line, a > b and GRN or a < b and COR or AMB, function() S.next = true end)
  end
  if card then card.icon = a > b and "W" or a < b and "L" or "D" end
  store()
end
local function rules(dt)
  T = T + dt
  for _, p in ipairs(all) do
    p.cd, p.stun, p.try = max(0, p.cd - dt), max(0, p.stun - dt), max(0, p.try - dt)
    if p.stun <= 0 then p.down = nil end
    if p.kick then p.kick = p.kick - dt if p.kick <= 0 then p.kick = nil end end
    if p.slide > 0 then p.slide = p.slide - dt if p.slide <= 0 then p.slide, p.stun = 0, .45 end end
  end
  B.prot = B.prot - dt
  wob, cheer = max(0, wob - dt * 1.2), max(0, cheer - dt)
  -- who do you move?
  auto = false
  if S.demo then me = nil
  elseif S.mode == "ready" and S.taker then me = S.taker.t == 1 and S.taker or (me and not me.gk and me or near(1, B.x, B.z))
  elseif S.mode == "play" then
    local x, z = B.x + B.vx * .3, B.z + B.vz * .3
    if B.owner and B.owner.t == 1 then me, S.lost, S.seen = B.owner, nil, nil
    elseif B.to and B.to.t == 1 then me, auto, S.lost = B.to, true, nil        -- you get him when the ball does
    elseif not S.lost or not me or me.gk then me, S.lost, S.picked = near(1, x, z), true, nil
    elseif not B.owner and not B.to and not S.picked and not stick then         -- a loose ball: the closest one
      local q, d = near(1, x, z)
      if dist(me.x, me.z, x, z) > d + 1.5 and me.slide <= 0 then me = q end
    end
  end
  -- the booster
  for _, p in ipairs(all) do if p.t == 1 and not S.demo and p.boost == true then p.boost = nil end end
  if S.fast and me and not auto and S.mode == "play" then
    me.boost = true
    S.energy = S.energy - dt / FULL
    if S.energy <= 0 then S.energy, S.fast = 0, false end
  else S.fast = false S.energy = min(1, S.energy + dt / 7) end
  -- everybody runs
  local held = me and not auto and stick
  local chase = {}
  for t = 1, 2 do
    if S.mode == "play" and not (B.owner and (B.owner.t == t or B.owner.gk)) and not (B.to and B.to.t == t) then
      local bt = 99
      for _, p in ipairs(all) do
        if p.t == t and not p.gk and not (p == me and held) then
          local a = B.owner and dist(p.x, p.z, B.x, B.z) / RUN or select(3, meet(p, RUN))
          if p.stun > 0 then a = a + p.stun end
          if a < bt then bt, chase[t] = a, p end
        end
      end
    end
  end
  for _, p in ipairs(all) do
    if S.mode == "goal" then
      local y = S.by
      local cz = y.z > 6 and 13 or -12
      p.jump, p.dive = nil, nil
      if p.t == S.scored and not p.gk then
        local cx0 = y.dir * (PX - 7)
        local there = dist(y.x, y.z, cx0, cz) < 3
        if p == y then
          if S.party == 1 and not S.knees and dist(y.x, y.z, cx0, cz) < 6 then      -- slides on his knees
            S.knees = true p.slide, p.fx, p.fz = .6, y.dir * .8, cz > 0 and .6 or -.6 p.vx, p.vz = p.fx * 9, p.fz * 9
          elseif p.slide <= 0 then steer(p, cx0, cz, 9, dt) end
        elseif S.party == 2 then steer(p, y.x - y.dir * (p.i - 1) * 1.5, y.z, 9.5, dt)            -- a dance in a row
        else steer(p, y.x + cos(p.w * 1.2) * 1.5, y.z + sin(p.w * 1.2) * 1.5, 9.5, dt) end      -- everybody on top of him
        if there and dist(p.x, p.z, y.x, y.z) < 9 and p.slide <= 0 then
          if S.party == 2 then p.jump = abs(sin(T * 7)) * .35 p.fx, p.fz = sin(T * 3.5) > 0 and .7 or -.7, -.7
          else p.jump = abs(sin(T * 9 + p.w)) * .55 end
        end
      elseif p.gk and p.t == S.scored then steer(p, p.x, p.z, 0, dt) p.jump = abs(sin(T * 8)) * .4
      else steer(p, HOME[p.i][1] * p.dir * .8, HOME[p.i][2], 1.5, dt) end
    elseif S.mode == "card" then
      if p == S.bad and S.card == "red" and S.wait < 1.4 then steer(p, p.x, p.z + 9, 5, dt) else steer(p, p.x, p.z, 0, dt) end
    elseif S.mode == "ready" and p == S.taker and S.spot then p.down = nil steer(p, S.spot[1] - p.dir * .3, S.spot[2], 10, dt)
    elseif p == me and held and S.mode == "play" then
      local ax, az, push = aim()
      local x, z = p.x + ax * 5, p.z + az * 5
      x, z = clamp(x, -PX + .3, PX - .3), clamp(z, -PZ + .3, PZ - .3)
      if p.gk then x, z = clamp(x, -PX + .8, -PX + 9), clamp(z, -10, 10) p.hold = p.hold + dt if p.hold > 5 then p.hold = 0 pass(p, bestPass(p, true) or near(1, p.x + 16, p.z)) end end
      steer(p, push > 0 and x or p.x, push > 0 and z or p.z, speedOf(p) * push, dt)
    elseif p.gk then keeper(p, dt)
    elseif B.owner == p then
      if p == me then steer(p, p.x, p.z, 0, dt) else think(p, dt) end
    elseif S.mode == "play" or S.spot then
      others(p, dt, chase)
      local o = B.owner              -- the computer slides in too, and gets it wrong sometimes
      if chase[p.t] == p and p ~= me and o and not o.gk and B.prot <= 0 and p.cd <= 0 and (p.t == 2 or S.demo) then
        local d = dist(p.x, p.z, B.x, B.z)
        if d > 1 and d < 3 and rnd() < S.lv.slide * dt then lunge(p, B.x + o.vx * .15, B.z + o.vz * .15) end
      end
    else steer(p, p.x, p.z, 0, dt) end
  end
  for i = 1, #all do                 -- nobody stands inside somebody else
    local p = all[i]
    for j = i + 1, #all do
      local q = all[j] local dx, dz = q.x - p.x, q.z - p.z
      if dx * dx + dz * dz < 1 and dx * dx + dz * dz > 0 then
        local d = (dx * dx + dz * dz) ^ .5 local k = (1 - d) / d * .3
        p.x, p.z, q.x, q.z = p.x - dx * k, p.z - dz * k, q.x + dx * k, q.z + dz * k
      end
    end
    p.x, p.z = p.x + p.vx * dt, p.z + p.vz * dt
    p.x, p.z = clamp(p.x, -PX - 1.5, PX + 1.5), clamp(p.z, -PZ - 1, PZ + 1)
    local v = (p.vx * p.vx + p.vz * p.vz) ^ .5
    p.v = v p.ph = p.ph + v * dt * 1.75
    if v > .8 and not p.dive and not p.kick then p.fx, p.fz = p.vx / v, p.vz / v end
  end
  -- the referee keeps up with the ball, and goes to the one who gets a card
  do
    local x, z = B.x * .85 - 3, clamp(B.z + 6, -PZ + 2, PZ - 1)
    if S.mode == "card" then x, z = S.bad.x - 1.9, S.bad.z if S.card == "red" and S.wait < 1.4 then x, z = R.x, R.z end end
    steer(R, x, z, S.mode == "card" and 11 or 7, dt)
    R.x, R.z = R.x + R.vx * dt, R.z + R.vz * dt
    R.v = (R.vx * R.vx + R.vz * R.vz) ^ .5 R.ph = R.ph + R.v * dt * 1.75
    if R.v > .8 then R.fx, R.fz = R.vx / R.v, R.vz / R.v end
    R.show = S.mode == "card" and S.wait < 2.7 and S.card or nil
    if R.show then R.fx, R.fz = .8, -.4 end
  end
  -- the ball
  local o = B.owner
  if S.mode == "ready" then
    B.roll = 0
    S.wait = S.wait - dt
    if S.spot then
      if S.wait < .5 then B.x, B.z, B.h, B.vx, B.vz, B.vh = S.spot[1], S.spot[2], 0, 0, 0, 0 else roll(dt) end
      S.long = S.long + dt
    end
    if S.wait <= 0 and (not S.spot or dist(S.taker.x, S.taker.z, S.spot[1], S.spot[2]) < 1 or S.long > 2.6) then
      if not S.spot then whistle() else
        S.taker.x, S.taker.z = S.spot[1], S.spot[2]
        for _, p in ipairs(all) do if p.t ~= S.taker.t and not p.gk and dist(p.x, p.z, B.x, B.z) < 4 then p.stun = .8 end end
        if S.pen then for _, p in ipairs(all) do if p ~= S.taker and not p.gk and abs(p.x) > PX - 12 then p.stun = 1.2 end end end
      end
      S.mode = "play"
      own(S.taker, 1.5) B.set, B.pen = true, S.pen
      S.pen = nil
      S.taker.th, S.taker.stun, S.taker.fx, S.taker.fz = .5, 0, S.taker.dir * .8, S.spot and -(S.spot[2] / PZ) or 0
      S.taker, S.spot, S.say = nil, nil, nil
    end
  elseif o then
    local k = o.gk and .45 or .75
    local wx, wz = o.x + o.fx * k, o.z + o.fz * k * .8
    if S.mode == "play" and not o.gk then wx, wz = clamp(wx, -PX + .1, PX - .1), clamp(wz, -PZ + .1, PZ - .1) end
    local q = min(1, dt * 18)
    B.vx, B.vz = o.vx, o.vz
    B.x, B.z, B.h = B.x + (wx - B.x) * q, B.z + (wz - B.z) * q, o.gk and .9 or 0
    if B.set and o == me then B.set = nil end
    tackles(dt)
  else B.set = nil roll(dt) end
  B.roll = B.roll + (abs(B.vx) + abs(B.vz)) * dt * 1.6 * (B.vx < 0 and -1 or 1)
  if S.mode == "card" then
    S.wait = S.wait - dt
    if S.wait <= 0 then afterCard() end
  end
  -- the clock
  if S.mode == "goal" then
    S.wait = S.wait - dt
    if S.wait <= 0 then
      if S.gold then finish() return end
      S.knees = nil
      kickoff(3 - S.scored)
    end
  elseif S.mode == "play" and not S.gold then
    S.clock = S.clock + dt
    if S.clock > HALF * S.half and not (B.shot and not B.owner) then
      if S.half == 1 then
        S.half, S.clock = 2, HALF
        whistle(true) kickoff(3 - S.first) S.wait, S.say = 2, "Half-time"
      elseif S.cup and S.g[1] == S.g[2] then
        S.gold = true
        whistle(true) kickoff(rnd(2)) S.wait, S.say = 2.2, "Next goal wins"
      else finish() return end
    end
  end
  if S.mode == "goal" and S.wait < 4.2 then o = S.by B.look = S.by.x elseif S.mode == "card" then B.look = S.bad.x else B.look = nil end
  local want = clamp((B.look or o and B.x + o.fx * 3 or B.x + B.vx * .15), -21, 21)
  cx = cx + (want - cx) * min(1, dt * 3.2)
end

-- 10. DRAWING THE STADIUM -------------------------------------------
local function seg(x0, z0, x1, z1)
  local a, b, s = pr(x0, z0) local c, d, r = pr(x1, z1)
  if max(a, c) < -5 or min(a, c) > 805 then return end
  line(a, b, c, d, (s + r) * .055, WHITE, .8)
end
local function arc(x, z, r, a0, a1, n)
  local px, pz = x + cos(a0) * r, z + sin(a0) * r
  for i = 1, n do
    local a = a0 + (a1 - a0) * i / n
    local qx, qz = x + cos(a) * r, z + sin(a) * r
    seg(px, pz, qx, qz) px, pz = qx, qz
  end
end
local BOARDS = { "TOP CORNER", "HANDS OS", "SIX A SIDE", "PLAY FAIR" }
local BC = { 0x1C9AD6, 0xF2604D, 0xFFAE00, 0x2FA866 }
local function stadium()
  rect(0, 0, 800, 42, DARK)
  local off = (-cx * 12.7) % 1200
  for i = 0, 11 do
    local x = floor(off + i * 100) if x >= 1200 - 100 then x = x - 1200 end
    if x > -100 and x < 800 then
      local y = 40
      if cheer > 0 then y = y - floor(abs(sin(T * 9 + i * 1.3)) * 7 * min(1, cheer)) end
      if y < 40 then rect(x, 132, 100, 8, DARK) end
      sprite(crowd, 12, i, x, y)
    end
  end
  local _, yb, s = pr(0, 22) yb = floor(yb)            -- boards behind the far line
  for i = -5, 5 do
    local x = 400 + (i * 11 - 5.5 - cx) * s
    if x < 800 and x + 11 * s > 0 then
      local k = (i + 8) % 4 + 1
      rect(x, 136, 11 * s + 1, yb - 134, BC[k]) mid(BOARDS[k], x + 5.5 * s, 136 + (yb - 134) / 2, 15, k == 3 and INK or WHITE)
    end
  end
  local y1 = yb + (468 - yb) // 3 * 3
  rect(0, y1, 800, 480 - y1, G3)
  for y = yb, y1 - 3, 3 do                              -- mown stripes
    local s = (y + 1.5 - HZ) / H
    local a, b = floor(400 + (-PX - 1 - cx) * s), floor(400 + (PX + 1 - cx) * s)
    if a > 0 then rect(0, y, a, 3, G3) else a = 0 end
    if b < 800 then rect(b, y, 800 - b, 3, G3) else b = 800 end
    local w = s * 68 / 14
    local n = floor((a - 400 + (PX + 1 + cx) * s) / w)
    local x = 400 + (-PX - 1 - cx) * s + n * w
    while x < b do                                      -- every pixel only once: that keeps it fast
      local l, e = max(a, floor(x)), min(b, floor(x + w))
      rect(l, y, e - l, 3, n % 2 == 0 and G1 or G2)
      x, n = x + w, n + 1
    end
  end
  seg(-PX, PZ, PX, PZ) seg(-PX, -PZ, PX, -PZ)
  seg(-PX, -PZ, -PX, PZ) seg(PX, -PZ, PX, PZ) seg(0, -PZ, 0, PZ)
  if abs(cx) < 20 then arc(0, 0, 6, 0, 2 * pi, 22) end
  for d = -1, 1, 2 do
    if cx * d > -14 then
      seg(d * PX, 10, d * (PX - 10), 10) seg(d * PX, -10, d * (PX - 10), -10) seg(d * (PX - 10), -10, d * (PX - 10), 10)
      arc(d * (PX - 8), 0, 4.5, d > 0 and pi - 1.1 or -1.1, d > 0 and pi + 1.1 or 1.1, 6)
      local x, y, s = pr(d * (PX - 8), 0) circle(x, y, s * .14, WHITE, .8)
      for q = -1, 1, 2 do arc(d * PX, q * PZ, 1, d > 0 and pi or 0, d > 0 and pi - q * -pi / 2 or -q * pi / 2, 3) end
    end
  end
end
local function goalBack(d)           -- net and far post
  local w = wob > 0 and (B.x > 0) == (d > 0) and sin(T * 30) * wob * .35 or 0
  local fx, bx = d * PX, d * (PX + 2 + w)
  local n = NIGHT and 0xB8C4D8 or 0xEEF2F8
  for i = 0, 6 do
    local z = -GW + i * GW / 3
    local a, b = pr(bx, z) local c, e = pr(bx, z, GH * .8) local f, h = pr(fx, z, GH)
    line(a, b, c, e, 1.2, n, .5) line(c, e, f, h, 1.2, n, .5)
  end
  for i = 0, 3 do
    local h = GH * .8 * i / 3
    local a, b = pr(bx, -GW, h) local c, e = pr(bx, GW, h) line(a, b, c, e, 1.2, n, .5)
    local f, q = pr(fx, GW, h) line(c, e, f, q, 1.2, n, .45)
  end
  local a, b, s = pr(fx, GW) local c, e = pr(fx, GW, GH) line(a, b, c, e, s * .2, WHITE)
end
local function goalFront(d)          -- near post and bar
  local fx, bx = d * PX, d * (PX + 2)
  for i = 0, 3 do
    local h = GH * .8 * i / 3
    local a, b = pr(bx, -GW, h) local c, e = pr(fx, -GW, h) line(a, b, c, e, 1.2, 0xEEF2F8, .4)
  end
  local a, b, s = pr(fx, -GW) local c, e = pr(fx, -GW, GH) local f, h = pr(fx, GW, GH)
  line(c, e, f, h, s * .18, WHITE) line(a, b, c, e, s * .22, WHITE)
end
-- one player: feet at x, y. u: pixels for one step of the pitch
local function figure(p, x, y, u, k)
  local shirt, stripe, shorts, socks = k[1], k[2], k[3], k[4]
  if p.gk then shirt, stripe, shorts, socks = p.t == 1 and 0xF08A24 or 0xB05BD0, nil, 0x20242E, p.t == 1 and 0xF08A24 or 0xB05BD0 end
  local shade = dim(shirt, .8)
  if p.slide > 0 or p.dive or p.stun > .3 and (p.v or 0) < 1 and p.down then      -- lying down
    local lx, lz = p.fx, p.fz * -.55
    if p.dive and abs(lz) < .3 then lz = .3 end
    local up = p.dive and sin(clamp(p.dive / .5, 0, 1) * pi) * .8 or 0
    rrect(x - u * .9, y - u * .15, u * 1.8, u * .34, u * .17, 0, .28)
    local s = p.dive and 1 or -1                                     -- the keeper goes head first, a slide feet first
    local ax, ay = x - lx * u * .8 * s, y - (.35 + up) * u - lz * u * .8 * s
    local bx, by = x + lx * u * .45 * s, y - (.5 + up) * u + lz * u * .45 * s
    line(ax, ay - u * .08, x, y - (.45 + up) * u, u * .26, p.skin) line(ax, ay + u * .1, x, y - (.35 + up) * u, u * .26, socks)
    line(x - lx * u * .1 * s, y - (.45 + up) * u, bx, by, u * .62, shirt)
    if p.dive then line(bx, by, bx + lx * u * .8, by + lz * u * .9, u * .2, shade) circle(bx + lx * u * .8, by + lz * u * .9, u * .15, WHITE) end
    circle(bx + lx * u * .5 * s, by + lz * u * .5 * s - u * .08, u * .3, p.hair) circle(bx + lx * u * .55 * s, by + lz * u * .5 * s, u * .23, p.skin)
    return
  end
  local run = min(1, (p.v or 0) / 5)
  local sw = sin(p.ph) * run
  local fx, fz = p.fx, p.fz
  rrect(x - u * .55, y - u * .13, u * 1.1, u * .3, u * .15, 0, .28)
  if p.boost and run > .5 then       -- the booster leaves a trail
    for i = 1, 3 do line(x - fx * u * (.5 + i * .3), y - u * i * .5, x - fx * u * (1.1 + i * .35), y - u * i * .5, u * .1, AMB, .7) end
  end
  if p.jump then y = y - p.jump * u end
  local bob = abs(cos(p.ph)) * run * .09 * u
  local hy = y - u * .95 - bob
  for q = -1, 1, 2 do                                                -- legs
    local s = sw * q
    if p.kick and q == 1 then s = .5 + (.25 - p.kick) * 3 end
    local ox, oy = x + q * u * .17 * (1 - abs(fx) * .5) + fx * s * u * .5, y - fz * s * u * .25 - max(0, -s) * u * .28
    local kx, ky = (x + q * u * .15 + ox) / 2 + fx * u * .1 * run, (hy + oy) / 2
    line(x + q * u * .15, hy, kx, ky, u * .22, p.skin) line(kx, ky, ox, oy - u * .1, u * .2, socks)
    line(ox - fx * u * .04, oy - u * .05, ox + fx * u * .15, oy - u * .04, u * .16, 0x181A22)
  end
  local lean = fx * run * u * .12
  local ty = y - u * 1.95 - bob
  local arm = p.hands and 1 or 0
  for q = -1, 1, 2 do                                                -- arms
    local ax, ay = x + lean + q * u * .36, ty + u * .22
    local hx, h2 = ax + q * u * .14 - fx * sw * q * u * .42, ay + u * .58 - abs(sw) * u * .12
    if arm == 1 then hx, h2 = ax + q * u * .3, ay - u * .75
    elseif p.show and q == 1 then
      hx, h2 = ax + u * .12, ay - u * .95
      rrect(hx - u * .2, h2 - u * .62, u * .42, u * .6, u * .06, p.show == "red" and 0xE5243B or 0xFFD21F)
    end
    line(ax, ay, (ax + hx) / 2, (ay + h2) / 2, u * .22, shade) line((ax + hx) / 2, (ay + h2) / 2, hx, h2, u * .17, p.gk and WHITE or p.skin)
  end
  rrect(x - u * .33, hy - u * .22, u * .66, u * .45, u * .14, shorts)
  rrect(x - u * .4 + lean * .7, ty, u * .8, u * .95, u * .22, shirt)
  if stripe then for i = -1, 1 do rect(x + lean * .7 + i * u * .25 - u * .06, ty + u * .06, u * .13, u * .85, stripe) end end
  local cxh, cyh = x + lean * 1.3, ty - u * .2
  circle(cxh, cyh, u * .32, p.hair)
  if fz < .55 then circle(cxh + fx * u * .09, cyh + u * .07, u * .25, p.skin) end
end
local function ball()
  local x, y, s = pr(B.x, B.z) local _, yb = pr(B.x, B.z, B.h + .3)
  local r = s * .36
  rrect(x - r * 1.1, y - r * .3, r * 2.2, r * .7, r * .35, 0, .3 / (1 + B.h * .3))
  local v = abs(B.vx) + abs(B.vz)
  if not B.owner and v > 17 then for i = 1, 3 do local a, b = pr(B.x - B.vx * .014 * i, B.z - B.vz * .014 * i, max(0, B.h + .3 - B.vh * .014 * i)) circle(a, b, r * (1 - i * .18), WHITE, .32 - i * .08) end end
  circle(x, yb, r + 1, 0x20242E) circle(x, yb, r, 0xFCFCFA)
  for i = 0, 2 do
    local a = B.roll + i * 2.1
    circle(x + cos(a) * r * .55, yb + sin(a) * r * .55, r * .24, 0x20242E)
  end
end
local order = {}
local REF = { 0x35D0E0, nil, 0x181A22, 0x181A22 }
local function match()
  stadium()
  goalBack(-1) goalBack(1)
  local n = 0
  for _, p in ipairs(all) do n = n + 1 order[n] = p p.hands = S.mode == "goal" and p.t == S.scored end
  n = n + 1 order[n] = R
  for i = n + 1, #order do order[i] = nil end
  for i = 2, n do                    -- the far ones first
    local p, j = order[i], i - 1
    while j > 0 and order[j].z < p.z do order[j + 1] = order[j] j = j - 1 end
    order[j + 1] = p
  end
  local done, front = false, false
  for i = 1, n + 1 do
    local p = order[i]
    local z = i <= n and p.z or -99
    if not front and z < -GW and B.z >= -GW and not done then ball() done = true end
    if not front and z < -GW then goalFront(-1) goalFront(1) front = true end
    if not done and z < B.z then ball() done = true end
    if i <= n then
      local x, y, u = pr(p.x, p.z) u = u * BIG
      if x > -60 and x < 860 then
        if p == me and S.mode ~= "goal" and S.mode ~= "card" then
          rrect(x - u * .85, y - u * .3, u * 1.7, u * .62, u * .31, AMB, .75) rrect(x - u * .66, y - u * .21, u * 1.32, u * .44, u * .22, G1)
        end
        figure(p, x, y, u, p == R and REF or S.kit[p.t])
        if S.mode == "card" and p == S.bad then local w = textw(p.short, 17) + 18 rrect(x - w / 2, y + 8, w, 23, 11, 0x0B1220) mid(p.short, x, y + 19, 17, WHITE) end
        if p == me and S.mode ~= "goal" and S.mode ~= "card" then
          local t = y - u * 2.95 - abs(sin(T * 4)) * 4 tri(x - 9, t - 11, x + 9, t - 11, x, t, auto and WHITE or AMB)
          local w = textw(p.short, 15) + 14
          t = max(100, t - 24) rrect(x - w / 2, t - 10, w, 20, 10, 0x0B1220) mid(p.short, x, t, 15, auto and WHITE or AMB)
        end
      end
    end
  end
  if B.owner and B.owner.gk then ball() end
end

-- 11. FLAGS, SCORE, MENU --------------------------------------------
local function flag(i, x, y, w, h)
  local function v(a, b, c) rect(x, y, w / 3 + 1, h, a) rect(x + w / 3, y, w / 3 + 1, h, b) rect(x + w * 2 / 3, y, w / 3, h, c) end
  local function r(a, b, c) rect(x, y, w, h / 3 + 1, a) rect(x, y + h / 3, w, h / 3 + 1, b) rect(x, y + h * 2 / 3, w, h / 3, c) end
  rect(x - 1, y - 1, w + 2, h + 2, 0x8894A8)
  if i == 1 then rect(x, y, w, h, 0x006A4E) circle(x + w * .45, y + h / 2, h * .32, 0xF42A41)
  elseif i == 2 then r(0x74ACDF, WHITE, 0x74ACDF) circle(x + w / 2, y + h / 2, h * .11, 0xF6B40E)
  elseif i == 3 then
    rect(x, y, w, h, 0x009C3B) tri(x + w * .1, y + h / 2, x + w / 2, y + h * .12, x + w * .9, y + h / 2, 0xFFDF00) tri(x + w * .1, y + h / 2, x + w / 2, y + h * .88, x + w * .9, y + h / 2, 0xFFDF00)
    circle(x + w / 2, y + h / 2, h * .23, 0x002776)
  elseif i == 4 then r(0x15151A, 0xDD0000, 0xFFCE00)
  elseif i == 5 then v(0x0055A4, WHITE, 0xEF4135)
  elseif i == 6 then rect(x, y, w, h, WHITE) circle(x + w / 2, y + h / 2, h * .3, 0xBC002D)
  elseif i == 7 then v(0x008751, WHITE, 0x008751)
  else rect(x, y, w, h, WHITE) rect(x + w * .42, y, w * .16, h, 0xCE1124) rect(x, y + h * .38, w, h * .24, 0xCE1124) end
end
local function board()               -- the score at the top
  local a, b = TEAMS[S.id[1]], TEAMS[S.id[2]]
  rrect(232, 8, 336, 52, 16, 0x0B1220) rrect(354, 8, 92, 52, 12, AMB)
  flag(S.id[1], 246, 22, 36, 24) flag(S.id[2], 518, 22, 36, 24)
  mid(a[2], 318, 34, 25, WHITE) mid(b[2], 482, 34, 25, WHITE)
  rect(290, 50, 56, 4, S.kit[1][1]) rect(454, 50, 56, 4, S.kit[2][1])
  mid(S.g[1] .. " - " .. S.g[2], 400, 34, 33, INK)
  local m = S.gold and "Golden goal" or min(90, floor(S.clock / HALF * 45) + 1) .. "'"
  local w = textw(m, 17) + 26
  rrect(400 - w / 2, 63, w, 24, 12, 0x0B1220) mid(m, 400, 75, 17, WHITE)
  for t = 1, 2 do for i, c in ipairs(S.cards[t]) do           -- the cards so far
    rrect(t == 1 and 236 + i * 13 or 552 - i * 13, 64, 10, 14, 2, c == "red" and 0xE5243B or 0xFFD21F)
  end end
  if S.cup then rrect(664, 12, 124, 30, 15, 0x0B1220) mid(ROUNDS[S.cup], 726, 27, 15, AMB) end
end
local function banner(s, size, c, y)
  local w = textw(s, size) + 70
  rrect(400 - w / 2, y - size * .8, w, size * 1.6, size * .5, 0x0B1220) mid(s, 400, y, size, c)
end
local function hint()
  if seen > 2 or S.half > 1 or S.mode ~= "play" or not me then return end
  local s
  if B.owner == me then s = B.x > 8 and "Press SHOOT, or flick at the goal" or not stick and "Touch the left side to move" or "Point at a friend and press PASS"
  elseif B.owner and B.owner.t == 2 then s = "SWITCH your player, then TACKLE" end
  if s then local w = textw(s, 20) + 44 rrect(260 - w / 2, 440, w, 34, 17, 0x0B1220) mid(s, 260, 457, 20, WHITE) end
end
local function buttons(dt)
  local mine = B.owner and B.owner.t == 1 or auto or S.mode == "ready" and S.taker and S.taker.t == 1
  local w = { mine and "PASS" or "SWITCH", mine and "SHOOT" or "TACKLE", "BOOST" }
  local c = { BLU, mine and GRN or COR, AMB }
  for i = 1, 3 do
    local b = BUT[i]
    lit[i] = max(0, lit[i] - dt)
    local off = i < 3 and auto or i == 3 and S.energy < .2 and not S.fast
    circle(b[1], b[2], b[3] + 3, lit[i] > 0 and WHITE or 0x0B1220)
    circle(b[1], b[2], b[3], off and 0x3A4458 or c[i])
    mid(w[i], b[1], b[2] - (i == 3 and 7 or 0), 17, (off or i == 1) and WHITE or INK)
  end
  local b = BUT[3]                   -- how much boost is left
  rrect(b[1] - 28, b[2] + 9, 56, 10, 5, 0x0B1220)
  if S.energy > .08 then rrect(b[1] - 26, b[2] + 11, 52 * S.energy, 6, 3, S.fast and WHITE or 0x5FE08A) end
end
local function joystick()
  if not stick then return end
  local dx, dy = stick.x - stick.ox, stick.y - stick.oy
  circle(stick.ox, stick.oy, 64, 0x0B1220, .35) circle(stick.ox, stick.oy, 56, WHITE, .16)
  circle(stick.ox + dx, stick.oy + dy, 29, 0x0B1220, .5) circle(stick.ox + dx, stick.oy + dy, 26, auto and 0xA8B4C8 or WHITE)
end
local function start_match(cup)
  screen = "match"
  local lv = cup and stage or level
  local foe
  if cup then foe = foes[stage] else repeat foe = rnd(#TEAMS) until foe ~= team end
  begin(team, foe, lv, cup and stage or nil)
  S.levelno = lv
  seen = seen + 1 store()
  hands, stick = {}, nil
  P.on = false
  play("crowd", .35, true)
end
local function draw_foes()           -- three different teams for a new cup
  local l = {}
  for i = 1, #TEAMS do if i ~= team then l[#l + 1] = i end end
  for i = 1, 3 do foes[i] = table.remove(l, rnd(#l)) end
  stage = 1
end
local hero = { t = 1, i = 9, gk = false, fx = .35, fz = -.9, ph = 0, v = 0, slide = 0, stun = 0, skin = SKIN[2], hair = HAIR[1] }
local function arrow(x, y, d)        -- true when it is pressed
  local hit = button(x, y, 60, 76, nil, LINE, nil, nil, 20)
  tri(x + 30 + d * 11, y + 38, x + 30 - d * 8, y + 22, x + 30 - d * 8, y + 54, TXT)
  return hit
end
local function menu(dt)
  hero.ph, hero.v = hero.ph + dt * 7, 2.2
  text("Top Corner", 100, 14, 48, WHITE)
  if cups > 0 then local s = cups .. (cups == 1 and " cup won" or " cups won") local w = textw(s, 20) + 40 rrect(780 - w, 22, w, 40, 20, AMB) mid(s, 780 - w / 2, 42, 20, INK) end
  -- your team
  rrect(24, 100, 360, 360, 30, ROW)
  local k = TEAMS[team]
  rrect(114, 304, 180, 44, 22, G1) rrect(134, 312, 140, 28, 14, G2)
  figure(hero, 204, 328, 82, { k[3], k[4], k[5], k[6] })
  local ex, ey = 204 + 82 * (.032 + .09 * .35), 328 - 82 * 2.15 - abs(cos(hero.ph)) * 82 * .04      -- his face
  circle(ex - 7, ey - 4, 3.2, INK) circle(ex + 11, ey - 4, 3.2, INK) line(ex - 3, ey + 8, ex + 2, ey + 10, 2.4, INK, .7) line(ex + 2, ey + 10, ex + 7, ey + 8, 2.4, INK, .7)
  local go = 0
  if arrow(38, 210, -1) then go = -1 end
  if arrow(310, 210, 1) then go = 1 end
  if go ~= 0 then
    team, stage = (team - 1 + go) % #TEAMS + 1, 0
    hero.skin, hero.hair = SKIN[team % 6 + 1], HAIR[team % 6 + 1]
    tone(500, 650, 50, 0, .2) store()
  end
  local w = textw(k[1], 33) + 60
  flag(team, 204 - w / 2, 384, 48, 32) text(k[1], 204 - w / 2 + 60, 380, 33, TXT)
  for i = 1, #TEAMS do circle(204 + (i - (#TEAMS + 1) / 2) * 18, 438, i == team and 6 or 4, i == team and AMB or LINE) end
  -- what to play
  rrect(404, 100, 372, 360, 30, ROW)
  if button(424, 120, 332, 104, nil, AMB, nil, nil, 26) then
    if stage == 0 then draw_foes() end
    start_match(true) return
  end
  mid(stage > 0 and "Continue the cup" or "Play the cup", 590, 156, 28, INK)
  mid(stage > 0 and ROUNDS[stage] .. " v " .. TEAMS[foes[stage]][1] or "Three matches to the trophy", 590, 192, 20, INK)
  if button(424, 236, 332, 84, nil, BLU, nil, nil, 26) then start_match() return end
  mid("Friendly", 590, 264, 28, WHITE) mid("One match, any team", 590, 296, 17, WHITE)
  for i = 1, 3 do
    if button(424 + (i - 1) * 113, 332, 106, 48, LEVELS[i].n, i == level and TXT or LINE, i == level and ROW or TXT, 20, 18) then level = i tone(500, 650, 50, 0, .2) store() end
  end
  mid("Left side: joystick. Buttons:", 590, 408, 17, TX2)
  mid("pass, shoot, switch, tackle, boost.", 590, 434, 17, TX2)
end

-- 12. EVERY PICTURE -------------------------------------------------
function Start()
  restore()
  crowd = image("crowd.png")
  if sound then for _, n in ipairs { "crowd", "roar", "ooh", "whistle", "fulltime" } do snd[n] = sound(n .. ".wav") end end
  hero.skin, hero.hair = SKIN[team % 6 + 1], HAIR[team % 6 + 1]
  begin(team, team % #TEAMS + 1, 2, nil, true)
end
local kept = nil                     -- which background is kept: "card" or "menu"
local idle = 0
function Frame(dt)
  dt = min(dt, .1)
  if card then                       -- the match stands still behind the card
    if kept == "card" then paste() else match() board() grab() kept = "card" end
    sparks(.02) return
  end
  if S.next then start_match(S.cup) end
  if idle >= 20 and P.on then P.sx = -99 end      -- the touch that wakes the menu presses nothing
  idle = (P.on or P.rel or screen == "match") and 0 or idle + dt
  if screen == "menu" and idle < 20 then
    if kept == "menu" then paste() else cx = 0 stadium() goalBack(-1) goalBack(1) goalFront(-1) goalFront(1) grab() kept = "menu" end
    menu(dt) return
  end
  kept = nil
  if screen == "match" and dt > 0 then fingers() end
  if dt > 0 then
    local n = dt > .05 and 2 or 1    -- a slow board gets two small steps instead of a big one
    for _ = 1, n do if not card then rules(dt / n) end end
  end
  match()
  if screen == "menu" then           -- nobody touched it for a while: the computer plays against itself
    board() banner("Touch to play", 25, WHITE, 430) return
  end
  board()
  if S.mode == "goal" then
    local k = min(1, (5.2 - S.wait) * 5)
    rrect(400 - 300 * k, 90, 600 * k, 66, 24, S.scored == 1 and AMB or 0x0B1220)
    if k == 1 then
      local c = S.scored == 1 and INK or WHITE
      mid("GOAL!", 220, 123, 48, c)
      mid((S.og and "Own goal" or S.by.name) .. "  " .. S.when, 500, 123, 22, c)
    end
  elseif S.mode == "card" then
    if S.wait < 2.7 then
      rrect(100, 90, 600, 66, 24, 0x0B1220)
      rrect(128, 101, 30, 44, 5, S.card == "red" and 0xE5243B or 0xFFD21F)
      mid(S.card == "red" and (S.second and "Second yellow: off!" or "Red card: off!") or "Yellow card", 300, 123, 24, WHITE)
      mid(S.bad.name, 560, 123, 22, AMB)
    else banner("Foul!", 33, WHITE, 123) end
  elseif S.say then banner(S.say, 33, S.say == "Next goal wins" and AMB or WHITE, 118) end
  hint()
  if S.mode == "play" or S.mode == "ready" then joystick() buttons(dt) end
  sparks(dt)
end
function Back()                      -- from a match to the menu, from the menu out
  if screen == "match" then
    card, S.next, hands, stick = nil, nil, {}, nil
    screen = "menu"
    if stopsound then stopsound() end
    begin(team, team % #TEAMS + 1, 2, nil, true)
    return true
  end
  return false
end
