-- Catch the falling circles. A small, complete game to start from: change anything.
local x, drops, score, best, wait, lives

local function new()
  drops, score, wait, lives = {}, 0, 0, 3
end

function Start()
  best = tonumber(load() or "0") or 0
  x = 400
  new()
end

function Down(px) x = px end
function Move(px) x = px end

local function over()
  if score > best then best = score save(tostring(best)) end
  tone(300, 80, 400, .3, .4)
  result("Game over", score .. " caught", COR, new)
end

function Frame(dt)
  -- new circles come faster and faster
  wait = wait - dt
  if wait <= 0 and dt > 0 then
    wait = max(.35, 1 - score * .02)
    drops[#drops + 1] = { x = rnd(60, 740), y = 90, v = 150 + score * 5, c = ({ AMB, BLU, GRN })[rnd(3)] }
  end
  for i = #drops, 1, -1 do
    local d = drops[i]
    d.y = d.y + d.v * dt
    if d.y > 410 and d.y < 440 and abs(d.x - x) < 80 then
      score = score + 1
      tone(500 + score * 10, 900, 70, 0, .3)
      burst(d.x, 415, d.c, 10)
      table.remove(drops, i)
    elseif d.y > 500 then
      lives = lives - 1
      table.remove(drops, i)
      if lives <= 0 then over() break end
    end
  end

  cls(BG)
  title("My Game")
  local r = chip(788, best, "Best")
  r = chip(r, score, "Score", AMB)
  for i = 1, lives do circle(r - 20 - (i - 1) * 26, 42, 9, COR) end
  for _, d in ipairs(drops) do circle(d.x, d.y, 18, d.c) circle(d.x - 5, d.y - 5, 5, 0xFFFFFF, .6) end
  rrect(x - 70, 420, 140, 24, 12, TXT)
  sparks(max(dt, card and .016 or 0))
end
