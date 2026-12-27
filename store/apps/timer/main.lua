local tab,sw,swrun,t0,laps,set,left,run,endt,ring_=1,0,false,0,{},300,300,false,0,0
local function f(ms) local s=ms//1000 local m=s//60 if m>=60 then return string.format("%d:%02d:%02d",m//60,m%60,s%60) end return string.format("%02d:%02d",m,s%60) end
function Start() local s=tonumber(load() or "") if s and s>=1 and s<=35999 then set=floor(s) left=set*1000 else left=set*1000 end end
local function dial(k,c,big,small) ring(230,276,178,22,ROW) local n=floor(k*240+.5) for i=0,n-1 do local a=i/240*2*pi-pi/2 circle(230+cos(a)*167,276+sin(a)*167,11,c) end mid(big,230,272,#big>5 and 48 or 60,TXT) if small then mid(small,230,322,22,TX2) end end
function Frame(dt)
  cls(BG) title("Timer") local t=now()
  for i=1,2 do if button(500+(i-1)*140,18,132,50,i==1 and "Countdown" or "Stopwatch",tab==i and AMB or ROW,tab==i and INK or TXT,20) then tab=i end end
  if run then left=endt-t if left<=0 then left=0 run=false ring_=12 tab=1 end end
  if ring_>0 then local a=ring_ ring_=ring_-dt if floor(a*2)~=floor(ring_*2) then tone(880,nil,160,0,.45) tone(1320,nil,160,0,.3) end end
  if tab==1 then
    dial(set>0 and left/(set*1000) or 0,ring_>0 and (floor(ring_*4)%2==0 and COR or AMB) or AMB,f(left+(run and 999 or 0)),ring_>0 and "Time's up" or run and "Running" or left<set*1000 and "Paused" or "Ready")
    if ring_>0 then if button(470,190,290,120,"Stop",COR,INK,40,40) then ring_=0 left=set*1000 end
    else
      if not run and left==set*1000 then
        local U={{"Hours",3600,10},{"Minutes",60,60},{"Seconds",1,60}}
        for i,u in ipairs(U) do local x=466+(i-1)*104 local v=set//u[2]%u[3] mid(u[1],x+48,106,17,TX2)
          if button(x,122,96,56,"+",ROW,TXT,33,20) then set=set+((v+1)%u[3]-v)*u[2] tone(500,nil,25,0,.2) end mid(string.format("%02d",v),x+48,208,48,TXT)
          if button(x,240,96,56,"\u{2013}",ROW,TXT,33,20) then set=set+((v+u[3]-1)%u[3]-v)*u[2] tone(440,nil,25,0,.2) end left=set*1000 end
        for i,m in ipairs{1,5,10,25} do if button(466+(i-1)*78,314,70,46,m.."m",TAU,INK,20) then set=m*60 left=set*1000 end end
      end
      local y=376 if button(466,y,run and 150 or left<set*1000 and 150 or 304,72,run and "Pause" or left<set*1000 and "Go on" or "Start",run and TAU or GRN,INK,28) and set>0 then if run then run=false else run=true endt=t+left save(tostring(set)) end tone(600,800,60,0,.25) end
      if run or left<set*1000 then if button(626,y,144,72,"Reset",COR,INK,28) then run=false left=set*1000 end end
    end
  else
    if swrun then sw=t-t0 end dial(sw%60000/60000,BLU,f(sw),string.format(".%02d",sw%1000//10))
    if button(466,376,150,72,swrun and "Stop" or "Start",swrun and COR or GRN,INK,28) then if swrun then swrun=false else swrun=true t0=t-sw end tone(600,800,60,0,.25) end
    if button(626,376,144,72,swrun and "Lap" or "Reset",TAU,INK,28) then if swrun then table.insert(laps,1,sw) laps[31]=nil else sw=0 laps={} end end
    rrect(466,92,304,266,26,ROW) if #laps==0 then mid("Laps appear here",618,225,20,TX2) end
    for i=1,min(#laps,6) do local y=104+(i-1)*41 local n=#laps-i+1 text("Lap "..n,486,y,20,TX2) local d=laps[i]-(laps[i+1] or 0) text(f(d)..string.format(".%02d",d%1000//10),750,y,20,TXT,"right") end
  end
end
