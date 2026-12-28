"""A winter garden grown in three layers. Fibonacci branch offsets, hand-set trunks."""
from random import Random
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).parent))
from Metalwork import *

export = Work()


rand=Random(761002)
r=rand.uniform
v=Vector
up=Vector(Z)

def leaf(model,a,b,width,bent,material,twist,vein=False):
    a,b=v(a),v(b)
    delta=b-a
    flat=v((-delta.y,delta.x,0)).normalized()
    side=flat*cos(twist)+up*sin(twist)
    rise=side.cross(delta).normalized()
    if rise.z<0: rise=-rise
    p=a+delta*.41+rise*bent
    q=a+delta*.76+rise*bent*.69
    pts=[a,p-side*width+rise*.16*width,p,q-side*.71*width+rise*.27*width,
         q,p+side*width+rise*.16*width,q+side*.71*width+rise*.27*width,b]
    model.custom(pts,[(0,1,2),(1,3,4,2),(3,7,4),(0,2,5),(2,4,6,5),(4,7,6)],material,
                 [(.5,0),(0,.41),(.5,.41),(.17,.76),(.5,.76),(1,.41),(.83,.76),(.5,1)],
                 smooth=True)
    if vein:
        model.tube([a,p,q,b],[.53,.39,.25,.07],"Stem",6)

def sprays(model,p,angle,scale):
    for k in range(5):
        a=angle+k*2.39+r(-.31,.31)
        branch=v((cos(a),sin(a),r(.09,.62)))*r(36,58)*scale
        q=p+branch
        model.tube([p,p+branch*.52+up*2,q],[.93*scale,.64*scale,.13*scale],"Twig",5)
        for j in range(6):
            b=a+(1 if j%2==0 else -1)*r(.22,1.43)
            center=p+branch*(.23+.151*j)
            tip=center+v((cos(b),sin(b),r(-.89,.38)))*r(15,26)*scale
            paint=rand.choices(["Leaf","Olive","Shade","Sunlit"],[3,4,5,2])[0]
            leaf(model,center,tip,r(3.2,6.6)*scale,r(1.7,4.6),paint,r(-.84,.84))

def tree(title,stem,spread):
    m=Model()
    main=list(map(v,stem))
    m.tube(main,[32,21,17,14,12,8,4,1.8],"Bark",17)
    for i in range(8):
        a=tau*i/8
        m.tube([(0,0,26),(21*cos(a),21*sin(a),9),(61*cos(a+.23),61*sin(a+.23),-5)],
               [11,8,2],"Bark",8)
    for i in range(13):
        j=2+i%5
        a=i*2.396+r(-.19,.19)
        p=main[j].lerp(main[j+1],r(.05,.81))
        length=(173-(j-2)*19)*r(.78,1.23)*spread
        q=p+v((cos(a),sin(a),r(.25,.96)))*length
        w=p.lerp(q,.31)+v((r(-19,19),r(-19,19),r(-23,16)))
        t=p.lerp(q,.64)+v((r(-22,22),r(-22,22),r(-6,31)))
        m.tube([p,w,t,q],[r(6,9),5.2,3.8,.89],"Bark",9)
        for k in range(9):
            b=a+r(-1.41,1.41)
            base=(w.lerp(t,r(.04,.94)) if k%3==0 else t.lerp(q,r(.18,.98)))
            tip=base+v((cos(b),sin(b),r(.12,1.27)))*r(36,92)
            m.tube([base,base.lerp(tip,.57)+up*r(-8,7),tip],[2.46,1.49,.43],"Bark",6)
            sprays(m,tip,b,r(.79,1.35))
    export.save(title,m,nanite=True,detail=True)

tree("Hornbeam",[(0,0,-12),(-7,1,86),(3,-7,154),(26,-18,221),
                  (31,-17,283),(3,-2,341),(-3,-8,409),(-12,11,483)],1.03)
tree("Judas",[(0,0,-11),(-14,6,45),(-25,22,93),(-54,24,142),
               (-65,-4,207),(-81,-19,275),(-62,-20,312),(-41,-32,352)],.87)

m=Model()
# Bird-of-paradise understorey with creased leaves and a thick white vein.
for i in range(34):
    a=2.399*i
    p=v((r(-13,13),r(-13,13),-4.))
    d=v((cos(a),sin(a),r(.36,1.17)))
    s=p+d*r(23,65)
    t=s+d*r(34,71)-up*r(4,44)
    m.tube([p,p.lerp(s,.52)+up*5,s],[1.38,.98,.59],"Stem",7)
    leaf(m,s,t,r(8,19),r(5,13),rand.choice(["Leaf","Shade","Olive"]),r(-.71,.71),True)
export.save("Clump",m,detail=True)

m=Model()
for i in range(17):
    a=2.399*i
    direction=v((cos(a),sin(a),0))
    side=v((-sin(a),cos(a),0))
    height=r(27,65)
    length=r(54,99)
    path=[direction*(length*t/13)+up*height*(sin(t*pi/16)) for t in range(14)]
    m.tube(path,[1.-.065*j for j in range(14)],"Stem",6)
    for j in range(2,14):
        for f in (-1,1):
            t=path[j]+(direction*r(.21,.62)+side*f+up*r(-.34,.1))*r(16,26)*(1-j*.057)
            leaf(m,path[j],t,r(1.81,3.4),r(2.2,6.1),rand.choice(["Sunlit","Olive","Leaf"]),.24*f)
export.save("Fern",m,detail=True)

m=Model()
for i in range(42):
    a=i*2.396;r0=r(18,85)
    mid=v((cos(a)*r0,sin(a)*r0,1.41))
    u=v((cos(a+r(-1,1)),sin(a+r(-1,1)),r(-.055,.084)))
    leaf(m,mid,mid+u*r(11,26),r(3.2,6.1),1.2,rand.choice(["Olive","Ochre","Twig"]),0.)
export.save("Fallen",m,detail=True)

# Skyline trees carry a deliberately cheaper silhouette.
m=Model()
m.tube([(0,0,-50),(-13,2,140),(22,18,510)],[36,23,11],"Bark",9)
for i in range(24):
    a=i*2.39
    p=v((cos(a)*r(45,180),sin(a)*r(45,180),r(346,632)))
    m.rod((0,0,213),p,11,"Bark",7,0,3.8)
    m.sphere(p,(r(95,169),r(83,139),r(91,161)),rand.choice(["Olive","Shade","Leaf"]),
             (r(-12,17),r(-22,5),r(-45,45)),10,7)
export.save("Lime",m,detail=True)
