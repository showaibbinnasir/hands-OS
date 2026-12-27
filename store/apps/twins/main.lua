local IC,Q,open,wait,moves,left,best,lvl,t
local L={{4,2,"Easy"},{4,3,"Medium"},{6,4,"Hard"}}
local CO={AMB,COR,BLU,GRN,0xB06BE0,TAU}
local function keep() save(best[1]..","..best[2]..","..best[3]) end
local function deal(l) lvl=l local w,h=L[l][1],L[l][2] local n=w*h//2 local pick={} for i=0,17 do pick[#pick+1]=i end for i=18,2,-1 do local j=rnd(i) pick[i],pick[j]=pick[j],pick[i] end
  Q={} for i=1,n do for k=1,2 do Q[#Q+1]={i=pick[i],c=CO[(i-1)%6+1],f=0,up=false} end end for i=#Q,2,-1 do local j=rnd(i) Q[i],Q[j]=Q[j],Q[i] end open={} wait=0 moves=0 left=n t=0 end
function Start() IC=image("icons.png") best={0,0,0} local s=load() if s then local k=1 for n in s:gmatch("%d+") do if k<4 then best[k]=floor(tonumber(n)) k=k+1 end end end end
function Back() if Q then Q=nil card=nil return true end return false end
local function menu()
  cls(BG) title("Twin Tiles") text("Turn two tiles. Find every pair in as few turns as you can.",400,104,20,TX2,"center")
  for i=1,3 do local x=52+(i-1)*238 local c=({GRN,AMB,COR})[i] local w,h=L[i][1],L[i][2] if button(x,156,220,250,nil,c,nil,nil,34) then deal(i) return end
    local s=min(150/w,96/h) for a=0,w-1 do for b=0,h-1 do rrect(x+110-w*s/2+a*s+2,226-h*s/2+b*s+2,s-4,s-4,s/5,INK,.8) end end
    mid(L[i][3],x+110,316,33,INK) mid(best[i]>0 and "Best: "..best[i].." turns" or (w*h//2).." pairs",x+110,358,20,INK) end
end
function Frame(dt)
  if not Q then menu() return end
  t=t+dt local w,h=L[lvl][1],L[lvl][2] local s=min(740//w,372//h) local ox,oy=400-w*s/2,92+(372-h*s)/2
  cls(BG) title("Twin Tiles") local x=chip(788,left,"Pairs left") chip(x,moves,"Turns",AMB)
  if wait>0 then wait=wait-dt if wait<=0 then local a,b=open[1],open[2] if a.i==b.i then a.done=true b.done=true left=left-1 tone(600,1100,160,0,.3) for _,q in ipairs(open) do burst(q.x,q.y,q.c,9) end
        if left==0 then local r=best[lvl]==0 or moves<best[lvl] if r then best[lvl]=moves keep() end local l=lvl result(r and "New best!" or "All found!",moves.." turns, "..floor(t).." seconds",GRN,function() deal(l) end) card.icon="*" end
      else a.up=false b.up=false tone(220,160,90,0,.2) end open={} end end
  for i,q in ipairs(Q) do local cx,cy=ox+((i-1)%w)*s+s/2,oy+((i-1)//w)*s+s/2 q.x=cx q.y=cy
    q.f=q.up and min(1,q.f+dt*6) or max(0,q.f-dt*6) local k=abs(cos(q.f*pi)) local z=s-12
    if not card and P.rel and wait<=0 and not q.up and not q.done and inside(P.x,P.y,cx-s/2,cy-s/2,s,s) and inside(P.sx,P.sy,cx-s/2,cy-s/2,s,s) then q.up=true open[#open+1]=q tone(420,520,50,0,.25) P.rel=false if #open==2 then moves=moves+1 wait=.75 end end
    if q.f<.5 then rrect(cx-z*k/2,cy-z/2,z*k,z,22*k,ROW) if k>.5 then circle(cx,cy,z*.17*k,LINE) end
    else rrect(cx-z*k/2,cy-z/2,z*k,z,22*k,q.c,q.done and .35 or 1) if k>.7 then sprite(IC,18,q.i,cx-32,cy-32,INK,q.done and .4 or 1) end end
  end
  sparks(max(dt,card and .016 or 0))
end
