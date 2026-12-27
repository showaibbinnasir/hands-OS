local COLS={INK,0xFFFFFF,COR,AMB,GRN,BLU,0xB06BE0,TAU} local SZ={4,10,22,44}
local col,sz,paper,px,py,q,clear,ask,made=1,2,0xF7F4EE,nil,nil,{},true,false,false
local function paint(x,y) return x>84 end
function Down(x,y) if not ask and paint(x,y) then px,py=x,y q[#q+1]={x,y,x,y} made=true end end
function Move(x,y) if px and paint(x,y) then q[#q+1]={px,py,x,y} px,py=x,y end end
function Up() px=nil end
function Frame()
  if clear then cls(paper) grab() clear=false q={} else paste() end
  if #q>0 then for i=1,#q do local s=q[i] line(s[1],s[2],s[3],s[4],SZ[sz],COLS[col]) end q={} grab() end
  rect(0,0,84,480,BG)
  for i=1,8 do local y=76+(i-1)*31 local x=i%2==1 and 24 or 60 local yy=94+((i-1)//2)*40 if col==i then circle(x,yy,18,TXT) circle(x,yy,15,BG) end circle(x,yy,12.5,COLS[i]) if i==1 and NIGHT then ring(x,yy,12.5,1.5,TX2) end
    if P.rel and not ask and inside(P.sx,P.sy,x-18,yy-20,36,40) then col=i tone(500,nil,25,0,.2) end end
  rect(14,244,56,2,LINE)
  for i=1,4 do local yy=268+(i-1)*37 if sz==i then rrect(8,yy-18,68,36,18,AMB) end circle(42,yy,min(14,3+i*2.6),sz==i and INK or TX2) if P.rel and not ask and inside(P.sx,P.sy,0,yy-18,84,36) then sz=i tone(440,nil,25,0,.2) end end
  if button(8,422,68,44,"Clear",COR,INK,17) and not ask and made then ask=true P.rel=false end
  if ask then rect(0,0,800,480,0x05070C,.55) rrect(200,150,400,180,32,ROW) mid("Start with an empty page?",400,200,25,TXT)
    if button(226,248,166,58,"Keep it",TAU) then ask=false elseif button(408,248,166,58,"Clear",COR) then ask=false clear=true made=false end end
end
