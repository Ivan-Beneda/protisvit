"""V‑6 conservation flash. Built in centimetres around its lens axis.

The camera looks towards +X. The hinged rear bridge carries six amber windows,
a thermal pointer, a ceramic range chart and a photographic exposure dial.
"""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).parent))
from Metalwork import *

export = Work()


m = Model()
# Double shell, rubber lower shoe, textured side grips.
m.box((-.25,0,-.6), (12.2,12.6,10.6), "Coat", 1.04, segments=5)
m.box((-.3,0,-4.75), (12.3,12.9,1.3), "Ink", .5, segments=4)
m.box((-.1,0,4.14), (12.1,13.2,1.7), "Titanium", .51, segments=5)
m.box((-.4,0,4.8), (11.4,12.9,.72), "Graphite", .32, segments=4)
m.box((-4.9,0,4.75), (2.65,11,.96), "Black", .29)
for side in (-1,1):
    m.box((.1,side*6.28,-.35), (9.94,.37,7.3), "Leather", .16)
    m.box((-.2,side*6.52,.41), (7.55,.14,3.8), "Ink", .06)
    m.box((-.2,side*6.6,.41), (7.47,.05,3.72), "Steel", .01)
    m.panel((-.2,side*6.64,.41),7.4,3.63,"Nameplate",(0,0,90 if side<0 else -90))
    for j in range(12):
        m.box((-3.9+j*.63,side*6.27,-2.61), (.18,.61,1.5), "Coat", .07)
    m.ring((4,side*6.68,2.1), Y, .58, .22, .58, "Brass", 16)
    m.ring((-4.1,side*6.75,2.54), Y, .63, .22, .7, "Titanium", 16)
    m.box((2.3,side*5,-4.8), (3.3,1.5,2.44), "Ink", .32)
    m.box((-3.8,side*4.3,5.08), (1.45,1.86,.42), "Steel", .08)
    m.drum((-3.8,side*4.3,5.4),Z,.55,.31,"Signal" if side<0 else "Brass",.08,20)
    m.drum((-3.8,side*4.3,5.57),Z,.34,.07,"Black",.03,20)

# Laminated rear door. Meter plane tilts upward to meet the eye.
for x,w,h,s,mat in [(-6.19,12.2,8.52,.9,"Ink"),(-6.45,11.72,8.31,.72,"Steel"),
                    (-6.7,11.48,8.12,.54,"Coat"),(-6.97,10.7,7.4,.15,"Leather")]:
    m.box((x,0,.49),(s,w,h),mat,min(.24,s*.45))
m.place((-6.88,-1.74,2.05),(0,12,0))
for x,w,h,d,mat in [(0,7.9,4.32,1.51,"Black"),(-.37,7.71,4.13,1.18,"Brass"),
                    (-.64,7.44,3.92,.88,"Ink"),(-.86,7.19,3.66,.52,"Milk")]:
    m.box((x,0,0),(d,w,h),mat,min(.27,d*.46),segments=4)
m.panel((-1.15,0,0),6.95,3.43,"Meter")
for j in range(-12,13):
    a=j*.084
    length = .52 if j%4 == 0 else .30 if j%2 == 0 else .18
    base = Vector((-1.18,0,-1.47))
    n = Vector((0,sin(a),cos(a)))
    m.rod(base + n*(3.25-length), base + n*3.25, .033 if j%4==0 else .019,
          "Signal" if j>=9 else "Ink",6)
m.drum((-1.36,0,-1.47),X,.38,.35,"Black",.05,24)
m.drum((-1.55,0,-1.47),X,.23,.09,"Brass",.025,20)
m.box((-1.27,0,-1.72),(.68,4.7,.44),"Steel",.18)
m.place()
# Charge bar with six independently lit ceramic switches.
m.box((-7.03,.16,-1.89),(.88,10.96,2.67),"Ink",.22)
m.box((-7.46,.16,-1.89),(.27,10.22,2.24),"Black",.11)
for j in range(6):
    y = (j-2.5)*1.58+.16
    m.box((-7.61,y,-1.86),(.26,1.43,1.76),"Titanium",.11)
    m.box((-7.71,y,-1.86),(.20,1.26,1.66),"Black",.085)
    m.box((-7.82,y,-1.86),(.18,.95,1.38),f"Cell{j}",.08,segments=3)
    m.box((-7.92,y,-1.51),(.04,.77,.07),"Milk",.01)
