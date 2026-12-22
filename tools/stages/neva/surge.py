"""Impact tower, advancing comb of white water and suspended droplets."""
from workshop import *

hit=finish['strike']
wave=finish['surge']
centre=Vector((hit['x'],hit['y'],water))
collar=wave['collar']
reach=wave['reach']
high=wave['throw']
crest=finish['action']['crest']
target=station(crest,0,water-drop)-centre
bearing=atan2(target.y,target.x)
radius=target.length
teeth=wave['teeth']
n=teeth*4
white=c('white')
count=wave['plumes']


def turret(layer):
    q=Kit()
    rng=random.Random(seed+layer)
    w=(layer+1)/count
    top=high*(1-.63*w*w)
    root=collar*w
    grit=[rng.uniform(.87,1.12) for _ in range(n)]
    def point(u,i):
        a=i*tau/n
        wall=sin(5*a+3*layer)*.11+sin(17*a+layer)*.074
        fingers=.052*cos(teeth*a+2*layer)+.068*cos(teeth*a*.5)
        spray=grit[i%n]*(.946+wall+fingers)
        lift=top*u*(1+u*(spray-1))
        # The lip bends over into the falling curtain.
        d=root*(1.12-.53*sin(2*u)+1.04*u**3+.106*sin(8*u+14*a))
        d+=root*(wall+fingers)*u*.41
        return Vector((cos(a)*d+u*u,sin(a)*d,lift-j))
    rows=[[point(u,i) for i in range(n)] for u in samples(0,1,tube)]
    def shade(i):
        u=(i//n)/tube
        strength=.37+.52*u+.085*sin(.19*(i%n)+layer)+.07*grit[i%n]
        return (strength*.9,strength,min(1,strength+.149))
    q.loft(rows,'Foam',shade,smooth=True,cap=False)
    for k in range(teeth):
        i=k*4
        end=rows[-1][i]
        a=(end-rows[-3][i]).normalized()
        length=rng.uniform(.08,.146)*top
        lip=rng.uniform(.26,.81)
        q.taper('Foam',[(*rows[-2][i],lip),(*end,lip*.68),
                (*(end+a*length*.69),lip*.36),(*(end+a*length),lip*.17)],white,n=6)
        q.oval('Foam',end,(lip*.82,lip*.79,lip*.67),white,n=8)
        for _ in range(wave['strands']):
            v=Vector((rng.uniform(-1,1),rng.uniform(-1,1),rng.uniform(0,1)))
            centre_drop=end+a*length*rng.uniform(.38,1.72)+lip*v
            size=lip*rng.uniform(.21,.91)*wave['beadScale']
            q.taper('Wake',[(*(centre_drop-a*size*2),size*.15),
                    (*centre_drop,size),(*(centre_drop+a*size),size*.61),
                    (*(centre_drop+a*size*1.32),size*.14)],white,n=6)
    install(q,'Burst-'+str(layer),centre)


def jets(layer):
    q=Kit()
    rng=random.Random(seed+teeth+layer)
    for k in range(wave['droplets']):
        a=rng.uniform(0,tau)
        walk=rng.uniform(.52,1.78)*collar
        z=high*rng.uniform(.31,1.46)*(1-.29*walk/collar)
        base=Vector((walk*cos(a),walk*sin(a),z))
        length=rng.uniform(.12,.76)
        axis=Vector((cos(a),sin(a),z/walk)).normalized()
        width=rng.uniform(.048,.215)*wave['beadScale']
        q.taper('Wake',[(*(base-length*axis),width/7),(*base,width),
                (*(base+axis*length*.64),width*.66),(*(base+axis*length*.89),width*.24)],
                c('white',rng.uniform(.81,1)),n=4)
    install(q,'Jet-'+str(layer),centre)


def tidal():
    q=Kit()
    rng=random.Random(seed+teeth)
    span=wave['spread']
    # Sweep the high edge towards the hinge. The wave dies away on the
    # flanks, leaving only the radial ripples in the river shader.
    def ridge(a):
        return sin(71*a)*.21+sin(179*a)*.11+.65*sin(11*a)
    def point(m,x,z):
        a=m*angle
        d=radius+span*x+ridge(a)
        room=min(1,.53+abs(m)*3)
        h=reach*z*room*(1-m*m)*(.941+.087*sin(a*68)+.071*cos(a*121))
        return Vector((cos(a)*d,sin(a)*d,h-j))
    path=[(-1,0),(-.79,.11),(-.42,.26),(-.23,.59),(-.11,.86),(.036,1),(.17,.78),
          (.36,.31),(.71,.13),(1,0)]
    # Dark trough fades into froth at the crest.
    for k,((x,z),(u,h)) in enumerate(zip(path,path[1:])):
        pts=[point(m,d,v) for m in samples(-1,1,n) for d,v in ((x,z),(u,h))]
        q.poly(pts,[(i,i+1,i+3,i+2) for i in range(0,n*2,2)],'Foam',
               lambda i:c('white',(.284+.773*(h if i%2 else z))*(.94+.06*sin(i*.3))),True)
    for _ in range(wave['droplets']*3):
        u=rng.uniform(-1,1)
        if abs(u)*radius*angle<half+pier['rim']:
            continue
        p=point(u,rng.uniform(-.09,.26),rng.uniform(.87,1.12))
        v=Vector((rng.uniform(.15,.53),0,rng.uniform(.03,.42)))
        extent=rng.uniform(.063,.226)
        q.oval('Foam',p,(extent,extent*1.64,extent),white,n=6)
        size=rng.uniform(.008,.041)
        q.oval('Wake',p+v,(size,size,size*1.6),white,n=6)
    install(q,'Wash-0',centre,bearing)


def beads():
    for side in (-1,1):
        rng=random.Random(seed+side)
        q=Kit()
        for k in range(wave['beads']):
            x=rng.uniform(half*.51,half*1.2)*side
            h=rng.uniform(.19,rail*2.27)
            y=rng.uniform(-wave['spill'],wave['spill'])
            size=rng.uniform(j*.48,j*1.36)
            q.taper('Wake',[(x+size*side,y,h-size*3,size*.19),
                    (x,y,h,size),(x-size*side,y,h+size*1.37,size*.44)],white,n=5)
        install(q,'Spray-'+str(side),station(crest),angle)
    q=Kit()
    rr=lion['ball']
    for i in range(tube*2):
        a=i*pi/tube
        v=Vector((cos(a),sin(a),0))*rr
        h=rr*(2.08+.98*cos(7*a))
        axis=Vector((0,0,h))
        q.taper('Foam',[(*v,rr*.27),(*(v+axis*.76),rr*.215),
                (*(v*1.5+axis),rr*.087)],white,n=5)
        q.oval('Wake',v*1.8+axis*1.31,(j,j,2*j),white,n=6)
    install(q,'Dimple-0',(-half-pier['wing']-rr,lion['at'][1],water))


def build():
    for i in range(count):
        turret(i)
        jets(i)
    tidal()
    beads()
