import{a as s,b as N,c as E,e as M,f as O,g as U,h as $}from"./chunk-LQ4YNDPP.js";import"./chunk-EK7ODJWE.js";var Z=new TextEncoder,Q=new TextDecoder,b=e=>typeof e=="string"?Z.encode(e):e,P=e=>Q.decode(e).replace(/^\uFEFF/,"").replace(/\r\n?/g,`
`);function ee(e){let t=e.map(([y,u])=>[b(y),b(u)]),n=8+32*t.length,a=new Uint8Array(n+t.reduce((y,u)=>y+u[1].length,0)),i=new DataView(a.buffer);a.set(b("HAP1")),i.setUint32(4,t.length,!0);let o=n;return t.forEach(([y,u],J)=>{let C=8+J*32;a.set(y.slice(0,23),C),i.setUint32(C+24,o,!0),i.setUint32(C+28,u.length,!0),a.set(u,o),o+=u.length}),a}var te=e=>P(b(e)).split(`
`).map(t=>t.replace(/\s*--.*$/,"").trim()).filter(Boolean).join(" ")+" ";function G(e,t,n){let a=(t.kit==="yes"?te(n):"")+P(e["main.lua"]),i=["id","name","line","version","kind","api","maker","c1","c2"].map(o=>`${o}=${t[o]??""}
`).join("");return ee([["info",i],["icon.png",e["icon.png"]||new Uint8Array(0)],["cover.jpg",e["cover.jpg"]||new Uint8Array(0)],["main.lua",a],...oe(e).map(o=>[o,e[o]])])}var ne=/^(app\.txt|main\.lua|readme\.md|guide\.md|kit\.lua|icon\.png|logo\.(png|jpe?g|webp)|cover\.(jpe?g|png)|(screenshot|shot)[-_ ]?\d*\.(png|jpe?g|webp))$/i,oe=e=>Object.keys(e).filter(t=>!ne.test(t)&&/\.(png|jpe?g|mp3|wav)$/i.test(t)&&!t.includes("/")).sort();var F=e=>e.replace(/&/g,"&amp;").replace(/</g,"&lt;"),re=/^(and|break|do|else|elseif|end|false|for|function|if|in|local|nil|not|or|repeat|return|then|true|until|while)$/,ae=/^(cls|rect|rrect|grad|circle|ring|line|tri|text|textw|image|draw|sprite|grab|paste|tone|save|load|now|night|touches|print|quit|button|title|chip|mid|result|burst|sparks|floor|abs|min|max|rnd|sin|cos|pi|AMB|CRM|TAU|BLU|COR|GRN|INK|BG|ROW|LINE|TXT|TX2|Start|Frame|Down|Move|Up|Back)$/,L=e=>e.replace(/(--[^\n]*)|("(?:\\.|[^"\\\n])*"|'(?:\\.|[^'\\\n])*')|(\b0x[\da-fA-F]+\b|\b\d*\.?\d+\b)|([A-Za-z_]\w*)|([^\w"'-]+|.)/g,(t,n,a,i,o)=>n?`<i class="tc">${F(n)}</i>`:a?`<i class="tq">${F(a)}</i>`:i?`<i class="tn">${i}</i>`:o?re.test(o)?`<i class="tk">${o}</i>`:ae.test(o)?`<i class="tf">${o}</i>`:o:F(t));var W=`-- Small helpers shared by the store's own apps: colors, buttons, a result card. An app defines Start, Frame(dt), and if it likes Down, Move, Up, Back.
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
`;var I=`-- MY GAME. Small, complete, and it already runs.
-- Change anything and save: it starts again by itself.
-- The screen is 800 x 480, and 0, 0 is the top left corner.
-- Everything you can use is in GUIDE.md.

-- 1. YOUR NUMBERS ---------------------------------------------------
-- the easiest things to change
local LIVES = 3
local SPEED = 150                    -- how fast the circles fall at the beginning
local WIDTH = 140                    -- how wide the bar is
local COLORS = { AMB, BLU, GRN }     -- also CRM, TAU and COR, or any color like 0xFF66CC

-- 2. WHAT THE GAME REMEMBERS WHILE IT RUNS --------------------------
local x, drops, score, best, wait, lives

local function new()                 -- a new round
  drops, score, wait, lives = {}, 0, 0, LIVES
end

function Start()                     -- once, when the game is opened
  best = tonumber(load() or "0") or 0
  x = 400
  new()
end

-- 3. THE FINGER -----------------------------------------------------
function Down(px, py) x = px end     -- touches the screen
function Move(px, py) x = px end     -- moves. There is also Up(px, py)

