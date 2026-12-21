"""Saltbush, drying hummocks, pea flowers and a distant line of scrub."""
from country import *
from geology import grade
from gums import radial,up


def tussock(f,rng,p,r,near):
    # Straws arch outwards. Darken the basal fan so a patch still reads
    # strongly in bounced light and when its tips pass below a pixel.
    straw=c(rng.choice(('straw','cream','seed','sage')),rng.uniform(.69,1.24))
    brown=tuple(q*.29 for q in straw)
    n=rim if near else tube
    for i in range(n):
        a=(i+rng.random())*tau/n
        axis=radial(a)
        length=rng.uniform(.19,1.1)
        start=p+axis*r*length*.38-up*j
        stalk=start+up*(1.25-length*.62)*r+axis*length*r
        high=start.lerp(stalk,.52)+up*r*.25
        w=up.cross(axis)*r*rng.uniform(.026,.079)*(1 if near else 3)
        if near:
            # Narrow awns lean outward from a split base. A few bleached
            # guard fibres break up the outline at a grazing angle.
            w*=.66
            shade=tuple(q*(.7+.45*length) for q in straw)
            bend=high.lerp(stalk,.53)+up*r*.06
            f.poly([start-w,start+w,high+w*.74,high-w*.74,bend+w*.39,bend-w*.39,stalk],
                   [(0,1,2,3),(3,2,4,5),(5,4,6)],'Leaf',lambda k:brown if k<2 else shade,True)
            if i%4==0:
                tip=stalk+axis*r*.31+up*r*.12
                f.poly([high,high+w/2,tip],[(0,1,2)],'Leaf',c('cream'))
            if i%tube==0:
                base=p+up*r*1.4+axis*rng.uniform(.12,.45)
                w*=.38
                f.poly([start-w,start+w,base+w,base-w],[(0,1,2,3)],'Leaf',straw)
                f.bar('Petal',base,base+up*r*.29+axis*r/10,j,c('straw'),end=j/3,sides=3)
        else:
            f.poly([start-w,start+w,stalk],[(0,1,2)],'Leaf',
                   lambda k:brown if k<2 else straw)


def bush(f,rng,p,r):
    tone=rng.choice(('sage','sage','olive','verde'))
    for i in range(tube):
        direction=radial(i*tau/tube)
        end=p+(up*rng.uniform(.54,1.42)+direction*rng.uniform(.32,.84))*r
        f.bar('Timber',p,end,j,.73,j/3,3)
        for k in range(tube):
            v=radial(rng.uniform(-pi,pi))
            u=p.lerp(end,rng.uniform(.41,1))
            b=v*rng.uniform(.12,.47)*r+up*rng.uniform(.15,.43)*r
            wing=up.cross(v)*r*.135
            t=c(tone,rng.uniform(.76,1.54))
            f.poly([u,u+wing+b*.56,u+b,u-wing+b*.53],[(0,1,2,3)],'Leaf',t)


def flowers(f,rng,p,tone):
    # Curl back a broad standard over the dark keel and two small wings.
    for i in range(plants['petals']):
        direction=radial(tau*i/plants['petals'])
        h=rng.uniform(rail/6,rail/2)
        node=p+direction*h*.54+up*h
        f.bar('Leaf',p,node,j*.33,c('sap'),sides=3)
        for side in (-1,1):
            radial_arm=up.cross(direction)*side
            foot=p.lerp(node,.35+side*.17)
            tip=foot+radial_arm*h*.36+up*h*.17
            f.bar('Leaf',foot,tip,j*.25,c('verde'),sides=3)
            for k in range(3):
                low=foot.lerp(tip,k/3)
                axis=radial_arm*j*3+direction*(j*5*(-1)**k)+up*j
                wide=up.cross(axis)*.33
                f.poly([low,low+axis*.51-wide,low+axis-up*j,low+axis*.51+wide,
                        low+axis*.52+up*j*.44],[(0,1,4,3),(3,4,2),(1,2,4)],
                       'Leaf',c('sage' if side<0 else 'sap'),True)
        for k in range(3):
            a=tau*k/3+rng.uniform(0,.51)
            with f.at(node,yaw=a):
                r=j*rng.uniform(1.54,2.19)
                points=[]
                for v in line(0,1,5):
                    for u in line(-1,1,4):
                        w=sin(pi*(v*.84+.035))
                        points.append((r*u*w,r*(v-w-u*u*w-.15),r*(4*v-u*u*w*.5)))
                f.poly(points,[(q,q+1,q+6,q+5) for q in range(25) if (q+1)%5],
                       'Petal',lambda q:c(tone,.64+.52*(q//5)/5),True)
                f.oval('Petal',(0,-r*.91,r*1.67),(r*.42,r*.43,r*.87),
                       c('umber' if tone=='pink' else 'amber'),n=5,m=3)
                f.poly([(0,0,0),(-r,-r,0),(0,-r*2,r),(r,-r,0)],
                       [(0,1,2,3)],'Petal',c('red' if tone=='pink' else 'lilac'))


def strip(k):
    f=Kit()
    rng=random.Random(seed^k)
    def foot(x,y):
        return Vector((x,y,grade(x,y)))
    for i in range(plants['tufts']):
        x=rng.uniform(half+rail/4,edge+rail*1.42)
        p=foot(x,rng.uniform(-bay,bay))
        size=min(x-half,rng.uniform(.13,.46)*rail)
        tussock(f,rng,p,size,True)
    for i in range(plants['scrub']):
        x=rng.uniform(edge,apron)
        bush(f,rng,foot(x,rng.uniform(-bay,bay)),rng.uniform(.24,.54)*rail)
    for i,y in enumerate((-bay/2,bay/2)):
        flowers(f,rng,foot(half+rail/2,y+rng.uniform(-1,1)*rail),
                'pink' if (i+k)%2 else 'violet')
    return f.make('Bank-'+str(k))


def clumps():
    f=Kit()
    rng=random.Random(seed)
    for i in range(plants['tufts']):
        p=Vector((rng.uniform(-bay,bay),rng.uniform(-bay,bay),-rail/8))
        tussock(f,rng,p,rng.uniform(.23,.77)*rail,False)
    return f.make('Spinifex')


def build():
    bank=[strip(i) for i in range(plants['groups'])]
    low=clumps()
    rng=random.Random(seed)
    for i,y in enumerate(range(start,end,chunk)):
        for hand in (-1,1):
            a=pi if hand<0 else 0
            k=(i+hand)%len(bank)
            length,width,*_=yard['building']
            at_shed=any(hand==side and abs(station-y-bay)<length/2+bay
                        for _,station,side in yard['sheds'])
            # The loading apron and machinery stand in a swept dirt yard.
            if not at_shed:
                place(bank[k],f'Border-{i}-{hand}',(0,y+bay,0),a)
            for p in range(1 if at_shed else 0,3):
                x=hand*(apron+chunk*p)
                z=grade(x,y+bay)-j-p*rail/8
                place(low,f'Dry-{i}-{hand}-{p}',(x,y+bay,z),a+rng.uniform(-pi,pi))
