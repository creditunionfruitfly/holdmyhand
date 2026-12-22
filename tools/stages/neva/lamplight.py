"""Admiralty garden. Etched glass, curled ironwork and June foliage."""
from workshop import *

quay=finish['quay']
front,back=quay['garden']
p=quay['picket']
crown=quay['crown']
h=quay['stem']
a=quay['globe']
lamp=quay['lamp']
iron=c('wire')
filigree=c('rail')
street=half+pier['wing']


def lantern():
    q=Kit()
    # Faceted cast-iron shoe, fluted pedestal, beaded transition into
    # a curved crook and a spun brass trimmer below the panes.
    q.lathe('Metal',(0,0,0),[(0,.217),(.11,.217),(.14,.178),(.21,.133),
            (.89,.113),(.907,.121),(.97,.127),(1.14,.069),
            (lamp-a,.041),(lamp-a*.75,.054),(lamp-a*.52,.034)],iron,n=tube)
    for height,r in [(.12,.224),(.938,.138),(1.11,.094),(lamp-a,.058)]:
        q.lathe('Gilt',(0,0,height),[(0,r),(j,r*1.03),(2*j,r)])
    q.oval('Gilt',(0,0,lamp-a*.48),(.062,.062,.112))
    # Lantern glass floats inside a shallow flared cage.
    d=-4*a
    q.arch('Metal',(d/2,0,lamp-a*1.74),-d/2,-d/2-.058,.061,0,pi,tube,filigree)
    q.arch('Gilt',(d/2,0,lamp-a*1.74),.24,.21,.048,pi*.11,pi*1.41,tube)
    q.bar('Metal',(d,0,lamp-2*a),(d,0,lamp-1.65*a),.034,iron)
    q.oval('Gilt',(d,0,lamp-1.54*a),(.043,.043,.082))
    eighth=tube//2
    with q.at((d,0,lamp-5.4*a)):
        q.lathe('Lamp',(0,0,0),[(0,a*.67),(2*a,a*1.04)],c('cream'),n=eighth)
        for i in range(eighth):
            x,y=a*cos(i*tau/eighth),a*sin(i*tau/eighth)
            q.bar('Metal',(x*.68,y*.68,0),(x*1.04,y*1.04,2*a),j,iron,sides=4)
        q.lathe('Metal',(0,0,0),[(2*a,a*1.24),(2.19*a,a*1.27),(2.56*a,a*.65),
                (3*a,a*.24),(3.32*a,a*.19)],filigree,n=eighth)
        q.lathe('Metal',(0,0,0),[(-.23,a*.08),(-.14,a*.51),(-.04,a*.83),(0,a*.76)],iron,n=eighth)
        q.oval('Gilt',(0,0,-.202),(.055,.055,.061),n=8)
    q.make('Carriage')
    for side,list_ in enumerate(['lights','second']):
        for s in quay[list_]:
            x,z=-edge+pier['cap']/2,rail
            if side:
                x=(street if s<stairs else pier['seaWall']+rail)-pier['cap']
                z=0
            place('Carriage','Lamp-'+str(s),(x,s,z),0 if side else pi)


def fence():
    q=Kit()
    post=quay['post']
    q.box('Rose',(0,p/2,.17),(.37,p,.34),2*j,c('white'))
    q.box('Metal',(0,0,post/2),(.108,.108,post),j,iron)
    q.oval('Gilt',(0,0,post+.059),(.086,.086,.096),n=8)
    for z in (.37,post-.208,post-.055):
        q.box('Metal',(0,p/2,z),(.076,p,.051),0,iron)
    for i in range(1,10):
        y=p*i/10
        q.box('Metal',(0,y,post*.63),(.037,.037,post*.77),0,filigree)
        q.bar('Gilt',(0,y,post),(0,y,post+.11),.046,1,.007,4,False)
    q.make('Park')
    for s in range(start,end,p):
        if s<stairs or s>=dock:
            place('Park','Fence-'+str(s),(front,s,0))
    # Each planar slab ends flush with the previous cap. The first city
    # light after the landing sits on the outer coping.
    q=Kit()
    for x,a,b in [(street,start,stairs),(street+rail,stairs,dock),
                  (pier['seaWall']+pier['cap']+pier['slab']/4+rail,dock,end)]:
        for lo,hi,key,t in [(x,front,'Flags',c('stone')),(front,back,'Lime',c('green')),
                            (back,back*3,'Stone',c('ash'))]:
            if a==stairs:
                key,t='Flags',c('putty')
            q.poly([(lo,a-dock,0),(hi,a-dock,0),(hi,b-dock,0),(lo,b-dock,0)],
                   [(0,1,2,3)],key,t)
        if a!=stairs:
            q.box('Lime',(front+p/2,(a+b)/2-dock,.34),(p-.37,b-a,.68),.12,c('leaf'))
    length=bridge['length']
    q.box('Rose',((pier['seaWall']+back*3)/2,end-dock+length/2,water/2),
          (back*3-pier['seaWall'],length,-water),0,c('stone'))
    install(q,'Avenue-0',(0,dock,0))


def linden(seed):
    q=Kit()
    rng=random.Random(seed)
    part=rng.uniform
    wind=part(-.37,.37)
    q.taper('Oak',[(0,0,0,.418),(0,0,.54,.32),(.09,.01,1.84,.26),
                    (.22,.12,3.16,.234),(wind,.12,h,.083),(wind,.29,h+.86,.043)],c('ash'))
    for i in range(quay['twigs']):
        t=i*tau/quay['twigs']
        reach=part(.43,.79)*crown
        x,y=cos(t)*reach,sin(t)*reach
        z=h+part(-1.46,1.7)
        q.taper('Oak',[(.15,.09,3+i/5,.176),(x*.47,y*.47,z-1,.117),
                (x,y,z,.061),(x+.51,y+.24,z+.53,.024)],c('ash'),n=tube//2)
        # Bulky interior and individual folded leaves along the sky edge.
        q.oval('Lime',(x*.87,y*.87,z),(2.17,2.07,2.15),c('white',part(.51,.83)),n=10)
        for _ in range(quay['leaves']):
            t=part(0,tau)
            f=part(-1.3,1.53)
            pos=(x+cos(t)*cos(f)*2,y+sin(t)*cos(f)*2,z+sin(f)*2.3)
            with q.at(pos,yaw=t,roll=part(-1.16,1.04)):
                for k in range(3):
                    with q.at((0,0,0),yaw=k*tau/3,pitch=part(-.53,.53)):
                        u=part(.304,.66)
                        shade=c('white',part(.72,1.24))
                        q.poly([(0,0,0),(u/2,-u*.36,.07),(u,0,-.15),
                                (u*.59,u*.33,.042),(u*.36,0,.14)],
                               [(0,1,4),(4,1,2),(4,2,3),(4,3,0)],'Lime',shade,True)
    q.oval('Lime',(0,0,h+.69),(2.51,2.54,2.71),c('white',.66))
    return q.make('Linden-'+str(seed))


def build():
    lantern()
    fence()
    variants=[linden(seed+i) for i in range(3)]
    for k,(x,y,r) in enumerate(quay['trees']):
        place(variants[k%len(variants)],'Tree-'+str(k),(x,y,0),k,scale=(r,)*3)
