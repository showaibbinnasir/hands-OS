local W0={0,2,4,5,7,9,11,12,14,16} local BLK={1,3,false,6,8,10,false,13,15}
local NAME={"C","D","E","F","G","A","B","C","D","E"} local HUE={COR,0xFF8A3D,AMB,GRN,0x2BB8B0,BLU,0xB06BE0,COR,0xFF8A3D,AMB}
local held,glow,oct,snd={}, {}, 0,1
local SN={"Soft","Bright","Pluck"}
local function play(n) local f=261.63*2^((n+oct*12)/12) glow[n]=1
  if snd==1 then tone(f,nil,900,0,.32) elseif snd==2 then tone(f,nil,700,0,.24) tone(f*2,nil,500,0,.12) else tone(f*1.01,f,260,.04,.4) end end
local function key(x,y)
  if y<112 or y>470 then return end
  if y<316 then for i=1,9 do if BLK[i] and x>=14+i*77-24 and x<14+i*77+24 then return BLK[i] end end end
  local i=(x-14)//77+1 if i>=1 and i<=10 then return W0[i] end
end
function Frame(dt)
  local n={} local t={touches()} for i=1,#t,2 do local k=key(t[i],t[i+1]) if k then n[k]=true if not held[k] then play(k) end end end held=n
  for k,v in pairs(glow) do glow[k]=n[k] and max(.55,v-dt) or max(0,v-dt*3) end
  cls(BG) title("Piano")
  if button(352,22,56,50,"\u{2013}",ROW,TXT,33) then oct=max(-2,oct-1) end mid(oct==0 and "Middle" or oct>0 and "Higher "..oct or "Lower "..-oct,474,47,20,TXT) if button(540,22,56,50,"+",ROW,TXT,33) then oct=min(2,oct+1) end
  if button(640,22,136,50,SN[snd],AMB,INK,22) then snd=snd%3+1 end
  for i=1,10 do local x=14+(i-1)*77 local g=glow[W0[i]] or 0 rrect(x+2,112,73,356,16,blend(0xF7F4EE,HUE[i],g)) circle(x+38,430,21,HUE[i]) mid(NAME[i],x+38,430,20,INK) end
  for i=1,9 do if BLK[i] then local x=14+i*77-24 local g=glow[BLK[i]] or 0 rrect(x,106,48,210,12,blend(INK,AMB,g)) rrect(x+7,112,34,184,8,0xFFFFFF,.07) end end
end
