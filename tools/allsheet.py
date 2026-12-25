import sys, numpy as np
from PIL import Image, ImageDraw, ImageFont
raw,txt,out=sys.argv[1:4]
a=np.fromfile(raw,'>u2').reshape(-1,240,240); L=[l.rstrip('\n').split('|') for l in open(txt)]
f=lambda n,b=1: ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf' if b else '/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf',n)
C,G,H=8,16,38; rows=[]; k=0
last=None
for i,(g,n) in enumerate(L):
    key=(g,n=='B') if g!='VIRUS' else ('VIRUS',n=='B')
    if key!=last or len(rows[-1])==C: rows.append([])
    rows[-1].append(i); last=key
W=G+C*(240+G); im=Image.new('RGB',(W,G+len(rows)*(240+H+G)),(24,24,24)); d=ImageDraw.Draw(im)
name={}
for r,row in enumerate(rows):
    for c,i in enumerate(row):
        x,y=G+c*(240+G),G+r*(240+H+G); q=a[i]
        im.paste(Image.fromarray(np.dstack([(q>>11)*255//31,(q>>5&63)*255//63,(q&31)*255//31]).astype('u1')),(x,y+H))
        g,n=L[i]
        if g=='VIRUS' and n=='B': n=L[i-8][1]+' (2)'
        t=str(i+1); d.text((x,y+2),t,font=f(26),fill=(255,230,0)); w=d.textlength(t,font=f(26))
        s=(g+'  '+n).strip(); z=17
        while d.textlength(s,font=f(z))>240-w-10: z-=1
        d.text((x+w+10,y+11+(17-z)//2),s,font=f(z),fill='white')
im.save(out); print(im.size,len(L))
