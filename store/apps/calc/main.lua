local cur,acc,op,fresh,hist,bad="0",nil,nil,true,{},false
local MUL,DIV,SUB="\u{D7}","\u{F7}","\u{2013}"
local K={{"C","+/-","%",DIV},{"7","8","9",MUL},{"4","5","6",SUB},{"1","2","3","+"},{"0",".","<","="}}
local function show(v) if v~=v or abs(v)>=1e15 then return nil end if v==floor(v) then return string.format("%d",floor(v)) end local s=string.format("%.10g",v) if s:find("e") then return s end return s end
local function comma(s) local sg,i,r=s:match("^(%-?)(%d+)(.*)$") if not i or r:find("e") then return s end i=i:reverse():gsub("(%d%d%d)","%1,"):reverse():gsub("^,","") return sg..i..r end
local function run(a,o,b) if o==DIV then if b==0 then return nil end return a/b elseif o==MUL then return a*b elseif o==SUB then return a-b end return a+b end
local function fail(s) cur=s acc=nil op=nil fresh=true bad=true end
local function press(k)
  tone(k=="=" and 700 or 480,nil,28,0,.18)
  if k=="C" then cur="0" acc=nil op=nil fresh=true bad=false return end
  if bad then cur="0" bad=false fresh=true end
  if k:match("^%d$") then if fresh then cur=k fresh=false elseif #cur:gsub("[%-%.]","")<13 then cur=cur=="0" and k or cur=="-0" and "-"..k or cur..k end
  elseif k=="." then if fresh then cur="0." fresh=false elseif not cur:find("%.") then cur=cur.."." end
  elseif k=="<" then if fresh then return end cur=cur:sub(1,-2) if cur=="" or cur=="-" then cur="0" end
  elseif k=="+/-" then if tonumber(cur)~=0 then cur=cur:sub(1,1)=="-" and cur:sub(2) or "-"..cur end
  elseif k=="%" then local v=tonumber(cur) if acc and (op=="+" or op==SUB) then v=acc*v/100 else v=v/100 end cur=show(v) or "0" fresh=true
  else
    local v=tonumber(cur)
    if op and not (fresh and k~="=" and not acc) and not (fresh and k~="=") then
      local r=run(acc,op,v) if not r then return fail("Can't divide by zero") end local s=show(r) if not s then return fail("Too big") end
      if k=="=" then table.insert(hist,1,{comma(show(acc)).." "..op.." "..comma(show(v)),comma(s)}) hist[6]=nil end
      acc=r cur=s
    elseif k~="=" then acc=v end
    if k=="=" then op=nil acc=nil else op=k acc=acc or v end fresh=true
  end
end
function Frame()
  cls(BG) title("Calculator")
  rrect(24,92,356,364,30,ROW) local s=bad and cur or comma(cur) local z=60 while z>20 and textw(s,z)>316 do z=z==60 and 48 or z==48 and 40 or z==40 and 33 or z==33 and 28 or z==28 and 22 or 20 end
  text(acc and op and comma(show(acc)).." "..op or "",360,112,22,AMB,"right") text(s,360,178-z*.6,z,TXT,"right") rect(44,226,316,2,LINE)
  if #hist==0 then text("Your last sums stay here",202,320,17,TX2,"center") end
  for i,h in ipairs(hist) do local y=236+(i-1)*43 text(h[1],360,y,15,TX2,"right") text("= "..h[2],360,y+17,20,TXT,"right") if P.rel and inside(P.sx,P.sy,24,y,356,42) and inside(P.x,P.y,24,y,356,42) then cur=(h[2]:gsub(",","")) fresh=true bad=false end end
  for r=1,5 do for c=1,4 do local k=K[r][c] local col=c==4 and (k=="=" and GRN or AMB) or r==1 and TAU or ROW
      if button(398+(c-1)*97,(r-1)*89+22,87,79,k~="<" and k or nil,col,(c==4 or r==1) and INK or TXT,33,28) then press(k) end
      if k=="<" then local x,y=398+(c-1)*97+43,(r-1)*89+61 line(x+13,y,x-12,y,4,TXT) line(x-12,y,x-2,y-10,4,TXT) line(x-12,y,x-2,y+10,4,TXT) end end end
end
