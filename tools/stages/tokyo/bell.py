"""The Rain Bell. Sculpt in local body lengths facing Blender -Y."""
from district import *

W=fish['wide']/2
H=fish['girth']/2
D=fish['head']/2
reach=fish['length']-fish['head']
N=fish['sides']
unit=fish['girth']/solid['divisions']
centre=(0,fish['mark'],front)


def oval(y,w,h,lift=0):
    return [(w*cos(i*tau/N),y,lift-h*sin(i*tau/N)) for i in range(N)]


def curve(m,mat,points,thickness,colour):
    for k,(p,q) in enumerate(zip(points,points[1:])):
        m.bar(mat,p,q,thickness[k],colour,end=thickness[k+1],sides=8)


def crest(m,side):
    # A pair of amber lantern eyes set in concentric sculpted sockets.
    s=side
    with m.at((s*W*.61,-D*.815,H*.23),s*pi/8):
        # Revolve a single lens. Each annulus shares its exact rim
        # with its neighbour, even under a grazing view.
        def lens(r,d):
            return [(r*cos(t*tau/solid['divisions']),-d,r*sin(t*tau/solid['divisions']))
                    for t in range(solid['divisions'])]
        rim=lens(.65,-.55)
        for mat,c,r,d in [('Jacket','night',.95,-.11),('Scale','white',.96,.15),
                          ('Scale','white',.86,.41),('Pearl','white',.80,.47),
                          ('Jacket','night',.79,.48),('Jacket','night',.67,.57),
                          ('Ray','melon',.63,.59),('Tube','gold',.57,.63),
                          ('Tube','gold',.41,.70),('Ray','cream',.38,.71),
                          ('Jacket','night',.32,.76),('Jacket','night',.08,.81)]:
            inner=lens(r,d)
            m.loft([rim,inner],mat,tint(c),cap=False,smooth=True)
            rim=inner
        m.poly(rim,[tuple(range(len(rim)))],'Jacket',tint('night'))
        m.oval('Tube',(-.11,-.803,.145),(.092,.04,.105),tint('cream'))
        m.oval('Ray',(.20,-.783,-.05),(.036,.03,.036),tint('aqua'))
        m.arch('Ray',(0,-.36,0),.99,.91,.08,0,pi,tint=tint('aqua'))
        # Lift the outer brow into a fan of translucent-looking rays.
        for j in range(3):
            p=(s*(.41+j*.19),.08,.68-j*.11)
            q=(s*(1.17+j*.17),.34,1.06-j*.17)
            m.bar('Scale',p,q,unit*2,end=joint)
            m.bar('Ray',p,q,unit,tint('jade'),end=joint)


