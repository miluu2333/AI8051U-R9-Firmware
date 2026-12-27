import manifold3d as m, trimesh as t, numpy as np,math
from pathlib import Path
M=m.Manifold
def cyl(x,y,z,h,r):return M.cylinder(h,r,r,48).translate((x,y,z))
def box(x,y,z,w,d,h,r=0):
 if not r:return M.cube((w,d,h)).translate((x-w/2,y-d/2,z))
 return M.batch_hull([cyl(x+i*(w/2-r),y+j*(d/2-r),z,h,r) for i in (-1,1) for j in (-1,1)])
scene=t.Scene()
def save(name,obj,color,printable=True):
 a=obj.to_mesh();mesh=t.Trimesh(a.vert_properties[:,:3],a.tri_verts)
 assert mesh.is_watertight and mesh.is_volume and len(mesh.split())==1,name
 mesh.apply_transform(np.diag([1.,-1.,1.,1.]))
 mesh.apply_translation([0,60,0])
 mesh.visual.vertex_colors=[*bytes.fromhex(color),255]
 scene.add_geometry(mesh.copy(),node_name=name,geom_name=name)
 if printable:
  mesh.apply_translation([0,0,-mesh.bounds[0,2]])
  mesh.export(name+'.stl')
 print(name,round(mesh.volume,2))
# CAD local z=0 at PCB display face. positive z toward screen
ivory='E5E3D9';navy='1B303A';mint='55D5BD'
def shell(z,h):return box(28.65,30,z,55.3,62,h,5)
def void(z,h):return box(28.65,30,z,44.3,56.9,h,2.8)
base=shell(-8,14)-void(-6,14)
lid=shell(6,11)-void(4,11)
lid-=box(24.145,29.28,14,30.6,37.8,5,1.7)
# side header, camera ribbon and USB plug openings
for cut in [box(4,30,-3,10,45,11),box(24.95,59,-6.8,27.1,9,7.5)]:
 base-=cut;lid-=cut
for x in [3.95,53.35]:
 for y in [4.8,55.2]:
  bore=cyl(x,y,-10,30,1.15)
  base=base-bore-cyl(x,y,-9,3.2,2.43)
  lid=lid-bore-cyl(x,y,15,4,2.18)
for i in range(6):base-=box(12+i*3.5,30,-9,1.7,22,5,.8)
for i,x in enumerate([9.54,38.75]):
 y=55.4
 base+=cyl(x,y,-6.1,4.5,1.9)
 base-=cyl(x,y,-9,10,1.12)
 spacer=cyl(x,y,0,10,1.9)-cyl(x,y,-1,12,1.12)
 save('standoff'+str(i),spacer,navy)
 lid-=cyl(x,y,14,5,2.45)
# Two edge rests near the opposite end
for x in [10,38.3]:base+=box(x,2.05,-6.1,3,2.1,4.5,.35)
for i,y in enumerate([12.6,24.2,35.8,47.4]):
 x=45.79
 lid+=cyl(x,y,12,3.5,4.5)
 lid-=cyl(x,y,11,8,3.05)
 key=cyl(x,y,9.8,1.96,3.65)+cyl(x,y,11.7,6.3,2.77)
 assert (key^lid).volume()<.001
 save('key'+str(i+1),key,['FF764D',navy,navy,mint][i])
assert (base^lid).volume()<.001
# Seekfree V2.1 front datum. Connector toward positive Y.
X,Y=19.101,29
pcb=box(X,Y+2.54,-16.1,32,27.94,1.6,5.6)
holes=[]
for x in [X-13.4,X+13.4]:
 for y in [Y-5.715,Y+5.715]:
  holes.append((round(x,3),round(y,3)))
  base+=cyl(x,y,-14.5,6.65,2.55)
  base-=cyl(x,y,-15,6.8,1.025)
  pcb-=cyl(x,y,-17,4,1.5)
  save('fastener'+str(len(holes)),cyl(x,y,-17.7,1.6,2.25)+cyl(x,y,-16.2,6.1,1.0),'889DA3',False)
holder=box(X,Y,-23.1,20.8,20.8,7,3)
for x in [X-11,X+11]:
 pcb-=cyl(x,Y,-17,4,1.2)
 holder-=cyl(x,Y,-24,9,1.2)
