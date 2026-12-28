"""Fictional 1960s exhibits, display furniture, fixtures and roof profiles."""
from random import Random
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).parent))
from Metalwork import *

export = Work()


def strip(model,curve,width,depth,roll,material,n=112,closed=False):
    points,faces,uv=[],[],[]
    last=tangent=None
    for i in range(n+int(not closed)):
        t=i/n
        center=Vector(curve(t))
        direction=(Vector(curve(t+.0001))-Vector(curve(t-.0001))).normalized()
        if tangent is None:
            tangent=direction.orthogonal().normalized()
        tangent=(tangent-direction*direction.dot(tangent)).normalized()
        across=direction.cross(tangent)
        distance=roll(t)
        x=tangent*cos(distance)+across*sin(distance)
        y=direction.cross(x)
        for j,(u,v) in enumerate([(-1,-1),(1,-1),(1,1),(-1,1)]):
            p=center+x*width(t)*u+y*depth*v
            points.append(p);uv.append((t*6,j/4))
            if i<n:
                k=(j+1)%4
                following=(i+1)%n if closed else i+1
                faces.append((i*4+j,i*4+k,following*4+k,following*4+j))
    if not closed: faces.extend([(3,2,1,0),(n*4,n*4+1,n*4+2,n*4+3)])
    model.custom(points,faces,material,uv)

m=Model()
# Folding a red strip along the path followed by a shadow at a train station.
def shadow(t):
    x=122*sin(t*3.1*pi)+41*sin(t*7*pi)
    y=93*sin(t*4.6*pi)+53*cos(t*pi*3.2)
    z=t*482+38
    return (x,y,z)

for w,mat in [(0,"Vermilion"),(1,"Bronze")]:
    f=lambda t:(shadow(t)[0]*(-1 if w else 1),shadow(t)[1]*(.82 if w else 1),shadow(t)[2])
    strip(m,f,lambda t:43+23*cos(t*pi*4),5.41,lambda t:pi*t*3.1+w*.8,mat,192)
    m.tube([Vector(f(i/96))+Vector((7,-6,11)) for i in range(97)],4.84,"Brass",10)
m.drum((0,0,14),Z,204,28,"Black",3.1,80)
m.drum((0,0,29),Z,192,6,"Vienna",1.77,72)
m.ring((0,0,33),Z,183,2.4,2.4,"Brass",72)
for i in range(6):
    a=tau*i/6
    m.drum((164*cos(a),164*sin(a),33),Z,5.6,2.4,"Graphite",.4,10)
export.save("Fold",m,nanite=True)

m=Model()
# Standing waves. Alternating thin rods trace a warped ruled surface.
m.box((0,0,13),(229,283,26),"Black",3.8)
m.box((0,0,31),(217,271,11),"Veneer",2.5)
pathA=[];pathB=[]
for j in range(34):
    t=j/33
    a=Vector((83*cos(t*pi),221*(t-.5),38))
    b=Vector((-73+144*t,121*cos(t*pi*1.77),248+77*sin(t*pi*1.41)))
    m.rod(a,b,1.97,"Brass" if j%4 else "Steel",10,.23)
    m.rod(b,b+(b-a)*.06,2.6,"Ochre",10,.4)
    pathA.append(a);pathB.append(b)
m.tube(pathA,6.12,"Bronze",12)
m.tube(pathB,6.7,"Bronze",12)
for side in (-1,1):
    m.rod((side*91,side*103,37),pathB[0 if side<0 else -1],7.2,"Vermilion",14,.7)
m.sphere((-21,21,172),49,"Bronze",sides=44,rings=22)
export.save("Harp",m,nanite=True)

