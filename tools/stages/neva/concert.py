"""Obstacles on the promenade. Local +Y follows the course."""
from workshop import *

props=finish['props']
eye=props['eye']
top=props['caseTop']
under=traps['underside']
wide=traps['tripodSpan']/2
foot=traps['tripodDepth']/2
u=traps['chestSpan']/2
v=traps['chestDepth']/2
sign=c('scarlet')
coal=c('black')
chrome=c('steel')
snow=c('white')
xpost=half+pier['rim']/2


def tripod():
    q=Kit()
    for a,b in [(-wide+.051,-foot+.05),(wide-.051,-foot+.05),(0,foot-.05)]:
        x=Vector((a,b,.041))
        y=Vector((a*.071,b*.071,eye-.14))
        f=lambda u:x.lerp(y,u)
        q.oval('Metal',x,(.051,.05,.041),coal,n=8)
        q.bar('Metal',x,f(.46),.023,chrome)
        q.bar('Metal',f(.45),y,.037,coal)
        for k in (.17,.46,.74):
            q.bar('Enamel',f(k),f(k+.044),.044,sign)
            q.box('Gilt',f(k),(.08,.106,.031),j/2)
        q.bar('Metal',f(.38),(0,0,eye*.46),.014,chrome)
    q.bar('Metal',(0,0,eye*.38),(0,0,eye-.047),.035,coal)
    q.lathe('Metal',(0,0,0),[(eye-.164,.114),(eye-.121,.117),
                  (eye-.089,.071),(eye-.024,.071),(eye,.109)],chrome)
    q.make('Rig')
    # Camera on a fluid head. Separate pivot from the opening legs.
    q=Kit()
    q.box('Metal',(0,0,eye),(.32,.198,.029),j,coal)
    q.bar('Metal',(0,0,eye-.036),(.19,-.31,eye-.26),.022,chrome)
    q.bar('Canvas',(.145,-.24,eye-.2),(.206,-.34,eye-.281),.035,coal)
    with q.at((0,0,eye+.129),yaw=pi/4):
        q.box('Metal',(0,0,0),(.296,.129,.231),.031,coal)
        q.box('Metal',(.12,-.047,0),(.072,.102,.207),.022,c('wire'))
        q.box('Metal',(0,.011,.097),(.124,.134,.089),.023,coal)
        q.box('Pane',(-.039,-.068,0),(.161,.01,.118),j,c('sky'))
        for y,d,r,key,t in [(.058,.207,.112,'Metal',coal),(.097,.046,.117,'Metal',chrome),
                  (.161,.023,.118,'Gilt',1),(.23,.021,.114,'Enamel',sign),(.263,.016,.096,'Glass',c('sky'))]:
            q.bar(key,(0,y,0),(0,y+d,0),r,t,sides=tube*2)
        for x in (-.12,.116):
            q.bar('Metal',(x,0,.094),(x,0,.14),.023,chrome)
    q.make('Camera')


def flight_case(q):
    d=.139
    gap=.018
    for x in (-u+.103,u-.103):
        for y in (-v+.091,v-.091):
            q.bar('Metal',(x-.027,y,d/2),(x+.027,y,d/2),d/2,coal,sides=tube)
            q.bar('Metal',(x-.036,y,d/2),(x+.036,y,d/2),.029,chrome,sides=tube)
            q.box('Metal',(x,y,d),(.115,.112,.108),j,chrome)
    q.box('Enamel',(0,0,(d+top)/2),(2*u-.048,2*v-.048,top-d-.048),.035,c('wine'))
    for x in (-u+.031,u-.031):
        for y in (-v+.031,v-.031):
            q.box('Metal',(x,y,(d+top)/2),(.049,.049,top-d),j,chrome)
            for z in (d+.054,top-.054):
                q.box('Metal',(x*.952,y*.931,z),(.108,.102,.108),.022,c('edge'))
    for z in (d+.033,top-.197,top-.033):
        for y in (-v+.026,v-.026):
            q.box('Metal',(0,y,z),(2*u-.054,.042,.051),j/2,chrome)
            for x in samples(.12-u,u-.12,6):
                q.oval('Metal',(x,y+(-gap if y<0 else gap),z),(.012,)*3,snow,n=6)
        for x in (-u+.026,u-.026):
            q.box('Metal',(x,0,z),(.042,2*v-.054,.051),j/2,chrome)
    for side in (-1,1):
        with q.at((0,-side*(v-.022),top-.194),yaw=0 if side==1 else pi):
            for x in (-u*.63,u*.63):
                q.box('Metal',(x,0,0),(.146,.026,.196),j,c('wire'))
                q.box('Metal',(x,-.012,0),(.131,.015,.175),j,chrome)
                q.box('Gilt',(x,-.017,0),(.046,.009,.119),j)
            q.box('Metal',(0,-.006,-.237),(.292,.021,.182),.014,coal)
            q.spline('Metal',[(-.083,-.003,-.196),(-.136,-.011,-.329),(.142,-.011,-.324),
                      (.083,-.003,-.196)],.012,chrome,n=8)
            q.box('Pane',(.267,-.003,-.438),(.167,.013,.108),0,c('cream'))
            q.box('Metal',(.264,-.013,-.422),(.128,.005,.013),0,coal)


