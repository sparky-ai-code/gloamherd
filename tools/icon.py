from PIL import Image, ImageDraw
import sys
a=Image.frombytes('RGBA',(1024,512),open(sys.argv[1],'rb').read()).transpose(Image.FLIP_TOP_BOTTOM)
c=14; x=(c%8)*128; y=512-(c//8+1)*128            # cell 14: the Dewling
im=a.crop((x,y,x+128,y+128)).resize((226,226),Image.LANCZOS)
bg=Image.new('RGBA',(1024,1024),(0,0,0,0)); d=ImageDraw.Draw(bg); d.rounded_rectangle((8,8,1016,1016),220,fill=(38,34,66,255)); d.ellipse((560,120,860,420),fill=(246,196,96,255)); d.rounded_rectangle((8,760,1016,1016),220,fill=(52,92,44,255)); bg=bg.resize((256,256),Image.LANCZOS)
bg.alpha_composite(im,(15,24)); bg.save('src/icon.ico',sizes=[(256,256),(64,64),(48,48),(32,32),(16,16)]); bg.save('shots/icon.png')