m=Model()
# Nine suspended orbital sections wind up through a two-storey conservatory.
m.drum((0,0,16),Z,173,32,"Graphite",3.8,64)
m.drum((0,0,31),Z,158,11,"Steel",1.8,64)
m.drum((0,0,345),Z,7.3,654,"Brass",.9,22)
for j in range(9):
    t=j/8
    m.place((0,0,84+572*t),(28*sin(t*tau),32*cos(t*tau),t*240))
    radius=82+118*sin(t*pi)
    m.hoop(O,Z,radius,7.51,"Bronze",92,10)
    m.hoop(O,Z,radius-13,1.5,"Milk",86,8)
    m.rod((-radius,0,0),(radius,0,0),2.61,"Brass",9,.32)
    m.drum(O,Z,15,34,"Black",.92)
    m.sphere((radius,0,0),19,"Vermilion",sides=20,rings=14)
    m.sphere((-radius,0,0),11,"Steel",sides=16,rings=10)
m.place()
m.sphere((0,0,701),51.9,"Vermilion",sides=36,rings=24)
export.save("Spiral",m,nanite=True)

m=Model()
for y in (-21.,21.):
    m.box((0,y,31),(236,5.6,7.8),"Black",.86)
for x in (-97.,97.):
    m.box((x,0,28),(6.1,59,5.7),"Steel",.8)
    for y in (-23.,23.):
        m.rod((x,y,29),(x*1.06,y*1.17,2),2.93,"Black",14,.46,1.8)
        m.drum((x*1.06,y*1.17,1.2),Z,3.98,2.4,"Ink",.6,12)
for j in range(10):
    y=-27.9+6.2*j
    m.box((0,y,39.7),(254,5.65,7.7),"Veneer",.84,segments=3)
    for x in (-97.,97.):
        m.drum((x,y,43.68),Z,.69,.27,"Brass",.09,12)
m.box((54,0,45),(93,55,3.88),"Leather",1.8,segments=4)
export.save("Bench",m,detail=True)

m=Model()
m.box((0,0,4),(136,136,8),"Black",1.8)
m.box((0,0,62),(143,143,109),"Veneer",1.5)
m.box((0,0,116),(142,142,4),"Brass",.6)
m.box((0,0,123),(143,143,10),"Vienna",1.1)
for s in (-1,1):
    for t in (-1,1):
        m.box((s*67,t*67,167),(2.3,2.3,81),"Bronze",.48)
    m.box((s*67,0,167),(.91,134,81),"Glass")
    m.box((0,s*67,167),(134,.91,81),"Glass")
    m.box((s*67,0,207),(2.3,134,2.3),"Bronze",.39)
    m.box((0,s*67,207),(134,2.3,2.3),"Bronze",.39)
m.box((0,0,207),(134,134,.94),"Glass")
m.drum((0,0,132),Z,32,8,"Graphite",1.2)
for i in range(6):
    m.place((0,0,163),(64.8,i*17.67,i*43.2))
    m.hoop(O,Z,26.8,2.26,"Brass",44,10)
m.place()
m.sphere((0,0,163),14.6,"Vermilion",sides=26,rings=16)
m.panel((-71.8,0,93),79,33,"Label")
export.save("Casework",m)

m=Model()
# Canonical laboratory spotlight, its emission axis points down.
m.box((0,0,2),(16,11,7),"Ink",1.63)
m.drum((0,0,-6),Z,3.47,12,"Graphite",.66,16)
for s in (-1,1):
    m.box((s*9,0,-22),(2.41,4.52,25),"Graphite",.57)
    m.drum((s*9.3,0,-32),X,3.4,5,"Steel",.61,14)
m.box((0,0,-11),(20,4.4,2.34),"Graphite",.5)
m.place((0,0,-32),(24,0,0))
m.drum(O,Z,8.4,27,"Black",1.,24)
for z in (-9.1,-13.1,9.7):
    m.ring((0,0,z),Z,9.4,1.63,2.46,"Steel",24)
m.drum((0,0,-13.7),Z,6.8,1.27,"Milk",.36,20)
m.tube([(0,3,13),(0,7,18),(0,8,26),(0,2,27),(0,0,22)],.61,"Black",6)
export.save("Spot",m,detail=True)

