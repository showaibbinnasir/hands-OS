-- Small helpers shared by the store's own apps: colors, buttons, a result card. An app defines Start, Frame(dt), and if it likes Down, Move, Up, Back.
AMB,CRM,TAU,BLU,COR,GRN,INK=0xFFAE00,0xEDE6DB,0xC4BAB3,0x1C9AD6,0xF2604D,0x2FA866,0x17130B
NIGHT=night()
BG=NIGHT and 0x090D18 or 0xE9EEF5   ROW=NIGHT and 0x1A2133 or 0xFFFFFF   LINE=NIGHT and 0x2A3247 or 0xD3DAE5
TXT=NIGHT and 0xFFFFFF or 0x111828  TX2=NIGHT and 0x9AA5BC or 0x5A6579
floor,abs,min,max,rnd,sin,cos,pi=math.floor,math.abs,math.min,math.max,math.random,math.sin,math.cos,math.pi
P={on=false,rel=false,x=-99,y=-99,sx=-99,sy=-99}
function down(x,y) P.on=true P.x=x P.y=y P.sx=x P.sy=y if Down and not card then Down(x,y) end end
function move(x,y) P.x=x P.y=y if Move and not card then Move(x,y) end end
function up(x,y) P.on=false P.rel=true if Up and not card then Up(x,y) end end
function inside(x,y,bx,by,w,h) return x>=bx and x<bx+w and y>=by and y<by+h end
function dim(c,k) return floor((c>>16)*k)<<16|floor((c>>8&255)*k)<<8|floor((c&255)*k) end
function blend(a,b,t) local function f(s) local x,y=a>>s&255,b>>s&255 return floor(x+(y-x)*t)<<s end return f(16)|f(8)|f(0) end
function mid(s,x,y,size,c,a) text(s,x,y-size*0.61,size,c,"center",a) end
-- true once, when it was pressed and let go inside
function button(x,y,w,h,s,c,tc,size,r)
  local hit=inside(P.sx,P.sy,x,y,w,h) and inside(P.x,P.y,x,y,w,h)
  rrect(x,y,w,h,r or h/2,(P.on and hit) and blend(c,INK,.25) or c)
  if s then mid(s,x+w/2,y+h/2,size or 22,tc or INK) end
  return P.rel and hit
end
function title(s) text(s,84,24,28,TXT) end
function chip(xr,s,label,c)           -- a value at the top, right edge at xr; returns the next right edge
  local w=max(textw(s,28),textw(label,15))+36 rrect(xr-w,12,w,60,20,c or ROW) mid(label,xr-w/2,26,15,c and INK or TX2) mid(s,xr-w/2,50,28,c and INK or TXT) return xr-w-10
end
function result(t,l,c,again) card={t=t,l=l,c=c or AMB,again=again,a=0} end
local parts={}
function burst(x,y,c,n) for i=1,n or 10 do if #parts>140 then return end local a,v=rnd()*6.28,60+rnd()*220 parts[#parts+1]={x,y,cos(a)*v,sin(a)*v,c,1,3+rnd()*5} end end
function sparks(dt)
  for i=#parts,1,-1 do local p=parts[i] p[1]=p[1]+p[3]*dt p[2]=p[2]+p[4]*dt p[4]=p[4]+300*dt p[6]=p[6]-dt*1.8
    if p[6]<=0 then parts[i]=parts[#parts] parts[#parts]=nil else circle(p[1],p[2],p[7]*p[6],p[5],p[6]) end end
end
function start() if Start then Start() end P.rel=false end
function back() if Back then return Back() end return false end
function frame(dt)
  Frame(card and 0 or dt)
  if card then
    card.a=min(card.a+dt*4,1) local e=1-(1-card.a)^3 rect(0,0,800,480,0x05070C,.62*e) local y=108+(1-e)*50
    rrect(190,y,420,264,34,ROW,e) circle(400,y+4,38,card.c,e) text(card.icon or "!",400,y-20,40,INK,"center",e)
    text(card.t,400,y+52,40,TXT,"center",e) text(card.l,400,y+106,20,TX2,"center",e)
    if card.a>=1 then if button(285,y+168,230,64,card.go or "Play again",card.c) then local f=card.again card=nil f() end end
  end
  P.rel=false
end