def skull():
    m=Kit()
    rings=[oval(D*y,W*w,H*h,H*b) for y,w,h,b in [
        (-.985,.3,.18,-.08),(-.94,.55,.38,-.05),(-.82,.81,.63,.025),
        (-.60,.96,.82,.10),(-.33,1,.91,.10),(0,.98,1,.03),
        (.45,.95,.95,0),(.88,.8,.79,0),(1,.71,.74,0)]]
    m.loft(rings,'Scale',smooth=True)
    # Broad soft jaw with a dark mouth, flared corners and pale lip.
    m.oval('Pearl',(0,-D*.6,-H*.47),(W*.89,D*.39,H*.38),1,N,N//2)
    # Continuous curved contours. The lip rolls upward at the corners.
    for j,(key,mat) in enumerate([('night','Jacket'),('cream','Pearl'),('melon','Ray'),('jade','Scale')]):
        section=[]
        for i in range(N*2+1):
            u=i/N-1
            a=u*pi*.43
            y=-D*(.65+.375*cos(a))
            f=1-u**2
            lift=-H*(.08+.24*f)
            x=W*.86*sin(a)
            if j==0:
                rise=lift
                ry,rz=unit*1.7,unit*(.95+2.8*f)
            elif j==1:
                rise=lift-unit*(1.5+2*f)
                ry,rz=unit*1.6,unit*(.66+f)
            elif j==2:
                rise=lift-unit*(.45+1.3*f)
                y-=unit
                ry,rz=unit*.88,unit*(.32+.64*f)
            else:
                rise=lift+unit*(.7+3*f)
                ry,rz=unit*1.69,unit*1.3
            section.append([(x,y+ry*cos(k*tau/solid['shaftSides']),rise+rz*sin(k*tau/solid['shaftSides']))
                            for k in range(solid['shaftSides'])])
        m.loft(section,mat,tint(key),smooth=True)
    for s in (-1,1):
        crest(m,s)
        for k in range(3):
            # Gill covers tuck underneath one another like roof tiles.
            with m.at((s*W*.84,D*(k*.245-.18),-gutter),-s*pi/7,roll=s*pi/7):
                m.oval('Scale',(0,0,0),(W/5,D*.29,H*.81),1,N//2,N//4)
                p=[(s*W*.191,D*.14*cos(j*pi/16),H*.69*sin(j*pi/16)) for j in range(-8,9)]
                curve(m,'Ray',p,[unit/2]*len(p),tint('aqua'))
        # Small feelers, separate from the long animated barbels.
        pts=[]
        for j in range(N+1):
            u=j/N
            pts.append((s*W*(.63+u*1.12),D*(-.87+u*u*.88),
                        -H*(.28+.48*sin(u*pi)+.21*u)))
        curve(m,'Pearl',pts,[unit*(1.35-i/N) for i in range(N+1)],1)
        m.oval('Tube',pts[-1],(unit*2,)*3,tint('gold'))
        for j in range(6):
            r=unit*(1.5-j/6)
            m.oval('Ray',(s*(.31+j*.177),-D*(.94-.021*j),H*(.21+.08*j)),(r,)*3,tint('jade'))
    # Golden scallops in the crest. Keep the forehead legible between them.
    for i in range(4):
        a=(i-2)*D/5
        with m.at((0,a,H*.96),pitch=-pi/5):
            m.oval('Pearl',(0,0,0),(H*.14,D*.145,H*.31),1,N//2,N//4)
            m.oval('Ray',(0,0,H*.22),(H*.09,D*.08,H*.18),tint('gold'))
    drop(m,'Bell-0',centre)


def backbone():
    length=reach/fish['rings']
    for i in range(fish['rings']):
        t=i/float(fish['rings'])
        r=.78*(1-t)+.12
        m=Kit()
        # Overlap the joint even at the maximum lateral flexion.
        rings=[oval(length*z,W*r*size,H*r*size) for z,size in
               [(-1,.32),(-.6,.8),(-.29,1),(.25,.99),(.72,.85),(.88,.61)]]
        m.loft(rings,'Scale',smooth=True)
        for s in (-1,1):
            m.oval('Ray',(s*W*r,0,0),(unit,.44*length,.18*r*H),tint('aqua'),N//2,N//4)
            for j in range(3):
                a=tau*(j+1)/16
                p=(s*W*r*cos(a),0,-H*r*sin(a))
                m.oval('Pearl',p,(unit,unit*3,unit),1,8,4)
        with m.at((0,0,r*H*.87),pitch=-pi/4):
            m.oval('Ray',(0,0,0),(r*unit,r*length*.5,r*H*.68),tint('jade'))
        drop(m,'Spine-'+str(i),(0,fish['mark']+D+i*length,front))


def fan(m,sign,size,tail=False):
    ribs=fish['rings']
    points=[]
    for i in range(ribs+1):
        u=i/ribs
        w=sin(pi*(u*.75+.18))
        x=sign*(1-u/2)*size*w
        y=(u-.24)*size
        z=size*(u/2+.05*sin(u*tau*2))
        if tail: x,z=z/3,x
        a=Vector((-sign*W/3 if not tail else 0,y/4,0))
        b=Vector((x*.73,y*.55,z/2+size/7))
        c=Vector((x,y,z))
        points.append([a,b,c])
        m.bar('Pearl',a,b,unit*.66,end=unit/2,sides=6)
        m.bar('Ray',b,c,unit/2,tint('gold'),end=joint,sides=6)
        if i:
            p,q,r=points[i-1]
            mat=tint('aqua' if i%4 else 'jade')
            m.poly([a,b,c,r,q,p],[(0,1,4,5),(1,2,3,4)],'Ray',tuple(k/3 for k in mat),True)
            m.bar('Tube',r,c,unit*.54,tint('aqua'),sides=6)


def fins():
    for i in range(fish['fins']):
        s=1 if i%2 else -1
        m=Kit()
        fan(m,s,fish['split']*(1 if i<2 else .67))
        drop(m,'Fin-'+str(i),(s*W,fish['mark']+i//2*D,front))
    for j in range(2):
        m=Kit()
        fan(m,1 if j else -1,fish['split'],True)
        drop(m,'Fluke-'+str(j),(0,fish['mark']+D+reach,front))


def chimes():
    for j in range(fish['bells']):
        m=Kit()
        u=unit*(j+2)
        # Neck, spun shoulder, rolled lip, pendant and long clapper.
        m.bar('Metal',(0,0,H/2),(0,0,-2*u),unit*.7)
        m.oval('Pearl',(0,0,0),(u*.7,u*.7,u*1.5),1)
        m.arch('Ray',(0,0,-u),u*.86,u*.64,unit,0,tau,tint=tint('gold'))
        profile=[(-4,1.28),(-3.5,1),(-2,.74),(-1.75,.5),(-1.5,.1)]
        rings=[[(u*r*cos(i*tau/N),u*r*sin(i*tau/N),z*u) for i in range(N)] for z,r in profile]
        m.loft(rings,'Pearl',smooth=True)
        m.bar('Tube',(0,0,-4.15*u),(0,0,-4*u),u*1.3,tint('gold'))
        m.bar('Ray',(0,0,-5.5*u),(0,0,-4*u),unit/2,tint('melon'))
        m.oval('Tube',(0,0,-5.5*u),(u*.55,)*3,tint('cream'))
        drop(m,'Chime-'+str(j),(0,fish['mark']+j*W,front-H))
    stem=Kit()
    stem.bar('Ray',(0,0,0),(0,0,1),unit,tint('gold'),end=unit)
    stem.oval('Tube',(0,0,0),(unit,unit,unit/2),tint('cream'),8,6)
    stem.make('Barbel')
    for k in range(fish['rings']*2):
        place('Barbel','Barbel-'+str(k),(0,fish['mark'],front))


def build():
    skull()
    backbone()
    fins()
    chimes()
