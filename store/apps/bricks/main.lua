local B,pad,balls,drops,score,best,lives,level,stuck,wide
local W0,H0,CO=66,26,{COR,AMB,GRN,BLU,0xB06BE0,CRM}
local MAPS={
 {"1111111111","2222222222","3333333333","4444444444"},
 {"1.1.1.1.1.",".2.2.2.2.2","3.3.3.3.3.",".4.4.4.4.4","5.5.5.5.5."},
 {"....11....","...2222...","..333333..",".44444444.","5555555555"},
 {"1111111111","1........1","1.222222.1","1.2....2.1","1.222222.1"},
 {"66..66..66","55..55..55","4444444444","33..33..33","22..22..22"},
 {".11....11.","1111..1111","2222222222",".33333333.","..444444..","...5555..."}}
local function serve() balls={{x=pad,y=424,vx=0,vy=0}} stuck=true drops={} wide=0 end
local function build() B={} local m=MAPS[(level-1)%#MAPS+1] for r=1,#m do for c=1,10 do local k=tonumber(m[r]:sub(c,c)) if k then B[#B+1]={x=46+(c-1)*71,y=96+(r-1)*31,c=CO[k],n=(level>#MAPS or r==1 and level>2) and 2 or 1} end end end serve() end
local function new() score=0 lives=3 level=1 pad=400 build() end
function Start() best=tonumber(load() or "0") or 0 pad=400 new() end
local lx function Down(x) lx=x end
function Move(x) local h=(wide>0 and 90 or 62) pad=max(h+10,min(790-h,pad+(x-lx)*1.25)) lx=x end
function Up() if stuck then stuck=false local v=330+level*18 balls[1].vx=v*.45*(rnd(2)*2-3) balls[1].vy=-v tone(300,600,80,0,.3) end end
local function finish() local r=score>best if r then best=score save(tostring(best)) end result(r and "New best!" or "Game over",score.." points, level "..level,r and AMB or COR,new) card.icon=r and "*" or "!" end
local function hit(i) local b=B[i] b.n=b.n-1 b.f=1 score=score+10 tone(500+(6-(b.y-96)/31)*70,nil,50,0,.28) if b.n<=0 then burst(b.x+33,b.y+13,b.c,8) if rnd(9)==1 then drops[#drops+1]={x=b.x+33,y=b.y+13,k=rnd(3)} end B[i]=B[#B] B[#B]=nil end end
local function step(dt)
  local hw=wide>0 and 90 or 62
  for i=#balls,1,-1 do local b=balls[i]
    if stuck then b.x=pad b.y=424 else
      b.x=b.x+b.vx*dt for j=#B,1,-1 do local k=B[j] if b.x+9>k.x and b.x-9<k.x+W0 and b.y+9>k.y and b.y-9<k.y+H0 then b.vx=-b.vx b.x=b.vx>0 and k.x+W0+9.5 or k.x-9.5 hit(j) break end end
      b.y=b.y+b.vy*dt for j=#B,1,-1 do local k=B[j] if b.x+9>k.x and b.x-9<k.x+W0 and b.y+9>k.y and b.y-9<k.y+H0 then b.vy=-b.vy b.y=b.vy>0 and k.y+H0+9.5 or k.y-9.5 hit(j) break end end
      if b.x<11 then b.x=11 b.vx=abs(b.vx) tone(240,nil,30,0,.15) elseif b.x>789 then b.x=789 b.vx=-abs(b.vx) tone(240,nil,30,0,.15) end
      if b.y<91 then b.y=91 b.vy=abs(b.vy) end
      if b.vy>0 and b.y>426 and b.y<450 and abs(b.x-pad)<hw+9 then local v=min((b.vx*b.vx+b.vy*b.vy)^.5*1.012,720) local a=(b.x-pad)/(hw+9)*1.05 b.vx=v*sin(a) b.vy=-v*cos(a) b.y=426 tone(330,420,50,0,.3) end
      if b.y>500 then table.remove(balls,i) end
    end end
  for i=#drops,1,-1 do local d=drops[i] d.y=d.y+170*dt if d.y>426 and d.y<456 and abs(d.x-pad)<hw+16 then tone(500,1000,160,0,.3) table.remove(drops,i)
      if d.k==1 then wide=14 elseif d.k==2 then lives=min(lives+1,5) else for q=1,2 do local b=balls[1] if b and #balls<6 then balls[#balls+1]={x=b.x,y=b.y,vx=b.vx*(q==1 and -.8 or .4)+40,vy=-abs(b.vy)-20} end end end
    elseif d.y>490 then table.remove(drops,i) end end
  if #balls==0 then lives=lives-1 tone(260,70,350,.3,.4) if lives<=0 then finish() balls={} else serve() end end
  if #B==0 then level=level+1 score=score+100 tone(500,1200,350,0,.35) build() end
end
function Frame(dt)
  if dt>0 then wide=max(0,wide-dt) local n=max(1,floor(dt*140)) for i=1,n do if not card then step(dt/n) end end end
  cls(BG) title("Brick Pop") local x=chip(788,best,"Best") x=chip(x,score,"Score",AMB) x=chip(x,level,"Level") for i=1,lives do circle(x-20-(i-1)*26,42,9,COR) end
  rect(0,80,800,2,LINE)
  for i=1,#B do local b=B[i] b.f=max(0,(b.f or 0)-.08) rrect(b.x,b.y,W0,H0,8,blend(b.c,0xFFFFFF,b.f)) rrect(b.x+6,b.y+4,W0-12,5,2.5,0xFFFFFF,.28) if b.n>1 then rrect(b.x+25,b.y+13,16,5,2.5,INK,.6) end end
  local hw=wide>0 and 90 or 62 rrect(pad-hw,434,hw*2,18,9,wide>0 and BLU or TXT) rrect(pad-hw+12,437,hw*2-24,4,2,0xFFFFFF,.35)
  local DC,DL={BLU,COR,AMB},{"W","+","3"} for i=1,#drops do local d=drops[i] circle(d.x,d.y,17,DC[d.k]) mid(DL[d.k],d.x,d.y,20,INK) end
  for i=1,#balls do local b=balls[i] circle(b.x,b.y,9,AMB) circle(b.x-3,b.y-3,2.5,0xFFFFFF,.8) end
  sparks(max(dt,card and .016 or 0))
  if stuck and not card then mid("Slide to aim, let go to serve",400,340,20,TX2) end
end