m=Model()
# Spun reflector pendant with a warm milk-glass lower diffuser.
m.shell(O,Z,[(0,42),(4,43),(12,32),(28,13),(33,11),(33,8),(21,14),(0,38)],"Enamel",38)
m.drum((0,0,.4),Z,39,2.2,"Milk",.92,36)
m.ring((0,0,4),Z,43.4,2.2,3.4,"Brass",38)
m.drum((0,0,39),Z,9.1,17,"Black",1.43,18)
m.drum((0,0,48),Z,5.1,7,"Steel",.88,16)
export.save("Pendant",m,detail=True)

m=Model()
# A bare stair flight visible through the internal courtyard.
for i in range(20):
    m.box((i*29+14.5,0,i*17.5+13.5),(29.2,237,8),"Casting",.62)
    for y in (-115.,115.):
        m.box((i*29+14.5,y,i*17.5+18),(29.5,7,3),"Black",.6)
        if i%2==0:
            m.drum((i*29+14.5,y,i*17.5+68),Z,1.6,103,"Black",.2,9)
for y in (-115.,115.):
    m.rod((4,y,112),(567,y,452),3.7,"Veneer",14,.51)
    for h in (47.,69.,91.):
        m.rod((4,y,h),(567,y,h+340),.71,"Steel",7)
m.box((290,0,159),(677,221,22),"Stone",2,(0,-31.1,0))
export.save("Flight",m,nanite=True)

m=Model()
# Pier ceiling coffer, 280 x 280, opening at z=0. Deep soffits are visible
# in the grazing illumination rather than painted into a normal texture.
for y in (-134.,134.):
    m.box((0,y,22),(280,12,44),"Casting",1.03)
for x in (-134.,134.):
    m.box((x,0,22),(12,256,44),"Casting",1.03)
m.box((0,0,42),(257,257,8),"Stone")
m.box((0,0,35),(57,57,9),"Graphite",1.4)
m.drum((0,0,29),Z,21,5,"Black",.5,20)
m.drum((0,0,27),Z,16,2,"Milk",.4,20)
export.save("Coffer",m)

m=Model()
# Repeated concrete cassette panel with recessed gasket joints and tie holes.
m.box(O,(24,280,340),"Casting",1.63)
for z in [-136.,0.,136.]:
    for y in [-108.,108.]:
        m.drum((-12.11,y,z),X,2.32,.37,"Ink",.13,10)
        m.drum((-12.34,y,z),X,1.83,.21,"Stone",.07,10)
        m.drum((-12.55,y,z),X,.69,.29,"Ink",.08,8)
export.save("Cassette",m)

m=Model()
# Distant facade with recessed glazed panels of differing occupation.
rng=Random(519)
m.box((0,0,840),(1073,1662,1680),"Stone")
for z in (0,1620): m.box((0,0,z),(1160,1740,96),"Graphite")
for k in range(5):
    m.box((0,0,k*328+183),(1086,1684,244),"Ink")
    for s in (-1,1):
        for i in range(7):
            m.box((s*548,(i-3)*232,k*328+183),(17,196,215),
                  rng.choices(["Black","Dusk","Cool","Steel"],[6,1,1,2])[0])
        for i in range(5):
            m.box(((i-2)*212,s*846,k*328+183),(186,17,215),
                  rng.choices(["Black","Dusk","Cool","Steel"],[7,1,1,2])[0])
for x,y,w,h in [(-230,200,312,246),(218,60,182,117),(90,-217,166,77)]:
    m.box((x,y,1669+h/2),(w,w*1.4,h),"Casting")
    m.box((x,y,1670+h),(w+23,w*1.4+23,23),"Black")
m.drum((0,230,1821),Z,8.51,940,"Steel",0,8)
m.drum((0,230,2301),Z,15,22,"Stripe",0,8)
export.save("Tower",m,detail=True)
