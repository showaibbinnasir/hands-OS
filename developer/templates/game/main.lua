-- MY GAME. Small, complete, and it already runs.
-- Change anything and save: it starts again by itself.
-- The screen is 800 x 480, and 0, 0 is the top left corner.
-- Everything you can use is in GUIDE.md.

-- 1. YOUR NUMBERS ---------------------------------------------------
-- the easiest things to change
local LIVES = 3
local SPEED = 150                    -- how fast the circles fall at the beginning
local WIDTH = 140                    -- how wide the bar is
local COLORS = { AMB, BLU, GRN }     -- also CRM, TAU and COR, or any color like 0xFF66CC

-- 2. WHAT THE GAME REMEMBERS WHILE IT RUNS --------------------------
local x, drops, score, best, wait, lives

local function new()                 -- a new round
  drops, score, wait, lives = {}, 0, 0, LIVES
end

function Start()                     -- once, when the game is opened
  best = tonumber(load() or "0") or 0
  x = 400
  new()
end

-- 3. THE FINGER -----------------------------------------------------
function Down(px, py) x = px end     -- touches the screen
function Move(px, py) x = px end     -- moves. There is also Up(px, py)

-- 4. THE RULES ------------------------------------------------------
local function over()
  if score > best then best = score save(tostring(best)) end
  tone(300, 80, 400, .3, .4)
  result("Game over", score .. " caught", COR, new)      -- the card at the end. Its button calls new
end

local function rules(dt)             -- dt: seconds since the last picture
  wait = wait - dt                   -- new circles come faster and faster
  if wait <= 0 and dt > 0 then
    wait = max(.35, 1 - score * .02)
    drops[#drops + 1] = { x = rnd(60, 740), y = 90, v = SPEED + score * 5, c = COLORS[rnd(#COLORS)] }
  end
  for i = #drops, 1, -1 do
    local d = drops[i]
    d.y = d.y + d.v * dt
    if d.y > 410 and d.y < 440 and abs(d.x - x) < WIDTH / 2 + 10 then      -- caught
      score = score + 1
      tone(500 + score * 10, 900, 70, 0, .3)
      burst(d.x, 415, d.c, 10)
      table.remove(drops, i)
    elseif d.y > 500 then                                                  -- missed
      lives = lives - 1
      table.remove(drops, i)
      if lives <= 0 then over() break end
    end
  end
end

-- 5. DRAWING --------------------------------------------------------
-- the whole screen, for every picture
function Frame(dt)
  rules(dt)

  cls(BG)
  title("My Game")
  local r = chip(788, best, "Best")
  r = chip(r, score, "Score", AMB)
  for i = 1, lives do circle(r - 20 - (i - 1) * 26, 42, 9, COR) end

  for _, d in ipairs(drops) do
    circle(d.x, d.y, 18, d.c)
    circle(d.x - 5, d.y - 5, 5, 0xFFFFFF, .6)
  end
  rrect(x - WIDTH / 2, 420, WIDTH, 24, 12, TXT)
  sparks(max(dt, card and .016 or 0))
end
