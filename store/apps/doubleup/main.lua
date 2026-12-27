local ground local G,T,score,best,over,done,won
local X,Y,C,GAP=334,17,102,10
local COL={[2]=CRM,[4]=0xF6D9A0,[8]=0xFFC74D,[16]=AMB,[32]=0xFF8A3D,[64]=COR,[128]=0xD94F8A,[256]=0xA45BE0,[512]=0x5B6BE8,[1024]=BLU,[2048]=GRN,[4096]=0x0E7A55}
local function key(r,c) return r*4+c end
local function keep() local s=score..","..best for i=0,15 do s=s..","..(G[i] or 0) end save(s) end
local function add() local e={} for i=0,15 do if not G[i] then e[#e+1]=i end end if #e==0 then return end local i=e[rnd(#e)] G[i]=rnd(10)==1 and 4 or 2 T[#T+1]={v=G[i],a=i,b=i,new=true} end
local function still() T={} for i=0,15 do if G[i] then T[#T+1]={v=G[i],a=i,b=i} end end end
local function new() G={} T={} score=0 won=false add() add() done=0 keep() end
function Start()
  local s=load() best=0 G={} T={} score=0 done=1
  if s then local v={} for n in s:gmatch("%d+") do v[#v+1]=floor(tonumber(n)) end if #v==18 then score=v[1] best=v[2] for i=0,15 do if v[i+3]>0 then G[i]=v[i+3] end if (G[i] or 0)>=2048 then won=true end end still() end end
  if #T==0 then new() end
end
local function stuck() for i=0,15 do if not G[i] then return false end local r,c=i//4,i%4 if c<3 and G[i]==G[i+1] or r<3 and G[i]==G[i+4] then return false end end return true end
local function push(dx,dy)
  local N,L,moved,gain,big={}, {}, false,0,0
  for l=0,3 do
    local out,last=0,nil
    for k=0,3 do
      local q=(dx+dy>0) and 3-k or k local i=dx~=0 and key(l,q) or key(q,l)
      if G[i] then
        if last and N[last]==G[i] and not L[last] then N[last]=G[i]*2 L[last]=true gain=gain+N[last] big=max(big,N[last]) T[#T+1]={v=G[i],a=i,b=last,gone=true} moved=true
        else local o=(dx+dy>0) and 3-out or out last=dx~=0 and key(l,o) or key(o,l) N[last]=G[i] out=out+1 T[#T+1]={v=G[i],a=i,b=last} if last~=i then moved=true end end
      end
    end
  end
  if not moved then still() tone(140,nil,40,0,.15) return end
  G=N for i in pairs(L) do T[#T+1]={v=G[i],a=i,b=i,pop=true} end
  score=score+gain if score>best then best=score end add() done=0
  if gain>0 then tone(260+min(gain,1000),420+min(gain,1000),90,0,.3) else tone(200,240,40,0,.2) end keep()
  if big==2048 and not won then won=true result("2048!","You made it. Keep going?",GRN,function() end) card.icon="*" card.go="Keep going"
  elseif stuck() then result("No moves left",score.." points",COR,new) end
end
local sx,sy,used function Down(x,y) sx,sy=x,y used=false end
function Move(x,y) if used then return end local dx,dy=x-sx,y-sy if max(abs(dx),abs(dy))<34 then return end used=true T={} if abs(dx)>abs(dy) then push(dx>0 and 1 or -1,0) else push(0,dy>0 and 1 or -1) end end
local function pos(i) return X+GAP+(i%4)*(C+GAP),Y+GAP+(i//4)*(C+GAP)-2 end
local function tile(v,x,y,k) local s=C*k local c=COL[v] or 0x0E7A55 rrect(x+(C-s)/2,y+(C-s)/2,s,s,20*k,c) mid(v,x+C/2,y+C/2,k<.7 and 20 or v<100 and 48 or v<1000 and 40 or 33,v>=64 and 0xFFFFFF or INK) end
function Frame(dt)
  done=min(1,done+max(dt,card and .016 or 0)*7) local e=1-(1-done)^2
  if ground then paste() else                    -- what never changes is drawn once
    cls(BG) title("Double Up") text("Swipe to slide the tiles.",28,204,20,TXT) text("Two of the same become",28,234,20,TX2) text("one with double the value.",28,260,20,TX2)
    rrect(X-4,Y-6,4*(C+GAP)+GAP+8,4*(C+GAP)+GAP+8,30,ROW) for i=0,15 do local x,y=pos(i) rrect(x,y,C,C,20,LINE,.7) end grab() ground=true
  end
  rrect(28,100,150,76,24,AMB) mid("Score",103,120,17,INK) mid(score,103,150,28,INK) rrect(186,100,130,76,24,ROW) mid("Best",251,120,17,TX2) mid(best,251,150,28,TXT)
  if button(28,372,200,64,"New game",COR,INK) and not card then new() end
  for p=1,2 do for _,t in ipairs(T) do
    if p==1 and not t.new and not t.pop then local ax,ay=pos(t.a) local bx,by=pos(t.b) if not (t.gone and done>=1) then tile(t.v,ax+(bx-ax)*e,ay+(by-ay)*e,1) end
    elseif p==2 and t.new and done>.4 then local x,y=pos(t.b) tile(t.v,x,y,min(1,(done-.4)*1.7)) elseif p==2 and t.pop and done>.5 then local x,y=pos(t.b) tile(t.v,x,y,1+.14*sin((done-.5)*2*pi)) end end end
end