for y in (-5.53,5.53):
    for z in (-3.13,4.1):
        m.drum((-6.94,y,z),X,.277,.21,"Steel",.04,14)
        m.box((-7.05,y,z),(.032,.39,.069),"Black",.012,(42,0,0))
for i,(r,h,s,mat) in enumerate([(1.83,.41,.13,"Ink"),(1.59,.66,.29,"Steel"),
                                  (1.38,.73,.45,"Signal"),(.85,.51,.73,"Brass"),(.49,.27,1,"Ink")]):
    m.drum((-7.07-s,3.93,2.05),X,r,h,mat,.066,36)
for j in range(24):
    a = tau*j/24
    m.box((-7.61,3.93+1.4*cos(a),2.05+1.4*sin(a)),(.49,.11,.093),"Graphite",.035,(j*15,0,0))
m.box((-8.27,3.93,2.05),(.06,1.08,.12),"Milk",.025,(-31,0,0))

# Knurled dial and calibrated plate seen across the top of the receiver.
for side in (-1,1):
    x,y = -.99,4.16*side
    for z,r,h,mat in [(5.24,2.0,.38,"Ink"),(5.58,1.72,.52,"Brass" if side>0 else "Steel"),
                      (5.89,1.54,.12,"Graphite"),(6.09,.86,.37,"Black"),(6.34,.59,.22,"Steel")]:
        m.drum((x,y,z),Z,r,h,mat,.055,36)
    for j in range(24):
        a=tau*j/24
        m.box((x+1.72*cos(a),y+1.72*sin(a),5.58),(.12,.129,.421),"Steel",.041,(0,0,j*15))
        if j%2 == 0:
            m.box((x+1.26*cos(a),y+1.26*sin(a),5.98),(.35,.076,.064),"Milk",.026,(0,0,j*15))
m.box((.41,0,5.36),(7.81,3.72,.87),"Ink",.34)
m.box((-.55,0,5.81),(3.8,3.35,.2),"Titanium",.08)
for side in (-1,1):
    m.box((-1,side*1.35,6.12),(2.93,.48,.56),"Ink",.14)
    m.box((-1,side*1.28,6.43),(2.94,.73,.19),"Steel",.08)
m.box((-1.14,0,5.97),(1.54,1.4,.24),"Brass",.11)
m.box((2.69,0,5.98),(1.1,2.59,.49),"Ink",.15)

# The rigid dovetail supports a sliding optical carriage.
m.box((8.4,0,-4.52),(8.64,9.43,2.22),"Ink",.6)
m.box((15.33,0,-4.82),(19,7.24,1.33),"Coat",.45)
for side in (-1,1):
    y=4.63*side
    m.drum((15.22,y,-3.14),X,.56,19.7,"Titanium",.14,20)
    m.ring((23.83,y,-3.14),X,.81,.39,1.79,"Ink",16)
    m.drum((24.93,y,-3.14),X,.35,.86,"Brass",.11,18)
    m.ring((7.3,y,-3.14),X,.92,.44,2.1,"Brass",20)
    m.box((12.9,y,-4.84),(10.75,1.36,2.37),"Black",.45)
    m.drum((13.92,y*1.14,-4.85),Y,.84,1.37,"Signal",.18,24)
    m.box((13.92,y*1.36,-4.85),(.91,.18,.18),"Titanium",.08)
for x,r,h,mat in [(5.92,5.49,1.14,"Graphite"),(6.72,5.16,.83,"Brass"),
                  (7.29,4.98,1.1,"Ink"),(10.43,4.71,6.26,"Steel")]:
    m.drum((x,0,0),X,r,h,mat,.13,48)
