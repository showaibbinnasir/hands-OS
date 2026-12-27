local W,H,C,OX,OY=14,8,46,146,92
local G,first,left,flags,over,t,mode,best,press,BOMB,lost
local N=18
local NC={BLU,GRN,COR,0xB06BE0,AMB,0x2BB8B0,TXT,TX2}
local function at(x,y) if x>=0 and y>=0 and x<W and y<H then return G[y*W+x] end end
local function around(x,y,f) for j=y-1,y+1 do for i=x-1,x+1 do if (i~=x or j~=y) then local q=at(i,j) if q then f(q,i,j) end end end end end
local function new() G={} for i=0,W*H-1 do G[i]={n=0,a=0} end first=true left=W*H-N flags=0 over=false lost=nil t=0 mode=1 end
function Start() best=tonumber(load() or "0") or 0 new() end
local function lay(x,y) local k=0 while k<N do local a,b=rnd(0,W-1),rnd(0,H-1) local q=at(a,b) if not q.m and (abs(a-x)>1 or abs(b-y)>1) then q.m=true k=k+1 around(a,b,function(o) o.n=o.n+1 end) end end end
local function win() over=true tone(500,1300,500,0,.35) local s=floor(t) local r=best==0 or s<best if r then best=s save(tostring(best)) end for i=1,8 do burst(rnd(150,650),rnd(120,300),({AMB,COR,BLU,GRN})[rnd(4)],8) end result(r and "New best!" or "All clear!","Done in "..s.." seconds",GRN,new) card.icon="*" end
local function dig(x,y)
  local q=at(x,y) if q.o or q.f then return end
  if first then first=false lay(x,y) end
  if q.m then q.o=true over=true lost=1.4 tone(300,40,600,.7,.5) burst(OX+x*C+23,OY+y*C+23,COR,26) return end
  local S={{x,y}} while #S>0 do local p=table.remove(S) local c=at(p[1],p[2]) if not c.o and not c.f then c.o=true c.a=0 left=left-1 if c.n==0 then around(p[1],p[2],function(o,i,j) if not o.o and not o.m then S[#S+1]={i,j} end end) end end end
  tone(420,500,40,0,.25) if left==0 then win() end
end
local function flag(x,y) local q=at(x,y) if q.o then return end q.f=not q.f flags=flags+(q.f and 1 or -1) tone(q.f and 600 or 400,q.f and 760 or 320,60,0,.25) end
function Down(x,y) press=nil if over then return end local i,j=(x-OX)//C,(y-OY)//C if at(i,j) then press={i,j,0} end end
function Move(x,y) if press and ((x-OX)//C~=press[1] or (y-OY)//C~=press[2]) then press=nil end end
function Up() if press and not press[4] then local q=at(press[1],press[2])
    if q.o and q.n>0 then local f=0 around(press[1],press[2],function(o) if o.f then f=f+1 end end) if f==q.n then local x,y=press[1],press[2] around(x,y,function(o,i,j) if not over then dig(i,j) end end) end
    elseif mode==1 then dig(press[1],press[2]) else flag(press[1],press[2]) end end press=nil end
local function flagpic(x,y,k,c) c=c or INK rect(x-6*k,y-11*k,3*k,22*k,c) tri(x-3*k,y-11*k,x+11*k,y-5*k,x-3*k,y+1*k,COR) rrect(x-11*k,y+9*k,14*k,4*k,2*k,c) end
function Frame(dt)
  if not first and not over then t=min(999,t+dt) end
  if press and not press[4] and mode==1 then press[3]=press[3]+dt if press[3]>.38 then press[4]=true flag(press[1],press[2]) end end
  if lost and dt>0 then lost=lost-dt if lost<=0 then lost=nil result("Boom!",left.." safe squares were left",COR,new) end end
  cls(BG) title("Quiet Field") local x=chip(788,best>0 and best.." s" or "-","Best") x=chip(x,floor(t),"Seconds") chip(x,N-flags,"Mines",AMB)
  for m=1,2 do local y=m==1 and 130 or 270 local on=mode==m if button(22,y,100,120,nil,on and (m==1 and GRN or AMB) or ROW,nil,nil,28) and not over then mode=m end local c=on and INK or TX2
    if m==1 then ring(72,y+44,22,6,c) circle(72,y+44,7,c) else flagpic(72,y+44,1.5,c) end mid(m==1 and "Open" or "Flag",72,y+94,20,c) end
  mid("Hold a square",72,412,15,TX2) mid("to flag it",72,430,15,TX2)
  for j=0,H-1 do for i=0,W-1 do local q=at(i,j) local x,y=OX+i*C+2,OY+j*C+2 local z=C-4
      if q.o then q.a=min(1,q.a+dt*7) rrect(x,y,z,z,10,ROW,.45) if q.m then rrect(x,y,z,z,10,COR) circle(x+21,y+21,11,INK) elseif q.n>0 then mid(q.n,x+21,y+22,28,NC[q.n],q.a) end
      else local hit=press and press[1]==i and press[2]==j rrect(x,y,z,z,10,hit and BLU or (NIGHT and 0x33405E or 0xB9C6DA)) rrect(x+5,y+4,z-10,4,2,0xFFFFFF,.18)
        if over and q.m and not q.f then circle(x+21,y+21,10,INK) elseif q.f then rrect(x,y,z,z,10,AMB) flagpic(x+21,y+20,1) if over and not q.m then line(x+8,y+8,x+34,y+34,4,COR) end end end end end
  sparks(max(dt,card and .016 or 0))
end
