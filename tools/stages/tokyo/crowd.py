"""Pedestrians with enamel umbrellas. Keep one route shoulder open."""
from district import *
body=read('tether')['standIn']
stature=body['stature']
shoulder=body['shoulder']
arm=body['shoulderWidth']/2
palm=body['handWidth']
radius=traps['crowdSpan']/2
hip=stature/2


def coat(m,k,key,parasol=True):
    n=solid['shaftSides']
    c=tint(key)
    skin=tint('cream' if k%2 else 'gold',.75)
    cloth=tint('steel' if k%3 else 'night')
    scalp=tint(['night','steel','rust','night','gold'][k%5],.6)
    collar=tint(['gold','cream','aqua','petal'][k%4],.75)
    rings=[]
    for z,w,d in [(hip-palm,arm,arm*.75),(hip+palm,arm*.77,arm*.65),
                  (shoulder-palm,arm,arm*.7),(shoulder,arm,arm*.5),(shoulder+palm,arm/2,arm/2)]:
        rings.append([(cos(j*tau/n)*w,sin(j*tau/n)*d,z) for j in range(n)])
    m.loft(rings,'Jacket',c,smooth=True)
    m.bar('Jacket',(0,0,shoulder),(0,0,shoulder+2*palm),palm*.7,skin,sides=8)
    m.oval('Jacket',(0,-joint,stature-palm*1.3),(palm,palm*1.15,palm*1.3),skin,8,5)
    m.oval('Jacket',(0,joint,stature-palm),(palm*1.16,palm*1.23,palm*1.12),scalp,8,5)
    m.oval('Jacket',(0,-palm*1.29,stature-palm*1.35),(palm/4,palm/3,palm/3),skin,6,4)
    # Splash hoods, knit caps, collars and a small row of toggles.
    if k%3==0:
        m.oval('Jacket',(0,palm,stature-palm),(palm*1.4,palm,palm*1.42),cloth,8,6)
    if k%3==1:
        m.oval('Jacket',(0,0,stature-joint),(palm*1.2,palm*1.34,palm),c,10,5)
        m.bar('Jacket',(0,0,stature-palm/2),(0,0,stature-joint),palm*1.3,collar,sides=10)
    if k%3==2:
        m.oval('Jacket',(0,palm*1.2,stature-palm/4),(palm*.8,)*3,scalp,8,5)
    m.bar('Jacket',(0,0,shoulder),(0,0,shoulder+palm),palm*1.62,collar,palm*1.25,sides=10)
    for i in range(3):
        m.oval('Metal',(0,-arm*.64,shoulder-(i+1)*palm),(joint*1.35,)*3,collar,6,4)
    for s in (-1,1):
        m.bar('Jacket',(s*arm*.68,-arm*.42,shoulder),(s*arm*.56,-arm*.56,shoulder-arm),
              joint*1.5,cloth,sides=5)
        a=(s*arm*.88,0,shoulder)
        b=(s*arm,-palm,shoulder-arm)
        e=(s*arm*.75,-arm,shoulder) if s>0 and parasol else (s*arm,palm,hip)
        m.pipe('Jacket',[a,b,e],palm*.72,c,6)
        m.oval('Jacket',e,(palm*.55,)*3,skin,6,4)
    # Backpacks break up the line of the coats.
    m.box('Jacket',(0,arm*.8,shoulder-arm),(arm*1.4,arm*.9,arm*1.9),palm/2,cloth)
    if not parasol: return
    m.bar('Metal',(arm*.75,-arm,shoulder-palm),(0,-palm,stature+2*arm),joint,sides=6)
    m.bar('Jacket',(0,-palm,stature+2*arm),(0,-palm,stature+2*arm+palm),joint*2,cloth,sides=6)
    count=n*2
    def panel(i,u):
        a=tau*i/count
        return (radius*u*cos(a),-palm+radius*u*sin(a),
                stature+arm*2-arm*u*u-(i%2)*palm/2*u)
    for i in range(count):
        a,b=panel(i,.5),panel(i+1,.5)
        p,q=panel(i,1),panel(i+1,1)
        mat=tint('cream',.8) if i%6<2 else tint(key,.65 if i%4<2 else 1)
        if i%2==0:
            m.pipe('Jacket',[panel(i,0),a,p],joint/2,cloth,4)
        m.poly([panel(i,0),a,p,q,b],[(0,1,4),(1,2,3,4)],'Jacket',mat,True)
        m.poly([p,q,Vector(q)-Vector((0,0,palm)),Vector(p)-Vector((0,0,palm))],
               [(0,1,2,3)],'Ray',mat)


def leg(m):
    upper=(0,0,0)
    knee=(0,-palm/2,-hip/2)
    ankle=(0,palm/2,-hip+palm)
    m.bar('Jacket',upper,knee,palm,tint('night'),palm*.72,sides=8)
    m.bar('Jacket',knee,ankle,palm*.72,tint('night'),palm*.5,sides=8)
    m.box('Jacket',(0,0,-hip+palm/2),(palm*1.25,palm*2.7,palm),palm/3,tint('steel'))
    m.box('Jacket',(0,0,joint),(palm*1.3,palm*2.76,joint*2),joint/2,tint('white'))
    m.quad('Jacket',(0,-palm*1.36,-hip+palm/3),palm,palm/3,tint('white'))


def build():
    legs=Kit()
    leg(legs)
    legs.make('Shoes')
    for i,(kind,z,x) in enumerate(course):
        if kind!='crowd': continue
        for j,c in enumerate(['ruby','gold','blue','white','jade','petal']):
            m=Kit()
            coat(m,j+3*(i%2),c,j%3!=1)
            offset=x+(1 if x>0 else -1)*j*traps['crowdSpan']
            station=z+(j%2)*gutter
            key=('March-'+str(i)+'-'+str(j)) if j else 'Gate-'+str(i)
            drop(m,key,(offset,station,0))
            for k in range(2):
                place('Shoes','Foot-'+str(i)+'-'+str(2*j+k),(offset,station,hip))
    # People waiting behind each of the two streams. Batch the far
    # silhouettes into a pair of static draws per material and side.
    for s in (-1,1):
        m=Kit()
        for i in range(14):
            yaw=-s*pi/2+(random.random()-.5)*pi/3
            with m.at((s*(front+bay+random.random()),(i-7)*radius*2,0),yaw):
                coat(m,i,random.choice(spark),i%3==0)
                for legSide in (-1,1):
                    with m.at((legSide*arm/2,0,hip),pitch=legSide*gutter): leg(m)
        drop(m,'Queue-'+str(s),(0,(cross+ring)/2,0))