# Hand-drawn strokes on the impresario's cloth. БЕЛЫЕ НОЧИ.
def lettering(q):
    # Segments are indexed in local coordinates, from upper left.
    strokes=[[[0,8,0,0,8,0],[0,4,7,4,8,5,8,7,7,8,0,8]],
             [[8,0,0,0,0,8,8,8],[0,4,6,4]],
             [[0,8,2,0,8,0,8,8]],
             [[0,0,0,8,4,8,5,7,5,5,4,4,0,4],[8,0,8,8]],
             None,[],[[0,0,0,8],[0,4,8,4],[8,0,8,8]],
             [[2,0,6,0,8,2,8,6,6,8,2,8,0,6,0,2,2,0]],
             [[0,0,0,3,1,4,8,4],[8,0,8,8]],[[0,0,0,8,8,0,8,8]]]
    strokes[4]=strokes[1]
    for k,letter in enumerate(strokes):
        for path in letter:
            p=[((k-4.5)*.432+(x-4)*.036,-.047,under+.899-.054*z)
               for x,z in zip(path[::2],path[1::2])]
            q.pipe('Pearl',p,.023,c('edge'),n=6)


def poles(q,h):
    for side in (-1,1):
        x=side*xpost
        q.bar('Metal',(x,0,0),(x,0,h+.181),.051,chrome)
        q.bar('Gilt',(x,0,h+.118),(x,0,h+.175),.073)
        q.oval('Lamp',(x,0,h+.229),(.083,)*3,c('cream'))
        q.box('Enamel',(x,0,.113),(.206,.26,.226),.025,sign)
    q.bar('Metal',(-xpost,0,h),(xpost,0,h),.049,chrome)


def banner(q):
    rise=props['drape']
    poles(q,under+rise)
    # Curved back, luminous ink, hand embroidery and a weighted lower hem.
    q.bunting('Canvas',[(x,.067*(1-(x/xpost)**2),under+rise) for x in samples(-xpost,xpost,rim)],
              rise,c('navy'))
    lettering(q)
    for z in (under+.105,under+.331,under+rise-.11):
        q.bar('Gilt',(-xpost,-.018,z),(xpost,-.018,z),.018,c('gold'))
    for k in range(-9,10):
        v=under+.211+.041*sin(k*1.57)
        with q.at((k*.264,-.022,v),roll=-.344):
            q.oval('Gilt',(0,0,0),(.062,.017,.042),1,n=8)
            q.bar('Gilt',(.054,0,0),(.054,0,.146),.009,1,sides=5)
    q.bar('Enamel',(-xpost,0,under+.048),(xpost,0,under+.048),.048,sign)
    for x in samples(-half,half,tube):
        q.oval('Lamp',(x,-.049,under+.053),(.029,)*3,n=6)


def build():
    tripod()
    for k,(tag,s,x) in enumerate(course):
        gate='Gate-'+str(k)
        if tag=='tripod':
            for shape,name in [('Rig',gate),('Camera','Camera-'+str(k))]:
                obj=launch(shape,name,s,x)
                if s>stairs:
                    u=(s-stairs)/(dock-stairs)
                    obj.rotation_euler[0]=atan2(6*drop*u*(1-u),dock-stairs)
        if tag in ('casework','banner'):
            q=Kit()
            (flight_case if tag=='casework' else banner)(q)
            install(q,gate,station(s,x))
