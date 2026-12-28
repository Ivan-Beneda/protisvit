"""A restored observatory catalogue. All rotations are local to the hinge."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).parent))
from Metalwork import *

export = Work()


def bolts(m,center,axis,radius,count,size=1.3,material="Steel",offset=0):
    q=axes(axis)
    for i in range(count):
        a=tau*i/count+offset
        p=Vector(center)+q@Vector((radius*cos(a),radius*sin(a),0))
        m.drum(p,axis,size,size*.78,material,.09*size,8)

def wheel(m,center,radius,axis,length):
    v=Vector(axis).normalized()
    m.drum(center,v,radius,length,"Ink",radius*.11,30)
    for s in (-1,1):
        m.drum(Vector(center)+v*(s*length*.5),v,radius*.73,length*.17,"Steel",radius*.05,24)
        m.drum(Vector(center)+v*(s*length*.6),v,radius*.49,length*.15,"Brass",radius*.04,18)

m=Model()
for z,r,h,mat in [(1.8,81,3.6,"Black"),(5,73,4.7,"Steel"),(8.7,66,2.7,"Coat"),
                  (12,51,4.9,"Brass"),(16,43,4,"Ink"),(21,27,6.6,"Steel"),(26,21,5,"Black")]:
    m.drum((0,0,z),Z,r,h,mat,.84,56)
m.ring((0,0,6.4),Z,72,3,3,"Pilot",72)
bolts(m,(0,0,7.9),Z,69,12,1.58)
for i in range(7):
    a=12.*(i-3)
    v=Vector((-1,0,0))
    p=rot((0,0,a))@v
    m.box(p*54+Vector((0,0,10.48)),(12,2.3,.65),"Milk",.18,(0,0,a))
m.drum((0,0,30),Z,14,18,"Graphite",.8)
m.ring((0,0,33),Z,18,5,4,"Brass",36)
export.save("Pedestal",m)

# Open-backed double silvered heliostat, pivots about Z. Zero is its optical axis.
m=Model()
for side in (-1,1):
    y=side*111.5
    m.box((0,y,0),(15,8.7,239),"Ink",2.7,segments=3)
    m.box((0,y+side*5,0),(11,4.2,197),"Brass",1.3)
    for x in (-7.68,7.68):
        m.box((x,y,0),(1.2,4.1,216),"Steel",.48)
        for t in range(5):
            z=-93+46.5*t
            m.drum((x*1.12,y,z),X,1.41,1.7,"Black",.28,8)
    z=side*117.5
    m.box((0,0,z),(15,220,9),"Ink",2.4)
    for x in (-7.62,7.62):
        m.box((x,0,z),(.95,185,3.95),"Brass",.45)
        for t in range(-9,10):
            m.box((x*1.07,t*9,z),(.55,1.23,3.9 if t%3==0 else 1.77),"Milk",.18)
    wheel(m,(0,side*119,0),17,Y,13)
    m.box((0,side*117,-57),(15,8.7,113),"Graphite",2.4)
    m.rod((0,side*120,-69),(0,side*48,-122),5,"Steel",16,.58)
    m.rod((0,side*119,-69),(0,side*81,-97),7,"Brass",16,.72)
    m.tube([(8,side*118,-7),(12,side*127,-26),(15,side*129,-69),
            (17,side*112,-96),(11,side*86,-111),(6,side*52,-123)],1.48,"Signal",9)
m.box((0,0,-122),(22,247,9),"Steel",2.38)
m.drum((0,0,-121),Z,25,11,"Coat",1.42)
for side in (-1,1):
    for high in (-1,1):
        for x in (-9,9):
            m.box((x,side*94,high*110),(1.68,26,3.17),"Lamp",.6)
            m.box((x,side*106,high*98),(1.68,3.17,26),"Lamp",.6)
    for x in (-8.9,8.9):
        m.box((x,side*106,0),(1.3,2.65,26),"Lamp",.49)
        m.box((x,0,side*112),(1.3,26,2.65),"Lamp",.49)
m.drum((0,0,124),Z,8.4,8.1,"Black",.56)
m.drum((0,0,132),Z,5.5,9.3,"Lamp",.73)
m.drum((0,0,137),Z,6.1,1.9,"Brass",.59)
export.save("Heliostat",m,detail=True)

m=Model()
# Silver sheet. Front and rear are rendered from outside the solid section.
m.panel((-.56,0,0),214,226,"Silver")
m.panel((.56,0,0),214,226,"Silver",(0,0,180))
# The virtual eye looks toward the obverse. Flip UV, never the projection,
# so the reflected scene keeps clockwise winding and front-face culling.
m.faces=[(slot,ids,normals,tuple((1-u,v) for u,v in coords))
         for slot,ids,normals,coords in m.faces]
export.save("Silver",m,detail=True)

# A floating alignment reticle made from enamel fired onto the optical plate.
m=Model()
for side in (-1,1):
    m.hoop((side*1,0,0),X,11.3,.47,"Lamp",44)
    for a in range(4):
        u=Vector((0,cos(a*pi/2),sin(a*pi/2)))
        q=Vector((side*1,0,0))
        m.rod(q+u*7.9,q+u*17.6,.6,"Lamp",8)
        m.rod(q+u*24,q+u*84,.11,"Steel",6)
        for i in range(6):
            v=Vector(X).cross(u)
            p=q+u*(28+i*10)
            r=2.1 if i%2==0 else 1.18
            m.rod(p-v*r,p+v*r,.21,"Milk",6)
    m.sphere((side*1,0,0),1.2,"MeterLight",sides=12,rings=6)
export.save("Fiducial",m,detail=True)

m=Model()
# Bifurcated brass sensor cradle anchored through the marble slab.
m.drum((0,0,-152),Z,67,8,"Ink",1.8,40)
m.drum((0,0,-145),Z,59,6,"Brass",1,40)
bolts(m,(0,0,-141),Z,51,12,1.77,"Black")
m.drum((0,0,-126),Z,33,33,"Coat",2.6,32)
for side in (-1,1):
    m.rod((0,side*13,-122),(0,side*66,-69),8.1,"Steel",20,.8)
    m.rod((0,side*65,-71),(0,side*65,-4),5.6,"Steel",20,.92)
    m.rod((0,side*64,-79),(0,side*64,-44),9,"Brass",20,.93)
    wheel(m,(0,side*66,0),12.2,Y,19)
    m.tube([(5,side*11,-116),(7,side*32,-92),(9,side*40,-72),(10,side*47,-49),
            (11,side*49,-22)],2.1,"Black",10)
m.shell(O,X,[(-25,58),(-16,66),(5,66),(16,63),(34,46),(35,18),(8,18),(-27,49)],"Coat",64)
for x,r,w,h,mat in [(-24,62,7,5,"Brass"),(-20,67,2.7,6,"Black"),(-11,67,4.5,6,"Lamp"),
                    (7,67,3,7,"Steel"),(16,63,5,6,"Brass"),(32,44,12,11,"Black")]:
    m.ring((x,0,0),X,r,w,h,mat,52)
bolts(m,(-27,0,0),X,59,20,1.23)
for i in range(26):
    a=i*360/26
    m.place(O,(a,0,0))
    m.box((-1,66.1,0),(12,1.2,4.2),"Graphite",.52)
m.place()
m.sphere((-9,0,0),(31,48.6,48.6),"Sensor",sides=38,rings=22)
m.hoop((-19,0,0),X,49.5,2,"Lamp",64)
m.drum((27,0,0),X,39,16,"Graphite",3)
export.save("Receiver",m,detail=True)

m=Model()
for i in range(6):
    m.place(O,(i*60,0,0))
    m.box((-45,42,2),(4,16,5.58),"Lamp",1.3,(17,0,0))
m.place()
m.hoop((-43,0,0),X,23.5,1.84,"Lamp",48)
m.hoop((-42,0,0),X,29,1.08,"Brass",48)
export.save("Scale",m,detail=True)

m=Model()
# Wall-mounted negative carrier. The emulsion sits just aft of the front lip.
m.box((3.72,0,0),(6,156,147),"Graphite",1.4)
m.box((.92,0,0),(2.6,153.4,143.5),"Brass",.9)
m.box((-.36,0,0),(1.18,150,140),"Ink",.54)
m.panel((-1.15,0,3.8),127,113,"Film")
for side in (-1,1):
    m.box((-1.15,side*68,3.8),(1.21,4.6,114),"Brass",.41)
    for j in range(13):
        m.box((-1.92,side*68,-47+8.32*j),(.58,2.91,4.94),"Black",.24)
    m.box((-1.96,side*58,-61),(.89,20,2.8),"Lamp",.33)
    for z in (-63,63):
        m.drum((-1.3,side*72,z),X,1.38,1.43,"Steel",.25,8)
m.panel((-1.23,0,-61.1),54,8.7,"Number")
export.save("Archive",m,detail=True)

m=Model()
# Door blades retract into a timber-lined reveal. One blade is mirrored in use.
m.box((0,0,0),(10,137,311),"Ink",1.38)
m.box((-5.1,0,0),(1.5,130,306),"Veneer",.55)
for y in (-66.2,66.2):
    m.box((-6.15,y,0),(.9,2.48,311),"Brass",.21)
for z in (-154.1,154.1):
    m.box((-6.15,0,z),(.93,135,2.28),"Brass",.21)
m.box((-6.35,0,24),(.89,131,81),"Black",.39)
m.box((-6.94,0,24),(.78,127,76),"Coat",.3)
for j in range(9):
    m.box((-7.45,-53+j*13.3,24),(.91,2,68),"Ink",.38)
m.box((-8.13,0,24),(1.05,125,2.68),"Lamp",.29)
m.box((-6.27,0,-141),(.77,129,20),"Titanium",.29)
export.save("Shutter",m)