for j in range(9):
    m.drum((8.04+j*.55,0,0),X,4.91,.37,"Black",.09,36)
m.tube([(6.34,-5.5,.7),(7,-6.29,-1.2),(9,-6.91,-2.2),(12,-7.2,-2.7),
        (16,-6.9,-2.6),(18,-6.2,-1.8),(19,-5,.5)],.225,"Signal",12)
for side in (-1,1):
    m.drum((5.21,5.79*side,.71),X,.73,3,"Brass",.08,20)
    m.drum((5.79,5.79*side,.71),X,.47,2.2,"Black",.06,20)

# Lower grip and trigger.
m.box((.4,0,-9.6),(5.63,4.82,10.1),"Ink",1.33,(0,12,0),4)
m.box((-.56,0,-14.21),(6.3,5.25,1.69),"Coat",.63,(0,12,0))
m.tube([(1,0,-10.65),(6.43,0,-10.65),(7.9,0,-9.5),(7.9,0,-5)],.36,"Black",10)
m.tube([(4.9,0,-5),(4.5,0,-6.68),(4.58,0,-8),(5.69,0,-9)],.31,"Signal",12)
m.box((15,0,-6.65),(12.47,6.29,3.58),"Ink",1.28,segments=4)
for i in range(9):
    m.box((10.4+i*1.13,0,-6.54),(.75,6.74,4.01),"Leather",.35,segments=3)
export.save("Projector",m,detail=True)

m=Model()
# Main carriage is a separate mechanical element. The bell narrows at its rear.
profile=[(11.9,4.87),(12.3,5.21),(13.7,5.21),(14.6,4.89),(17.36,4.89),
         (18.82,5.28),(20.12,5.28),(21.72,4.62),(24.53,4.44),
         (26.52,5.3),(29.15,5.3),(29.15,4.72),(24.92,3.94),(11.9,3.94)]
m.shell(O,X,profile,"Graphite",64)
m.drum((25.25,0,0),X,4.36,1,"Black",.11,48)
m.sphere((26.11,0,0),(.86,4.08,4.08),"Lens",sides=40,rings=20)
for x,r,h,mat in [(12.58,5.43,.88,"Brass"),(13.45,5.42,.51,"Black"),
                  (14.72,5.32,1.63,"Coat"),(15.71,5.34,.39,"Steel"),
                  (17.08,5.08,.45,"Pilot"),(17.92,5.35,.93,"Brass"),
                  (19.92,5.68,3.18,"Ink"),(21.86,5.64,.76,"Steel"),
                  (22.68,5.02,.93,"Black"),(25.71,5.01,.71,"Signal"),
                  (26.84,5.53,.81,"Coat"),(27.5,5.5,.35,"Pilot"),
                  (28.61,5.6,1.84,"Ink"),(29.58,5.56,.31,"Titanium")]:
    m.ring((x,0,0),X,r,.5,h,mat,48)
for j in range(52):
    a=tau*j/52
    m.box((19.92,5.68*cos(a),5.68*sin(a)),(2.84,.17,.34),"Graphite",.078,(j*360/52,0,0))
    m.box((14.72,5.31*cos(a),5.31*sin(a)),(1.19 if j%4==0 else .63,.095,.073),
          "Signal" if j%13==0 else "Milk",0,(j*360/52,0,0))
m.box((26.84,0,5.55),(1.26,.97,.9),"Black",.19)
m.box((26.88,0,5.99),(.91,.4,.65),"Pilot",.08)
export.save("Carriage",m,detail=True)

m=Model()
m.rod(O,(0,0,3.02),.085,"Signal",10,0,.036)
m.box((0,0,.48),(.09,.15,.96),"Black",.04)
export.save("Needle",m,detail=True)