-- 4. THE RULES ------------------------------------------------------
local function over()
  if score > best then best = score save(tostring(best)) end
  tone(300, 80, 400, .3, .4)
  result("Game over", score .. " caught", COR, new)      -- the card at the end. Its button calls new
end

local function rules(dt)             -- dt: seconds since the last picture
  wait = wait - dt                   -- new circles come faster and faster
  if wait <= 0 and dt > 0 then
    wait = max(.35, 1 - score * .02)
    drops[#drops + 1] = { x = rnd(60, 740), y = 90, v = SPEED + score * 5, c = COLORS[rnd(#COLORS)] }
  end
  for i = #drops, 1, -1 do
    local d = drops[i]
    d.y = d.y + d.v * dt
    if d.y > 410 and d.y < 440 and abs(d.x - x) < WIDTH / 2 + 10 then      -- caught
      score = score + 1
      tone(500 + score * 10, 900, 70, 0, .3)
      burst(d.x, 415, d.c, 10)
      table.remove(drops, i)
    elseif d.y > 500 then                                                  -- missed
      lives = lives - 1
      table.remove(drops, i)
      if lives <= 0 then over() break end
    end
  end
end

-- 5. DRAWING --------------------------------------------------------
-- the whole screen, for every picture
function Frame(dt)
  rules(dt)

  cls(BG)
  title("My Game")
  local r = chip(788, best, "Best")
  r = chip(r, score, "Score", AMB)
  for i = 1, lives do circle(r - 20 - (i - 1) * 26, 42, 9, COR) end

  for _, d in ipairs(drops) do
    circle(d.x, d.y, 18, d.c)
    circle(d.x - 5, d.y - 5, 5, 0xFFFFFF, .6)
  end
  rrect(x - WIDTH / 2, 420, WIDTH, 24, 12, TXT)
  sparks(max(dt, card and .016 or 0))
end
`;var z=`-- MY TOOL. A counter that keeps its number.
-- Change anything and save: it starts again by itself.
-- The screen is 800 x 480, and 0, 0 is the top left corner.
-- Everything you can use is in GUIDE.md.

-- 1. YOUR NUMBERS ---------------------------------------------------
-- the easiest things to change
local STEPS = { 1, 5, 10 }

-- 2. WHAT THE TOOL REMEMBERS ----------------------------------------
local n, step = 0, STEPS[1]

function Start()                     -- once, when the tool is opened
  n = floor(tonumber(load() or "0") or 0)
end

local function set(v)
  n = v
  tone(500, 700, 40, 0, .25)
  save(tostring(n))                  -- still there the next time
end

-- 3. DRAWING AND BUTTONS --------------------------------------------
-- the whole screen, for every picture
function Frame(dt)
  cls(BG)
  title("My Tool")

  rrect(28, 96, 744, 220, 30, ROW)
  mid(n, 400, 206, 60, TXT)

  -- button(x, y, width, height, text, color, text color, text size, roundness) is true once, when it was tapped
  if button(28, 336, 200, 110, "\\u{2013}", COR, INK, 60, 30) then set(n - step) end
  if button(572, 336, 200, 110, "+", GRN, INK, 60, 30) then set(n + step) end
  for i, s in ipairs(STEPS) do
    if button(248 + (i - 1) * 102, 336, 94, 50, "x" .. s, step == s and AMB or ROW, step == s and INK or TXT) then step = s end
  end
  if button(248, 396, 304, 50, "Start at zero", TAU) then set(0) end
end
`;var H='# Making an app for hands OS\n\nAn app is a folder with a file called `main.lua`. This page is all you need. You can also give it to an AI and ask for a game.\n\n## The smallest app\n\n```lua\nlocal x, y = 400, 240\n\nfunction Start()                 -- once, at the beginning\nend\n\nfunction Frame(dt)               -- for every picture. dt: seconds since the last one\n  cls(BG)                        -- draw everything again, starting with an empty screen\n  title("My app")\n  circle(x, y, 40, AMB)\nend\n\nfunction Down(px, py) x, y = px, py end      -- a finger touches the screen\nfunction Move(px, py) x, y = px, py end      -- it moves\nfunction Up(px, py) end                      -- it lets go\n```\n\n- The screen is **800 x 480**. `0, 0` is the top left corner.\n- hands OS draws its **Back button** in the top left corner, 84 x 84. Keep that corner free. You don\'t have to handle it.\n- The language is **Lua 5.4** with `math`, `string` and `table`. There are no files, no internet and no other libraries.\n- Colors are numbers like `0xFFAE00`. `a` is how solid something is, from 0 to 1. You can leave it out.\n\n## Drawing\n\n| Function | What it does |\n|---|---|\n| `cls(c)` | fills the screen |\n| `rect(x, y, w, h, c, a)` | a box |\n| `rrect(x, y, w, h, r, c, a)` | a box with round corners |\n| `grad(x, y, w, h, c1, c2)` | a box that fades from top to bottom |\n| `circle(x, y, r, c, a)` and `ring(x, y, r, thick, c, a)` | round things |\n| `line(x0, y0, x1, y1, thick, c, a)` | a line with round ends |\n| `tri(x0, y0, x1, y1, x2, y2, c, a)` | a triangle |\n| `text(s, x, y, size, c, "left", a)` | text. Also `"center"` and `"right"`. Sizes: 12, 15, 17, 20, 22, 25, 28, 33, 40, 48, 60 |\n| `textw(s, size)` | how wide a text is |\n| `image("hero.png")` | loads a PNG or JPG from the app\'s folder. Do this once, in `Start` |\n| `draw(img, x, y, tint, a)` | draws it. `tint` -1 keeps its own colors |\n| `sprite(img, count, index, x, y, tint, a)` | one picture out of a strip, `index` starts at 0 |\n| `grab()` and `paste()` | keep a copy of the screen, and bring it back. Good for backgrounds |\n\n## Sound, saving, time\n\n| Function | What it does |\n|---|---|\n| `tone(f0, f1, ms, noise, volume)` | a sound that slides from one pitch to another. `tone(600, 900, 80, 0, .3)` |\n| `sound("jump.mp3")` | loads an MP3 or WAV from the app\'s folder. Do this once, in `Start`. Up to 70 seconds in all |\n| `playsound(s, volume, loop)` | plays it over the tones, up to four at once. `volume` is 1 if you leave it out, `loop` is `true` to repeat |\n| `stopsound(s)` | stops it. `stopsound()` stops all |\n| `soundpos(s)` | seconds since it began, `nil` when it is not playing |\n| `save(text)` and `load()` | one text of up to 4000 characters. `load()` is `nil` the first time |\n| `now()` | milliseconds |\n| `night()` | true when the board is in dark mode |\n| `touches()` | x, y, x, y ... for up to five fingers |\n| `print(...)` | shows a message under the preview in handsDeveloper |\n| `quit()` | closes the app |\n\nRecordings need hands OS 1.10.0. An older board has no `sound`, so ask first: `if sound then hit = sound("hit.mp3") end`, and later `if hit then playsound(hit) end`. Only use recordings that you made yourself or may share.\n\n## Helpers from the kit\n\n- Colors: `AMB CRM TAU BLU COR GRN INK`, and `BG ROW LINE TXT TX2` which follow dark and light mode.\n- `button(x, y, w, h, "Text", color)` draws a button and is `true` once when it is pressed.\n- `title("Name")` and `chip(788, value, "Label", color)` for the top line. `chip` gives back where the next one goes.\n- `mid(s, x, y, size, c)` is text in the middle of a point.\n- `result("Game over", "12 points", COR, new)` shows the card at the end and calls `new` for another round. While it is shown, `dt` is 0.\n- `burst(x, y, color, count)` throws sparks, `sparks(dt)` draws them.\n- `P.x P.y P.on` is the finger. Short names: `floor abs min max rnd sin cos pi`.\n- `function Back()` may return `true` to stay in the app, for example to go from a game to its menu.\n\n## What the store asks for\n\nhandsDeveloper checks all of this for you before you can publish:\n\n- The app survives two and a half minutes of random tapping, in dark and light mode.\n- Back always leaves it. It never stops answering for more than 4 seconds.\n- At least 15 pictures a second on the board, less than 5 MB of memory, less than 2 MB in size.\n- A name, a short line, a description, a logo and two screenshots.\n- A higher version number for every update.\n\nIf it is slow: big areas cost the most. Draw the background once, `grab()` it, and start every picture with `paste()`.\n';O();U();$().then(e=>{e&&(document.querySelectorAll(".dev").forEach(t=>t.href=e.developer.url),s("#devinfo").textContent=`Version ${e.developer.version}, ${M(e.developer.size)}, for Windows`)});var de=(e,t)=>{navigator.clipboard.writeText(t);let n=e.lastChild,a=n.textContent;n.textContent="Copied",setTimeout(()=>n.textContent=a,1800)};s("#ai").onclick=e=>de(e.currentTarget,`${H}

This is a complete example:

\`\`\`lua
${I}
\`\`\`

Write one complete main.lua for this game, and nothing else:
${s("#idea").value.trim()}
`);var r=s("#code"),X=s("#paint"),Y=()=>{X.innerHTML=L(r.value)+`
`},q=()=>{X.style.transform=`translate(${-r.scrollLeft}px,${-r.scrollTop}px)`};r.oninput=()=>{Y(),clearTimeout(r.t),r.t=setTimeout(S,700)};r.onscroll=q;r.onkeydown=e=>{e.key==="Tab"&&!e.shiftKey&&r.selectionStart!==void 0&&!e.altKey&&!r.esc&&(e.preventDefault(),r.setRangeText("  ",r.selectionStart,r.selectionEnd,"end"),r.oninput()),r.esc=e.key==="Escape"};var p=s("#board"),h=p.getContext("2d"),l=s("#said"),g=new Map,d,T=0,f=!1,A=!0,v=0,R=0,k=null,B=null,w=!0,x=!0,c,m=0;var V=!1,_=e=>{let t=p.getBoundingClientRect();return[(e.clientX-t.left)*800/t.width,(e.clientY-t.top)*480/t.height]};p.onpointerdown=e=>{p.setPointerCapture(e.pointerId),g.set(e.pointerId,_(e)),c||=new AudioContext({sampleRate:44100}),c.resume()};p.onpointermove=e=>{g.has(e.pointerId)&&g.set(e.pointerId,_(e))};p.onpointerup=p.onpointercancel=e=>{let t=g.get(e.pointerId);g.delete(e.pointerId),t&&(k=t)};function S(){d||(d=new Worker("js/play.js?v=880703478d",{type:"module"}),d.onmessage=pe,d.onerror=()=>{l.textContent="This browser can't run the preview."}),T++,R=m=0,A=f=!1,l.textContent="",l.className="",s("#go").hidden=!0,d.postMessage({t:"open",n:T,pkg:G({"main.lua":new TextEncoder().encode(r.value)},{id:"test",name:"App",line:"",about:"",version:"1.0",kind:"game",api:"1",maker:"",c1:"FFAE00",c2:"B25C00",kit:"yes"},W),night:w,saved:B,dice:Math.random()*1e9|0}),ue()}function pe({data:e}){if(e.n===T&&(f=!1,e.log&&(l.textContent=(l.textContent+e.log).slice(-600)),e.px&&h.putImageData(new ImageData(e.px,800,480),0,0),e.saved&&(B=e.saved),R=Math.max(0,(e.cost||0)-16),e.over&&(A=!0,e.problem?(l.textContent=e.problem,l.className="bad"):(h.fillStyle="#0B1020",h.fillRect(0,0,800,480),h.fillStyle="#9AA5BC",h.textAlign="center",h.font="600 26px F",h.fillText("The app is closed. Press Restart to open it again.",400,246))),e.snd&&x&&c)){let t=e.snd.length/2,n=c.createBuffer(1,t,44100),a=n.getChannelData(0);for(let o=0;o<t;o++)a[o]=e.snd[o*2]/32768;let i=c.createBufferSource();i.buffer=n,i.connect(c.destination),(m<c.currentTime||m>c.currentTime+.3)&&(m=c.currentTime+.03),i.start(m),m+=t/44100}}var j=0,K=0;function ue(){let e=++j;v=performance.now(),f=!1;let t=()=>{if(e!==j||A)return;requestAnimationFrame(t);let n=performance.now();if(f&&n-K>5e3){A=!0,l.className="bad",l.textContent="The game does too much work and stopped answering. Press Restart.",d.terminate(),d=null;return}if(f||document.hidden||!V){f||(v=n);return}let a=Math.min(100,Math.round(n-v));if(a<15+R)return;v=K=n,f=!0;let i=[...g.values()];!i.length&&k&&i.push(k),k=null,d.postMessage({t:"step",n:T,ms:a,touch:i,sound:x&&!!c})};requestAnimationFrame(t)}new IntersectionObserver(e=>{V=e[0].isIntersecting}).observe(p);s("#go").onclick=s("#again").onclick=S;s("#night").onclick=e=>{w=!w,e.currentTarget.replaceChildren(E(w?"moon":"sun"),w?"Dark":"Light"),S()};s("#sound").onclick=e=>{x=!x,e.currentTarget.replaceChildren(E(x?"speaker-high":"speaker-x"),x?"Sound":"Silent")};var D=(e,t)=>{r.value=e==="tool"?z:I,r.scrollTop=0,B=null,Y(),q();for(let n of document.querySelectorAll("[data-pick]"))n.setAttribute("aria-pressed",n.dataset.pick===e);t||S()};document.querySelectorAll("[data-pick]").forEach(e=>e.onclick=()=>D(e.dataset.pick));s("#back").onclick=()=>D(s("[data-pick][aria-pressed=true]").dataset.pick);D("game",!0);s("#keep").onclick=()=>{let e=N("a",{href:URL.createObjectURL(new Blob([r.value])),download:"main.lua"});e.click(),setTimeout(()=>URL.revokeObjectURL(e.href),5e3)};
