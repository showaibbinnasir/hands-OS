# The Remote app's background: a big controller in RoboStart's flat style. Drawn here from plain shapes. 848x480, like the others.
import cairocffi as c, math
from PIL import Image
OUT='../../main/art/'
def h(x): return tuple(int(x[i:i+2],16)/255 for i in (1,3,5))
AMB,INK,CRM,TAU,BLU,COR='#FFAE00','#17130B','#EDE6DB','#C4BAB3','#1C9AD6','#F2604D'
def pic(night):
    s=c.ImageSurface(c.FORMAT_RGB24,848,480); g=c.Context(s); bg='#120F0A' if night else '#F6F1E8'
    g.set_source_rgb(*h(bg)); g.paint()
    def circ(x,y,r,col): g.arc(x,y,r,0,7); g.set_source_rgb(*h(col)); g.fill()
    def rr(x,y,w,H,r,col):
        g.new_sub_path(); g.arc(x+w-r,y+r,r,-math.pi/2,0); g.arc(x+w-r,y+H-r,r,0,math.pi/2); g.arc(x+r,y+H-r,r,math.pi/2,math.pi); g.arc(x+r,y+r,r,math.pi,1.5*math.pi); g.close_path(); g.set_source_rgb(*h(col)); g.fill()
    circ(742,250,262,COR); circ(470,438,72,BLU); circ(560,62,26,AMB)
    g.save(); g.translate(664,262); g.rotate(-.2)
    rr(-198,-112,396,236,74,'#0C0A06' if night else '#C9BFB2'); rr(-198,-122,396,236,74,CRM if night else '#FFFFFF')
    # arrows
    circ(-112,-6,66,INK); rr(-129,-56,34,100,11,AMB); rr(-162,-23,100,34,11,AMB); circ(-112,-6,10,INK)
    # stick
    circ(104,14,62,INK); circ(110,6,42,BLU); circ(110,6,27,'#4FB4E3')
    # buttons
    circ(30,-74,17,COR); circ(76,-82,17,AMB); rr(-34,-88,40,16,8,TAU)
    rr(-34,34,54,40,14,INK); 
    for i in range(3): rr(-24+i*13,46+(2-i)*5,7,18-(2-i)*5,3,AMB)
    g.restore()
    s.write_to_png('/tmp/rm.png'); return Image.open('/tmp/rm.png').convert('RGB')
pic(True).save(OUT+'n8.jpg',quality=87,subsampling=0,optimize=True); pic(False).save(OUT+'d8.jpg',quality=87,subsampling=0,optimize=True)
a=Image.new('RGB',(848,970)); a.paste(Image.open(OUT+'n8.jpg'),(0,0)); a.paste(Image.open(OUT+'d8.jpg'),(0,490)); a.save('/tmp/s.png')
