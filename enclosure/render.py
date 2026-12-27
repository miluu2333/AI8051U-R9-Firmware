from model import scene,np
from PIL import Image, ImageDraw,ImageFont,ImageFilter
W,H=2160,1440
img=Image.new('RGB',(W,H),'#E9EEEF')
d=ImageDraw.Draw(img)
def label(x,y,s,size,c='#173643'):
 d.text((x,y),s,font=ImageFont.truetype('C:/Windows/Fonts/arialbd.ttf',size),fill=c)
label(105,77,'KITE    /    P01',68);label(109,171,'AI8051U     +     MT9V034       /       ENCLOSURE STUDY',25,'#527178')
label(1230,97,'01     CAMERA                          02     DISPLAY',26)
label(107,1320,'01     /     FIXED LENS GUARD',26)
label(1250,1320,'TFT    1.8"       /       USB-C       /       4 KEYS',26)
mask=Image.new('L',img.size)
for x,y,w,h in [(640,1090,400,96),(1610,1150,303,54)]:ImageDraw.Draw(mask).ellipse((x-w,y-h,x+w,y+h),100)
img.paste('#13272f',mask=mask.filter(ImageFilter.GaussianBlur(70)))
a=np.asarray(img).copy();zbuf=np.full((H,W),-1e6)
for idx,(X,Y,S,eye) in enumerate([(593,720,11.5,[.61,-.53,-1.65]),(1610,730,10.3,[.48,-.52,1.65])]):
 z=np.array(eye);z/=np.linalg.norm(z);x=np.cross([0,1,0],z);x/=np.linalg.norm(x);y=np.cross(x,z)
 for name,g in scene.geometry.items():
  v=g.vertices-[28.65,30,-4]
  q=v@np.array([x,-y,z]).T*S+[X,Y,0]
  rgb=g.visual.vertex_colors[0,:3]
  for f,n in zip(g.faces,g.face_normals):
   if n@z<=0:continue
   b,c,e=q[f];u=c-b;w=e-b;det=u[0]*w[1]-u[1]*w[0]
   if abs(det)<1e-7:continue
   i,j=np.maximum(np.floor(q[f,:2].min(0)).astype(int),0);k,l=np.ceil(q[f,:2].max(0)).astype(int)+1
   yy,xx=np.ogrid[j:l,i:k];xx=xx-b[0];yy=yy-b[1]
   A=(xx*w[1]-yy*w[0])/det;B=(yy*u[0]-xx*u[1])/det
   Z=b[2]+A*u[2]+B*w[2];old=zbuf[j:l,i:k]
   ok=(A>=-1e-7)&(B>=-1e-7)&(A+B<=1.0000001)&(Z>old)
   old[ok]=Z[ok];a[j:l,i:k][ok]=np.clip(rgb*(.66+.38*(n@[-.42,.34,(-.93 if not idx else .93)]))+4,0,255)
Image.fromarray(a).resize((1440,960),Image.Resampling.LANCZOS).save('P01.png')
