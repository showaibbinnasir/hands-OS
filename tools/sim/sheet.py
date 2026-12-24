import sys
from PIL import Image
n=sys.argv[2:]; c=2; r=(len(n)+1)//2
im=Image.new('RGB',(c*800+10,r*490),(255,0,255))
for i,x in enumerate(n): im.paste(Image.open(f'out/{x}.ppm'),((i%2)*810,(i//2)*490))
s=float(sys.argv[1]); im.resize((int(im.width*s),int(im.height*s)),Image.LANCZOS).save('out/sheet.png')