# Leather gloves over coarse ribbed cuffs. The supporting hand is palm up.
# Use continuous tapered profiles to hide the articulation pinch under seams.
def glove_digit(model, path, thickness):
    width=[thickness*r for r in (1,.99,.92,.91,.89,.76,.53,.26)]
    model.tube(path, width[:len(path)], "Hide", 16)
    model.sphere(path[-1], width[len(path)-1]*1.05, "Hide",sides=16,rings=8)
    for j in (2,4):
        model.hoop(path[j], Vector(path[j+1])-Vector(path[j-1]), width[j]*.966,.044,
                   "Thread",18,6)

def sleeve(model, wrist, elbow):
    d=Vector(elbow)-Vector(wrist)
    model.rod(wrist,elbow,4.51,"Canvas",26,.28,7.25)
    for j in range(8):
        model.hoop(Vector(wrist) + d.normalized()*(.61+j*.48),d,4.69,.258,"Thread",26,8)
    for j in range(5):
        model.drum(Vector(wrist) + d.normalized()*(6+j*2.85),d,5.44+j*.48,2.93,
                   "Canvas",.76,26,taper=5.96+j*.38)
    model.ring(Vector(wrist)+d.normalized()*5.28,d,5.55,1.02,2.32,"Leather",26)
    model.hoop(Vector(wrist)+d.normalized()*5.42,d,5.53,.17,"Signal",26,6)

m=Model()
sleeve(m, (13.19,-5.22,-12.1),(-16.1,-19.7,-21.5))
m.sphere((15.7,-2.4,-9.67),(5.62,5.17,2.57),"Hide",(0,4,-21),26,14)
m.sphere((17.36,-4.29,-8.56),(3.9,2.26,2.21),"Hide",(0,15,12),24,12)
glove_digit(m,[(15,-4.46,-10.87),(15,-5.37,-9.07),(15.73,-5.7,-7.44),
               (16.88,-5.97,-6.14),(18,-5.83,-5.11),(19.11,-5.31,-4.21),
               (19.53,-5.17,-3.86),(19.93,-4.93,-3.71)],1.43)
for i in range(4):
    x = 20.48-i*2.11
    h = (0,.66,.49,-.56)[i]
    glove_digit(m,[(x-.89,-1.23,-10.11),(x-.21,.69,-9.89),(x+.19,2.49,-9.12),
                   (x+.26,3.46,-8.54),(x+.19,4.09,-7.21),(x+.16,4.18,-6.33+h),
                   (x,3.95,-5.8+h),(x-.12,3.71,-5.55+h)],1.11 if i<3 else .98)
m.tube([(11.52,-8.01,-11.72),(14.37,-7.29,-10.69),(17.96,-6.12,-9.36),
        (21.16,-3.32,-8.83)],.116,"Thread",9)
m.sphere((16.43,-6.28,-9.84),(2.14,.42,1.12),"Coat",(0,13,16),20,10)
export.save("Support",m,detail=True)

m=Model()
sleeve(m, (-5.4,2.8,-13.93),(-23.19,11.62,-26.91))
m.sphere((-2.64,2.78,-10.98),(5.12,3.02,4.73),"Hide",(10,30,-5))
for i in range(3):
    z=-10.38-i*1.76
    glove_digit(m,[(-1,3.77,z),(.99,3.31,z),(2.38,2.41,z),(3.16,1.41,z),
                   (3.44,.14,z),(3.24,-1.22,z),(2.81,-2.08,z),(1.92,-2.54,z)],1.04-i*.066)
glove_digit(m,[(1.1,3.44,-7.21),(2.63,3.08,-7.21),(4.71,2.31,-7.46),
               (5.62,1.21,-7.69),(5.71,.19,-7.79),(5.47,-.74,-7.79),
               (5.27,-1.26,-7.66),(5.11,-1.46,-7.55)],.99)
glove_digit(m,[(-5,1.87,-11.03),(-4.42,.05,-9.66),(-3.65,-1.26,-8.97),
               (-2.82,-2.27,-8.04),(-1.77,-2.77,-7.53),(-.39,-3.04,-7.07),
               (.53,-3.03,-6.92),(.96,-3,-6.85)],1.42)
export.save("Grip",m,detail=True)