lens=cyl(X,Y,-32,9,6)+cyl(X,Y,-34,6,8.3)
glass=cyl(X,Y,-34.6,.6,6.6)
conn=box(X,Y+13,-14.5,14,7,2.4)
# cable route from mainboard connector, 180 degree outer loop
R=5.5
def ax(r):return cyl(0,0,0,10,r).rotate((0,90,0)).translate((X-5,60,-8.5))
arc=(ax(R+.1)-ax(R-.1))^box(X,67,-15,12,14,14)
flex=arc+box(X,57.5,-3.1,10,5.2,.2)+box(X,52,-14.1,10,16.2,.2)
base-=box(X,59,-9,12.4,8,6)
for n,obj,col in [('sensor',pcb,'124B46'),('mount',holder,'293744'),('barrel',lens,'0C1925'),('glass',glass,'246487'),('socket',conn,'DEDABF'),('flex',flex,'C88533')]:
 assert (base^obj).volume()<.001,n
 save(n,obj,col,False)
Path('孔位.csv').write_text('X_mm,Y_mm\n'+''.join(f'{x},{y}\n' for x,y in holes))
# optical cover, clearance for the sensor PCB and its connector
front=shell(-26,18)-box(28.65,30,-24,51.9,58.6,17,3.5)
for x in [3.95,53.35]:
 for y in [4.8,55.2]:
  front+=cyl(x,y,-24.3,16.3,2.8)
  front-=cyl(x,y,-28,22,1.15)
  front-=cyl(x,y,-27,3,2.43)
front-=cyl(X,Y,-28,6,10.65)
front-=box(X,60,-17,12.6,6,10)
for y in [13,18,23,28,33,38,43,48]:
 front-=box(55.5,y,-15,5,2.1,8,.85)
# separate overlapping cable cap fitted after bending the ribbon
bridge=box(X-.5,64.65,-17.8,13.8,7.3,19.2,.9)-box(X-.2,63,-16.2,11.4,7.2,16)
# chamfered multi piece lens surround
def ring(z,h,r0,r1,inner):
 return M.cylinder(h,r0,r1,96).translate((X,Y,z))-cyl(X,Y,z-.2,h+.4,inner)
bezel=ring(-28.2,2.2,15.2,16,10.7)
accent=ring(-29.1,.9,14.55,14.55,10.7)
rim=ring(-31.4,2.3,13.6,14.2,10.7)
for i in range(56):
 a=math.pi*i/28
 rim-=cyl(X+14.03*math.cos(a),Y+14.03*math.sin(a),-32,3.2,.41)
grip=box(46,30,-30.2,14,43,4.2,5.8)
for i in range(6):grip-=box(41.5+i*1.8,30,-31,1,34,1.6,.44)
plug=box(31.242,69,-6.6,10.8,16,6.2)
assert (bridge^plug).volume()<.001
for n,obj,col in [('body',front,ivory),('bridge',bridge,navy),('lens_base',bezel,navy),('copper',accent,'ED824B'),('focus_guard',rim,'334754'),('grip',grip,'223843')]:
 for o in [base,pcb,holder,lens,glass,flex,conn]:
  assert (obj^o).volume()<.001,(n,(obj^o).volume())
 save(n,obj,col)
save('tray-camera',base,navy);save('face',lid,ivory)
board=box(24.145,30,-1.6,34.29,55.88,1.6,2.54)+box(45.1,30,-1.6,10.38,42,1.6,1.5)
panel=box(24.145,30,10,34.29,55.88,1.6,2.54)
for x in [9.54,38.75]:
 board-=cyl(x,55.4,-2,3,1.1)
 panel-=cyl(x,55.4,9,4,1.1)
for o in [board,panel]:
 for shellpart in [base,lid]:
  assert (o^shellpart).volume()<.001,(o^shellpart).volume()
save('pcb_mock',board,'15584D',False)
save('tft_board_mock',panel,'113846',False)
save('display_mock',box(24.145,29.28,11.6,31.69,43.4,2.8,1), '102431',False)
save('lcd_mock',box(24.145,29.28,14.4,28.21,35.26,.05,.3),'266879',False)
for i,(name,g) in enumerate(scene.geometry.items()):
 if name in ['body','bridge','grip','lens_base','copper','focus_guard']:
  print(name,'bounds',np.round(g.bounds,2).tolist())
scene.export('KITE-P01.glb')

