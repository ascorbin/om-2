import numpy as np, sys
from PIL import Image
a=np.fromfile(sys.argv[1],'>u2').reshape(-1,240,240); r=(a>>11)*255//31; g=((a>>5)&63)*255//63; b=(a&31)*255//31; q=np.stack([r,g,b],-1).astype('u1')
i,j,c=map(int,sys.argv[3:6]); q=q[i:j]; n=len(q); R=-(-n//c); o=np.full((R*246+6,c*246+6,3),42,'u1')
for k,x in enumerate(q): y,z=divmod(k,c); o[6+y*246:246+y*246,6+z*246:246+z*246]=x
Image.fromarray(o).save(sys.argv[2])
