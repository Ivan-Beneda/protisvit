"""Kinetic collection. A suspended automaton, floor engraver and two governors."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).parent))
from Metalwork import *

export = Work()


def knuckle(m,c,axis,r,h,mat="Coat"):
    g=Vector(axis).normalized()
    m.drum(c,axis,r,h,mat,.84,20)
    for f in (-1,1):
        m.drum(Vector(c)+g*(f*h*.55),axis,r*.68,h*.23,"Steel",.39,16)
        m.drum(Vector(c)+g*(f*h*.69),axis,r*.39,h*.16,"Brass",.31,8)

def vane(m,a,b,wide,thin,material,twist=0):
    # Hydroformed, tapering aerofoil with a rolled edge.
    n=11
    v,faces=[],[]
    origin=Vector(a)
    direction=Vector(b)-origin
    length=direction.length
    q=axes(direction)
    for j in range(9):
        t=j/8
        w=wide*(.21+.79*sin(t*pi)**.66)*(1.-.49*t)
        spin=twist*RadianUnit*t
        for i in range(n):
            angle=tau*i/n
            u=w*cos(angle); h=thin*sin(angle)*(.9-.48*t)+w*.07*cos(angle*2)
            v.append(origin+q@Vector((u*cos(spin)-h*sin(spin),
                                      h*cos(spin)+u*sin(spin),length*t)))
            if j<8:
                s=(i+1)%n
                faces.append((j*n+i,j*n+s,(j+1)*n+s,(j+1)*n+i))
    faces.append(tuple(reversed(range(n))))
    faces.append(tuple(range(8*n,9*n)))
    m.custom(v,faces,material,smooth=True)

RadianUnit=pi/180
m=Model()
# Nose points +X. Optical target spawned separately at (+34,0,0).
m.shell(O,X,[(-78,4),(-63,17),(-28,33),(-7,40),(11,39),(28,33),(28,28),
             (17,26),(-19,16),(-59,4)],"Enamel",40)
for x,r,w,h,mat in [(-55,24,7,10,"Ink"),(-36,32,8,7,"Brass"),(-20,37,5,8,"Graphite"),
                   (-2,41,4,10,"Coat"),(7,40,6,6,"Brass"),(21,37,7,13,"Ink"),
                   (30,35,5,6,"Stripe"),(35,34,4,7,"Black")]:
    m.ring((x,0,0),X,r,w,h,mat,40)
for side in (-1,1):
    knuckle(m,(-13,side*38,4),Y,18,23)
    m.rod((-36,side*17,4),(-56,side*48,-21),4.4,"Graphite",10,.45)
    vane(m,(-42,side*19,3),(-112,side*72,-18),17,4,"Enamel",25*side)
    m.tube([(-32,side*19,-15),(-41,side*26,-27),(-69,side*38,-29),
            (-95,side*47,-33),(-112,side*49,-41)],1.26,"Signal",9)
    m.rod((-52,side*21,2),(-85,side*28,41),2.52,"Brass",10,.4)
    m.sphere((-85,side*28,41),4.13,"Stripe",sides=14,rings=7)
for i in range(10):
    a=36*i
    m.place(O,(a,0,0))
    m.box((18,37,0),(24,3.8,5.1),"Steel",1.3,(0,0,-12))
    m.drum((28,34.4,0),X,2.1,4.1,"Brass",.35,8)
    m.box((-27,32,0),(17,4.3,7),"Ink",1.65,(0,0,15))
export.save("Kite",m,detail=True)

for side,title in [(1,"Right"),(-1,"Left")]:
    m=Model()
    b=side
    m.rod((0,0,0),(17,b*52,11),5.6,"Brass",16,.6)
    m.rod((-8,0,-2),(-14,b*48,9),3.7,"Graphite",12,.7)
    knuckle(m,(16,b*51,11),Z,7.8,11)
    m.rod((17,b*52,11),(0,b*115,0),3.7,"Steel",10,.4)
    m.tube([(0,0,-5),(14,b*16,-9),(23,b*45,4),(25,b*63,8),
            (8,b*101,-2),(-15,b*116,-7)],1.28,"Signal",10)
    for j in range(7):
        a=(13-1.6*j,b*(15+j*11),2+7*sin(j*.64))
        t=(-59-j*2.7,b*(31+j*16.1),-13+3.1*j)
        vane(m,a,t,12.3,3.2,"Brass" if j in (0,5) else "Enamel",side*(6*j-12))
        m.rod(a,t,1.66,"Graphite",9,.14,.67)
        tip=Vector(t)*.91+Vector(a)*.09
        m.rod(tip,t,1.58,"Stripe",8,.13,.81)
    export.save("Kite"+title,m,detail=True)

m=Model()
# Floor engraver. Four independently hinged pantographs borrow the structure
# of a copy stand. The sapphire spindle lives 23 cm above the central bearing.
m.sphere((-7,0,6),(72,62,54),"Ink",sides=32,rings=16)
m.shell((-10,0,1),Z,[(-41,29),(-36,53),(-8,66),(13,61),(37,46),
                       (48,25),(48,18),(35,19),(-41,17)],"Vermilion",42)
for z,r,h,mat in [(-32,57,9,"Black"),(-26,61,6,"Steel"),(-11,67,13,"Ink"),
                  (-3,67,3,"Stripe"),(1,66,7,"Brass"),(49,25,11,"Coat")]:
    m.ring((-10,0,z),Z,r,9,h,mat,38)
for i in range(18):
    m.place((-10,0,0),(0,0,i*20))
    m.box((66.1,0,-11),(4.1,9,13),"Graphite",1.)
    if i<3 or i>15: continue
    m.box((49,0,25),(14,11,45),"Coat",3.,(0,-27,0))
    m.box((58,0,24),(4,7,34),"Steel",1.5,(0,-27,0))
    m.drum((39,0,47),Z,3.3,6,"Black",.56,8)
m.place()
m.drum((35,0,22),X,42,37,"Graphite",3.3)
m.ring((51,0,22),X,44,12,11,"Brass",40)
m.ring((58,0,22),X,39,7,8,"Black",40)
for s in (-1,1):
    m.tube([(-43,44*s,22),(-44,66*s,33),(-13,72*s,38),(11,65*s,31),
            (32,44*s,29)],3.3,"Signal",12)
    m.tube([(-45,29*s,41),(-65,31*s,64),(-78,33*s,71),
            (-95,26*s,42),(-103,29*s,10)],2.3,"Black",10)
    knuckle(m,(-48,43*s,-5),Y,17.2,15)
    knuckle(m,(31,45*s,-5),Y,16.3,14)
    vane(m,(-37,18*s,45),(-105,52*s,65),16.7,5.6,"Vermilion",26*s)
m.drum((-13,0,-52),Z,12,28,"Titanium",1.16,22,taper=26)
m.drum((-13,0,-71),Z,8.5,17,"Stripe",1.,18)
export.save("Crab",m,detail=True)

m=Model()
knuckle(m,O,Y,14,19)
m.rod((6,0,1),(57,0,27),9.2,"Coat",16,1.52,6.8)
m.rod((7,0,-12),(47,0,9),3.3,"Steel",12,.64)
m.box((31,0,24),(48,16,9),"Vermilion",3.2,(0,-23,0))
m.box((34,0,29),(24,14,3.4),"Brass",.98,(0,-23,0))
knuckle(m,(57,0,26),Y,12,23)
m.rod((59,0,20),(81,0,-61),7.4,"Graphite",14,.85,5.)
m.rod((68,0,13),(78,0,-26),6.5,"Steel",16,.67)
m.rod((76,0,-22),(91,0,-54),4.9,"Coat",14,.86)
m.rod((49,0,19),(66,0,-41),3.42,"Signal",12,.6)
knuckle(m,(84,0,-59),Y,8.,14.)
m.rod((85,0,-58),(72,0,-88),6.5,"Steel",14,.91,2.5)
m.box((74,0,-88),(21,13,7),"Black",2.4)
m.tube([(6,5,4),(22,12,29),(51,11,31),(65,8,24),(61,7,-4),
        (77,8,-39)],2.2,"Black",10)
export.save("Pantograph",m,detail=True)

m=Model()
# The guardian opens like a seventeenth-century watch fusee.
m.ring(O,X,97,11,36,"Graphite",64)
m.ring((13,0,0),X,101,6,13,"Brass",64)
m.ring((22,0,0),X,98,8,9,"Stripe",64)
m.ring((30,0,0),X,94,6,15,"Ink",64)
for j in range(12):
    a=j*30.
    m.place(O,(a,0,0))
    m.rod((11,97,0),(0,121,0),4.1,"Steel",12,.66)
    m.box((0,117,0),(31,26,17),"Graphite",3.5,(0,0,13))
    m.box((9,132,0),(12,23,9),"Enamel",2.,(0,0,-16))
    m.drum((13,120,0),X,5.4,9,"Brass",1.2,12)
    m.drum((18,120,0),X,2.8,5,"Stripe",.57,8)
    m.rod((28,84,0),(57,61,0),4.32,"Steel",12,.65)
    m.box((50,64,0),(33,20,7.2),"Black",2.4,(0,0,-33))
m.place()
m.ring((62,0,0),X,65,6,13,"Brass",58)
m.ring((65,0,0),X,58,4,14,"Black",58)
export.save("Sentinel",m,detail=True)

m=Model()
for i in range(8):
    m.place(O,(45*i,0,0))
    blade=[(81,6,-3),(73,52,-26),(71,91,-19),(69,93,15),(72,64,30),(77,24,18)]
    points=blade+[(x-5,y,z) for x,y,z in blade]
    faces=[tuple(range(6)),tuple(reversed(range(6,12)))]
    for j in range(6):
        k=(j+1)%6
        faces.append((j,j+6,k+6,k))
    m.custom(points,faces,"Enamel" if i%2 else "Vermilion")
    m.rod((81,24,12),(74,77,18),2.6,"Brass",10,.38)
    m.rod((80,37,-11),(75,64,-17),1.81,"Stripe",10,.4)
    m.drum((77,78,-7),X,4,9,"Black",.71,12)
m.place()
m.drum((84,0,0),X,14,7,"Stripe",1.58,20)
export.save("Shields",m,detail=True)

m=Model()
# Common fired-glass vulnerable core, radius 31.
m.sphere(O,(29.5,30.5,30.5),"Arc",sides=26,rings=14)
m.hoop((15,0,0),X,27.5,2.4,"Ink",38)
m.hoop((22,0,0),X,22.7,2.7,"Lamp",38)
m.drum((29,0,0),X,13.4,8.5,"Black",1.,24)
m.drum((34,0,0),X,10.6,4.3,"Lamp",.91,24)
for i in range(4):
    m.place(O,(90*i,0,0))
    m.box((25.1,24.4,0),(7,15,4),"Black",1.1)
    m.box((28.9,27.4,0),(2.3,14,1.78),"Milk",.51)
export.save("Pupil",m,detail=True)

# The inverted sundial. Two eccentric gimbals turn about a moving luminous sun.
m=Model()
m.ring(O,Z,182,14,19,"Graphite",96)
m.ring((0,0,9),Z,186,8,7,"Brass",96)
m.ring((0,0,-9),Z,186,8,7,"Stripe",96)
for j in range(18):
    a=j*20.
    m.place(O,(0,0,a))
    m.drum((181,0,0),Z,9.3,43,"Steel",1.63,16)
    m.rod((187,0,0),(232,0,0),5.3,"Brass",12,.66)
    m.drum((221,0,0),X,11.3,41,"Ink",2.3,16)
    m.drum((244,0,0),X,8.3,11,"Stripe",1.65,14)
    for s in (-1,1):
        vane(m,(193,0,s*7),(236,46,s*(92 if j%3 else 126)),16.4,3.8,
             "Vermilion" if j%3==0 else "Enamel",s*33)
        m.rod((188,3,s*12),(211,31,s*69),2,"Black",8,.12)
m.place()
export.save("Crown",m,detail=True)

m=Model()
m.ring(O,Z,157,12,14,"Brass",96)
m.ring(O,Z,141,7,8,"Coat",96)
m.hoop(O,Z,132,2.8,"Lamp",96,9)
for i in range(48):
    m.place(O,(0,0,i*7.5))
    m.box((151,0,0),(17,3.6,18 if i%4==0 else 8),"Steel",.92)
    if i%8==0:
        m.sphere((143,0,0),13.1,"Vermilion",sides=16,rings=8)
        m.hoop((143,0,0),Z,13.5,1.47,"Black",18,6)
export.save("Gimbal",m,detail=True)

m=Model()
for i in range(8):
    m.place(O,(i*45,0,0))
    m.hoop(O,Z,182,4.6,"Stripe",64,8)
    for j in range(3):
        m.hoop(O,Z,173.-9*j,1.26,"Signal",68,6,.22+j*.12,.97)
        m.hoop(O,Z,173.-9*j,1.26,"Signal",68,6,pi+.22+j*.12,.97)
export.save("Umbra",m,detail=True)
