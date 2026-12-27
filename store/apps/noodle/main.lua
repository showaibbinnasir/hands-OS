local C,GW,GH,OX,OY=28,26,13,36,92
local ground local S,dir,want,food,t,step,score,best,grow,bonus,wait
local function free() while true do local x,y=rnd(0,GW-1),rnd(0,GH-1) local ok=true for i=1,#S do if S[i][1]==x and S[i][2]==y then ok=false end end if ok then return {x,y,rnd(3)} end end end
local function new() S={} for i=0,3 do S[#S+1]={8-i,6} end dir={1,0} want={} t=0 step=.17 score=0 grow=0 wait=true food=free() end
function Start() best=tonumber(load() or "0") or 0 new() end
local sx,sy
function Down(x,y) sx,sy=x,y end
function Move(x,y)
  local dx,dy=x-sx,y-sy if abs(dx)<22 and abs(dy)<22 then return end
  local d=abs(dx)>abs(dy) and {dx>0 and 1 or -1,0} or {0,dy>0 and 1 or -1} sx,sy=x,y wait=false
  local l=want[#want] or dir if (d[1]==l[1] and d[2]==l[2]) or (d[1]==-l[1] and d[2]==-l[2]) then return end
  if #want<2 then want[#want+1]=d end
end
local function over()
  tone(320,60,420,.35,.4) for i=1,#S,2 do burst(OX+S[i][1]*C+14,OY+S[i][2]*C+14,GRN,4) end
  local r=score>best if r then best=score save(tostring(best)) end
  card=nil result(r and "New best!" or "Game over",score..(score==1 and " snack eaten" or " snacks eaten"),r and AMB or COR,new) card.icon=r and "*" or "!"
end
local function go()
  if #want>0 then dir=table.remove(want,1) end
  local h={S[1][1]+dir[1],S[1][2]+dir[2]}
  if h[1]<0 or h[2]<0 or h[1]>=GW or h[2]>=GH then return over() end
  for i=1,#S-(grow>0 and 0 or 1) do if S[i][1]==h[1] and S[i][2]==h[2] then return over() end end
  table.insert(S,1,h)
  if h[1]==food[1] and h[2]==food[2] then score=score+1 grow=grow+2 step=max(.075,step*.972) tone(520+score*8,900+score*8,90,0,.3) burst(OX+h[1]*C+14,OY+h[2]*C+14,AMB,12) food=free() end
  if grow>0 then grow=grow-1 else S[#S]=nil end
end
local FC={COR,AMB,0xB06BE0}
function Frame(dt)
  if not wait and dt>0 then t=t+dt while t>=step and not card do t=t-step go() end end
  if ground then paste() else                    -- the field never changes, so it is drawn once
    cls(BG) title("Noodle") rrect(OX-8,OY-8,GW*C+16,GH*C+16,22,ROW)
    for y=0,GH-1 do for x=y%2,GW-1,2 do rrect(OX+x*C,OY+y*C,C,C,6,LINE,.35) end end grab() ground=true
  end
  local x=chip(788,best,"Best") chip(x,score,"Snacks",AMB)
  local fx,fy=OX+food[1]*C+14,OY+food[2]*C+14 local b=sin(now()/220)*1.6 circle(fx,fy,10+b,FC[food[3]]) circle(fx-3,fy-4,3,0xFFFFFF,.7) line(fx+1,fy-9,fx+5,fy-15,3,GRN)
  local k=(wait or card) and 0 or min(t/step,1) local n=#S local px,py
  for i=n,1,-1 do                               -- the body slides from cell to cell
    local a=S[i] local ax,ay=a[1],a[2] local q=S[i+1] if q then ax=q[1]+(ax-q[1])*k ay=q[2]+(ay-q[2])*k end
    ax=OX+ax*C+14 ay=OY+ay*C+14 local w=i==1 and 24 or 21-6*(i/n)*(i/n) if q and px then line(px,py,ax,ay,w,blend(0x3CC47C,0x1F7A4A,i/n)) end px,py=ax,ay
  end
  circle(px,py,14,0x4BD68B) local d=dir local ex,ey=-d[2]*6,d[1]*6
  for s=-1,1,2 do circle(px+d[1]*4+ex*s,py+d[2]*4+ey*s,4.6,0xFFFFFF) circle(px+d[1]*6+ex*s,py+d[2]*6+ey*s,2.4,INK) end
  sparks(max(dt,card and .016 or 0))
  if wait then rrect(230,404,340,46,23,INK,.75) mid("Swipe anywhere to move",400,427,20,0xFFFFFF) end
end
