import numpy as np, cv2
W,H=848,480
OUT='../../main/art/'
rng=np.random.default_rng(7)
yy,xx=np.mgrid[0:H*2,0:W*2].astype(np.float32); xx/=W*2; yy/=H*2
def h(c): c=c.lstrip('#'); return np.array([int(c[i:i+2],16) for i in (0,2,4)],np.float32)/255
def base(a,b,c,ang):
    t=np.clip(xx*np.cos(ang)+yy*np.sin(ang),0,1.4)/1.4
    t=t[...,None]
    return np.where(t<.5,h(a)*(1-t*2)+h(b)*t*2,h(b)*(2-t*2)+h(c)*(t*2-1))
def silk(img,cols,seed,day,cy=.5,amp=.2,n=5,slope=-.35):
    r=np.random.default_rng(seed)
    for i in range(n):
        p=r.uniform(0,6.28,3); f=r.uniform(.6,1.5)
        y0=cy+(i-n/2)*.11+slope*(xx-.6)+amp*np.sin(f*3.0*xx+p[0])*.55+amp*.35*np.sin(f*5.2*xx+p[1])
        d=yy-y0
        w=.17+.10*np.sin(2.6*xx+p[2])
        body=np.where(d>0,np.exp(-(d/w)**2*2.2),np.exp(-(d/.006)**2))   # crisp crest, soft fall
        rim=np.exp(-(np.abs(d)/.0045)**1.4)
        c=h(cols[i%len(cols)])
        vis=np.clip((xx-.18)/.45,0,1)**1.2                                # keep the left side calm for text
        a=(body*(.62 if not day else .55)*vis)[...,None]
        img=img*(1-a)+c*a if day else 1-(1-img)*(1-c*a)
        hl=(rim*vis*(.42 if not day else .55))[...,None]
        img=img*(1-hl)+(np.ones(3) if day else np.minimum(1,c*1.25+.2))*hl
    return img
def finish(img,name,day,q=90):
    # left and bottom veil for readable text
    v=np.clip(1-xx/.62,0,1)**1.3
    b=np.clip((yy-.72)/.28,0,1)**1.5
    k=np.clip(v*.62+b*.45,0,.86)[...,None]
    tgt=np.array([.93,.945,.97],np.float32) if day else np.array([.018,.022,.045],np.float32)
    img=img*(1-k)+tgt*k
    im=cv2.resize(np.clip(img,0,1),(W,H),interpolation=cv2.INTER_AREA)
    im=(im*255+rng.uniform(-.5,.5,im.shape)).clip(0,255).astype(np.uint8)
    cv2.imwrite(OUT+name,im[...,::-1],[cv2.IMWRITE_JPEG_QUALITY,q,cv2.IMWRITE_JPEG_SAMPLING_FACTOR,0x221111])
night=[(('#050a24','#0c1f63','#122a86'),('#2f6bff','#18b4ff','#5b3dff','#2f6bff','#19d3ff')),
       (('#12041c','#3b0f52','#5a1650'),('#ff3d8b','#a63dff','#ff6b57','#7a35ff','#ff4fa3')),
       (('#031518','#07414a','#0a5a57'),('#17d6b0','#2de2e6','#7ef29a','#0fa3b1','#35e0a1')),
       (('#0b1026','#253a78','#7a4a6b'),('#ffb25e','#ff7a59','#6da8ff','#ffd27a','#8f7bff')),
       (('#120509','#4b0d1c','#2a0d3f'),('#ff3b4e','#ff7a3d','#c02bff','#ff2f6d','#ff9a3d')),
       (('#0d0a04','#4a3108','#2b2410'),('#ffc53d','#ff9d2e','#ffe08a','#d98a12','#ffb84d')),
       None,(('#050d08','#12361c','#1d4a22'),('#8bd450','#3fc27a','#d4f06a','#2f9e5b','#a8e05f'))]
day=[(('#e8eefb','#cfdcfb','#a9c2ff'),('#5c8dff','#7cc6ff','#9a86ff','#4f7dff','#8adcff')),
     (('#fbeaf4','#f6cfe6','#e6b2f0'),('#ff77ad','#c07bff','#ff9c8c','#a77bff','#ff8cc4')),
     (('#e5f7f3','#c1ece6','#9adfd6'),('#3fcdb4','#62d9e0','#93e6a8','#3cb8c4','#6fe0b8')),
     (('#f1f4fc','#ffe3c8','#ffc7a0'),('#ffae6b','#ff9a7a','#8db8ff','#ffcf85','#b3a5ff')),
     (('#fbecec','#f9cdc9','#efb0c4'),('#ff7480','#ffa06b','#d07aff','#ff6f94','#ffb573')),
     (('#fdf6e6','#fbe6b4','#f6cf82'),('#ffc94f','#ffad55','#ffe08f','#f0b030','#ffd27a')),
     None,(('#f0f8e8','#d8efc2','#b4dd9a'),('#9bd65c','#5cc98a','#d6ea7a','#58b877','#b6e07a'))]
S=[(11,.52,.22,-.35),(23,.55,.26,-.18),(5,.46,.2,-.42),(31,.62,.16,-.22),(47,.5,.27,-.3),(63,.56,.21,-.28),None,(77,.54,.24,-.25)]
import sys
for i in ([int(a) for a in sys.argv[1:]] or range(6)):          # name one picture to make only that one
    s,cy,am,sl=S[i]
    finish(silk(base(*night[i],.5),night[i][1],s,False,cy,am,5,sl) if 0 else silk(base(*night[i][0],.5),night[i][1],s,False,cy,am,5,sl),f'n{i}.jpg',False)
    finish(silk(base(*day[i][0],.5),day[i][1],s,True,cy,am,5,sl),f'd{i}.jpg',True)
if sys.argv[1:]: sys.exit()
# boot backdrop: warm light falling from the top left into deep navy
img=base('#0b0a12','#0a0d1c','#05070f',.7)
for ang,wd,st in [(.45,.13,.16),(.74,.10,.13),(1.02,.12,.12),(1.28,.10,.07)]:
    dx=xx-.10; dy=(yy+.12)*H/W; r=np.hypot(dx,dy)
    a=np.arctan2(dy,dx); beam=np.exp(-((a-ang)/wd)**2)*np.exp(-r*2.4)*st
    img=img+beam[...,None]*np.array([1,.80,.62])
glow=np.exp(-(np.hypot(xx-.10,(yy+.05)*H/W)/.30)**2)*.42
img=img+glow[...,None]*np.array([.95,.72,.58])
low=np.exp(-((yy-1.02)/.25)**2)*.18
img=img+low[...,None]*np.array([.18,.35,.75])
im=cv2.resize(np.clip(img,0,1).astype(np.float32),(W,H),interpolation=cv2.INTER_AREA)
im=(im*255+rng.uniform(-1,1,im.shape)).clip(0,255).astype(np.uint8)
cv2.imwrite(OUT+'boot.jpg',im[...,::-1],[cv2.IMWRITE_JPEG_QUALITY,90,cv2.IMWRITE_JPEG_SAMPLING_FACTOR,0x221111])
