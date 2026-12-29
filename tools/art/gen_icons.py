import re,subprocess,sys
from PIL import Image,ImageDraw,ImageFont
import numpy as np
R='node_modules/@phosphor-icons/web/src/'
css=open(R+'fill/style.css').read()
code={m[0]:int(m[1],16) for m in re.findall(r'\.ph-fill\.ph-([a-z0-9-]+):before \{\s*content: "\\([0-9a-f]+)"',css)}
fill='''wifi-high wifi-medium wifi-low wifi-slash bluetooth bluetooth-connected bluetooth-slash lightning plugs-connected usb battery-full battery-charging gear-six sun sun-dim moon moon-stars text-aa circle-half lock-simple eye eye-slash backspace arrow-fat-up arrow-fat-line-up warning-circle check-circle info arrows-clockwise monitor headphones watch speaker-high keyboard game-controller music-notes image cloud-sun device-mobile laptop palette timer clock trash cpu download-simple text-b person-simple-run device-rotate mouse hard-drives shield-check broadcast heartbeat link-break globe-hemisphere-west play pause skip-back skip-forward shuffle repeat repeat-once playlist speaker-low speaker-x vinyl-record music-note memory wind drop thermometer-simple map-pin sun-horizon umbrella folder folder-open folder-plus file file-text file-zip film-strip sim-card pencil-simple robot lightbulb terminal-window hand-palm desktop shield-warning clock-counter-clockwise plug joystick television fan power house arrow-u-up-left numpad toggle-right sliders-horizontal gauge car-profile hand-tap megaphone stop list arrows-out-cardinal resize storefront squares-four '''.split()
bold='caret-left caret-right caret-down caret-up check x plus arrow-elbow-down-left keyboard magnifying-glass arrow-left arrow-right minus waveform dots-three-vertical'.split()
miss=[n for n in fill+bold if n not in code]; print('missing',miss)
fill=[n for n in fill if n in code]; bold=[n for n in bold if n in code and n not in fill]
O='../../main/'
with open(O+'ui/icons.h','w') as f:
    f.write('// Phosphor Icons 2.1 (MIT) - https://phosphoricons.com - generated\n#pragma once\n')
    for n in fill+bold:
        u=chr(code[n]).encode(); f.write('#define IC_%s "%s"\n'%(n.upper().replace('-','_'),''.join('\\x%02x'%b for b in u)))
def conv(size,name,args): 
    r=subprocess.run(['node_modules/.bin/lv_font_conv','--size',str(size),'--bpp','4','--format','lvgl','--no-compress','--lv-include','lvgl.h','-o',O+'fonts/'+name+'.c']+args,capture_output=True,text=True)
    if r.returncode: print(r.stderr[-400:]); sys.exit(1)
for s in (18,24,32,56):
    conv(s,f'icon_{s}',['--font',R+'fill/Phosphor-Fill.ttf','-r',','.join(hex(code[n]) for n in fill),'--font',R+'bold/Phosphor-Bold.ttf','-r',','.join(hex(code[n]) for n in bold)])
F='node_modules/@fontsource/figtree/files/figtree-latin-%d-normal.woff'
rng='0x20-0x7E,0xA0-0xFF,0x2013,0x2014,0x2018,0x2019,0x201C,0x201D,0x2022,0x2026'
for s in (15,17,20,22,25,28,33,40,48,60):
    conv(s,f'fr_{s}',['--font',F%400,'-r',rng]); conv(s,f'fs_{s}',['--font',F%600,'-r',rng])
M='jbmono.ttf'     # JetBrains Mono (OFL), unpacked from @fontsource/jetbrains-mono
for s in (18,22): conv(s,f'code_{s}',['--font',M,'-r','0x20-0x7E'])
conv(12,'fs_12',['--font',F%600,'-r','0x20-0x7E'])
conv(92,'clock_92',['--font',F%300,'-r','0x20,0x2D,0x30-0x3A'])
conv(112,'temp_112',['--font',F%300,'-r','0x20,0x2D,0x30-0x39,0xB0,0x2013'])
# app icons as alpha images that can be scaled, plus soft sprites
def arr(name,a):
    h,w=a.shape
    b=','.join(map(str,a.flatten()))
    return f'static const uint8_t {name}_px[]={{{b}}};\nconst lv_image_dsc_t {name}={{.header={{.magic=LV_IMAGE_HEADER_MAGIC,.cf=LV_COLOR_FORMAT_A8,.w={w},.h={h},.stride={w}}},.data_size={w*h},.data={name}_px}};\n'
out='#include "lvgl.h"\n'
ft=ImageFont.truetype(R+'fill/Phosphor-Fill.ttf',250)
for i,n in enumerate(['gear-six','music-notes','film-strip','cloud-sun','game-controller','folder','robot','terminal-window','joystick','storefront','share-network']):
    im=Image.new('L',(264,264)); d=ImageDraw.Draw(im); d.text((132,132),chr(code[n]),font=ft,fill=255,anchor='mm')
    bb=im.getbbox(); im2=Image.new('L',(264,264)); im2.paste(im.crop(bb),((264-bb[2]+bb[0])//2,(264-bb[3]+bb[1])//2))
    out+=arr(f'app_icon_{i}',np.array(im2.resize((66,66),Image.LANCZOS)))
def soft(n,p):
    y,x=np.mgrid[0:n,0:n]; r=np.hypot(x-(n-1)/2,y-(n-1)/2)/(n/2); return (np.clip(1-r,0,1)**p*255).astype(np.uint8)
out+=arr('spr_dot_s',soft(8,.7))+arr('spr_dot_m',soft(16,1.2))+arr('spr_dot_l',soft(34,1.0)//2)+arr('spr_glow',(lambda g:np.clip(g.astype(float)+(np.random.default_rng(1).triangular(-1,0,1,g.shape))*13*(g>3)*np.minimum(1,g/30),0,255).astype(np.uint8))(soft(260,2.2)))
open(O+'fonts/sprites.c','w').write(out)
