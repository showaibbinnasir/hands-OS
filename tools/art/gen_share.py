# The Share app's background: a laptop and a board with a song on its way, in RoboStart's flat style. Drawn here from plain shapes. 848x480, like the others.
import cairocffi as c, math, os
from PIL import Image
OUT='../../main/art/'; K=int(os.environ.get('K','1'))
def h(x): return tuple(int(x[i:i+2],16)/255 for i in (1,3,5))
AMB,INK,CRM,TAU,BLU,COR,GRN='#FFAE00','#17130B','#EDE6DB','#C4BAB3','#1C9AD6','#F2604D','#3CC47C'
def pic(night):
    s=c.ImageSurface(c.FORMAT_RGB24,848*K,480*K); g=c.Context(s); g.scale(K,K); g.set_source_rgb(*h('#0D110F' if night else '#F1F6F2')); g.paint()
    def circ(x,y,r,col): g.new_sub_path(); g.arc(x,y,r,0,7); g.set_source_rgb(*h(col)); g.fill()
    def rr(x,y,w,H,r,col):
        g.new_sub_path(); g.arc(x+w-r,y+r,r,-math.pi/2,0); g.arc(x+w-r,y+H-r,r,0,math.pi/2); g.arc(x+r,y+H-r,r,math.pi/2,math.pi); g.arc(x+r,y+r,r,math.pi,1.5*math.pi); g.close_path(); g.set_source_rgb(*h(col)); g.fill()
    sh='#0A0D0B' if night else '#CFD8D0'
    circ(706,244,268,GRN); circ(452,420,62,AMB); circ(476,190,22,COR)
    # laptop
    g.save(); g.translate(610,150); g.rotate(-.1); rr(-118,-78,236,166,18,sh); rr(-118,-86,236,166,18,INK); rr(-104,-72,208,134,8,BLU); circ(40,20,64,'#4FB4E3'); circ(-60,-30,16,CRM); g.rectangle(-200,-200,0,0); rr(-150,78,300,22,11,CRM); rr(-34,78,68,9,4,TAU); g.restore()
    # board
    g.save(); g.translate(716,366); g.rotate(.08); rr(-112,-62,224,140,22,sh); rr(-112,-70,224,140,22,CRM); rr(-98,-56,196,112,12,INK); circ(-56,0,30,COR); circ(-56,0,11,CRM); rr(-14,-22,92,14,7,CRM); rr(-14,4,60,14,7,TAU); g.restore()
    # on its way
    for i,(x,y,r) in enumerate(((772,196,7),(786,226,9),(784,262,11))): circ(x,y,r,INK)
    g.save(); g.translate(528,300); g.rotate(-.16); rr(-46,-52,92,112,16,sh); rr(-46,-58,92,112,16,'#FFFFFF' if night else CRM); circ(-13,20,14,INK); rr(-5,-34,8,56,3,INK); rr(-5,-36,32,15,5,INK); g.restore()
    s.write_to_png('/tmp/rm.png'); return Image.open('/tmp/rm.png').convert('RGB')
if __name__=='__main__':
    pic(True).save(OUT+'n10.jpg',quality=93,subsampling=0); pic(False).save(OUT+'d10.jpg',quality=93,subsampling=0)
    a=Image.new('RGB',(1706,480)); a.paste(Image.open(OUT+'n10.jpg'),(0,0)); a.paste(Image.open(OUT+'d10.jpg'),(858,0)); a.save('/tmp/s.png')
