"""A single sloping gangway between the flanking steps, then articulated floats."""
from workshop import *
import stone

slot=pier['rim']
lip=pier['slab']
block=pier['cap']
outside=half+pier['wing']
face=pier['seaWall']
raft=pier['raft']
front=half+slot


def wall(a,b,x):
    # High water wall. Offset courses meet edge to edge with bevelled arrises.
    n=round((b-a)/(chunk/4))
    q=Kit()
    base=(a+b)/2
    gap=3*j if x==face else 0
    q.box('Rose',(x+(block+gap)/2,0,(water-lip)/2),(block-gap,b-a,-water+lip),j,c('ash'))
    if x==face:
        stone.dressed(q,x,b-a)
    for i,(u,v) in enumerate(zip(samples(a,b,n),samples(a,b,n)[1:])):
        f=(u+v)/2-base
        q.box('Rose',(x+block/2,f,(rail-lip)/2),(block,v-u,rail-lip),j,
              c('white',random.uniform(.8,1)))
        q.box('Rose',(x+block/2,f,rail-lip/2),(block+lip/2,v-u,lip),2*j,c('white'))
        q.box('Rose',(x+block+j,f,lip/4),(lip/2,v-u,lip/2),j,c('putty'))
    install(q,'Parapet-'+str(a),(0,base,0))


def promenade():
    # At every boundary one vertex pair on the ramp meets exactly one
    # vertex pair on the next panel. There is no buried road or decal.
    breaks=[*range(start,stairs,chunk),stairs]
    for i,(a,b) in enumerate(zip(breaks,breaks[1:])):
        centre=(a+b)/2
        q=Kit()
        left=edge-block-lip/4
        q.poly([(-left,a-centre,0),(outside,a-centre,0),(outside,b-centre,0),(-left,b-centre,0)],
               [(0,1,2,3)],'Flags')
        install(q,'Promenade-'+str(i),(0,centre,0))
        wall(a,b,-edge)
    # The sloping footway drops by sixteen low risers. Model each flight
    # outside the playable width. Hide the sides below the river plane.
    count=pier['risers']
    landings=samples(stairs,dock,count)
    centre=(stairs+dock)/2
    q=Kit()
    t=Kit()
    def step(x,at):
        return Vector((x,at-centre,floor_at(at)))
    for k,(a,b) in enumerate(zip(landings,landings[1:])):
        lo=drop*(k+1)/count
        hi=drop*k/count
        row=samples(a,b,4)
        q.poly([step(x,s) for s in row for x in (-half,half)],
               [(i,i+1,i+3,i+2) for i in range(0,len(row)*2-2,2)],'Flags')
        for hand in (-1,1):
            with t.at((hand*(outside+half)/2,(a+b)/2-centre,lo)):
                t.box('Rose',(0,0,(water-lo)/2),(outside-half,b-a,lo-water),j,c('porcelain'))
                t.box('Rose',(0,(a-b)/2+j,(hi-lo)/2),(outside-half,j*2,hi-lo),j,c('putty'))
            # Close the vertical seam wherever tread and ramp differ.
            x=hand*half
            t.poly([(x,a-centre,water),(x,b-centre,water),step(x,b),step(x,a)],
                   [(0,1,2,3) if hand==1 else (3,2,1,0)],'Rose',c('ash'))
    install(q,'Descent-0',(0,centre,0))
    install(t,'Stairs-0',(0,centre,0))
    # The city quay beyond the landing stays clear of the floating walk.
    length=2*chunk
    finish=min(end,dock+length)
    wall(dock,finish,face)
    for y in range(finish,end,length):
        if end-y<length:
            wall(y,end,face)
        else:
            place('Parapet-'+str(dock),'Parapet-'+str(y),(0,y+length/2,0))
    r=Kit()
    for a,b in zip([stairs,dock],[dock,end]):
        x=outside if a==stairs else face+block+lip/4
        r.box('Rose',(x+rail/2,(a+b)/2-dock,water/2),(rail,b-a,-water),j,c('stone'))
    install(r,'Abutment-0',(0,dock,0))


def ferry():
    q=Kit()
    # A repeated cast bitt with a damaged enamel stripe, shoe bolts,
    # an open eye and a slim cylinder of amber glass.
    q.lathe('Metal',(0,0,0),[(0,7*j),(j,8*j),(3*j,8*j),(4*j,5*j),
                            (8*j,4*j),(.78,3*j),(.88,3*j),(.91,4*j),(.93,4*j)],c('rail'))
    q.lathe('Gilt',(0,0,0),[(.77,3.4*j),(.8,3.4*j)],n=tube)
    q.lathe('Lamp',(0,0,0),[(.93,3*j),(.985,3*j),(.99,2*j)],c('cream'))
    q.oval('Metal',(0,0,rail),(4*j,4*j,2*j),c('rail'))
    q.arch('Metal',(0,0,.84),6*j,4*j,3*j,steps=tube,tint=c('rail'))
    for a in (0,pi/2,pi,3*pi/2):
        x,y=6*j*cos(a),6*j*sin(a)
        q.bar('Metal',(x,y,3*j),(x,y,4*j),j,c('steel'),sides=tube//2,smooth=False)
    return q.make('Taffrail')


def pontoon():
    pole=ferry()
    finger=pier['clearance']
    for k,s in enumerate(range(dock,straight,pier['bow'])):
        q=Kit()
        p=station(s)
        steps=samples(s,s+pier['bow'],pier['bow']*2)
        for left,right,name,tint,z in [
            (-front,-half,'Enamel',c('rail'),0),(-half,half,'Oak',1,0),
            (half,front,'Enamel',c('rail'),0)]:
            q.poly([station(at,x,z)-p for at in steps for x in (left,right)],
                   [(i,i+1,i+3,i+2) for i in range(0,len(steps)*2-2,2)],name,tint)
        for side in (-1,1):
            for a,b in zip(steps,steps[1:]):
                u=side*front
                q.poly([station(at,u,h)-p for at,h in ((a,0),(a,-rail),(b,-rail),(b,0))],
                       [(0,1,2,3) if side==1 else (3,2,1,0)],'Enamel',c('navy'))
                x=side*(half+slot/4)
                q.beam('Gilt',station(a,x,j)-p,station(b,x,j)-p,j*3,j)
        install(q,'Curve-'+str(s),p)
    # Model in local coordinates, then instance along the final tangent.
    # All top sheets meet at their hinge. Rivets stay above the surface.
    for variant in range(2):
        q=Kit()
        q.box('Oak',(0,0,-lip/2),(2*half,raft,lip),0,c('white',1-variant/12))
        for hand in (-1,1):
            q.box('Enamel',(hand*(half+slot/2),0,-rail/2),(slot,raft,rail),j,c('rail'))
            q.box('Gilt',(hand*(half+slot/4),0,j/2),(3*j,raft-j,j),j/4)
            for y in samples(-raft/2+lip,raft/2-lip,4):
                x=hand*(front-slot/4)
                q.bar('Metal',(x,y,0),(x,y,finger),j*2,c('steel'),sides=tube//2)
            q.box('Metal',(hand*(front-j),0,-lip),(4*j,raft-j,lip),j,c('wire'))
            q.box('Enamel',(hand*(half+slot/2),0,finger/2),(slot/2,block,finger),j,c('steel'))
        q.box('Metal',(0,-raft/2+finger,j/2),(2*half,2*finger,j),j/4,c('steel'))
        q.make('Cassette-'+str(variant))
    for i,m in enumerate(range(straight,pier['runout'],raft)):
        launch('Cassette-'+str(i%2),'Deck-'+str(m),m+raft/2)
    for hand in (-1,1):
        u=hand*(half+slot/2)
        for i,s in enumerate(range(dock,pier['runout'],pier['posts'])):
            at=station(s,u)
            q=Kit()
            last=min(s+pier['posts'],pier['runout'])
            d=station(last,u)-at
            for level in (.84,.54):
                q.spline('Canvas',[(0,0,level),d/3+Vector((0,0,level-lip)),
                                     2*d/3+Vector((0,0,level-lip)),d+Vector((0,0,level))],
                         finger,c('sand'),n=tube//2)
            launch(pole,'Rail-'+str(s)+'-'+str(hand),s,u)
            install(q,'Catenary-'+str(s)+'-'+str(hand),at)


def build():
    promenade()
    pontoon()
    q=Kit()
    # Reach both dry shores and continue behind the bridge.
    width=bridge['length']
    q.poly([(x,y,0) for x,y in [(-5*width,-width),(face,-width),
                                 (face,width*4),(-5*width,width*4)]],
           [(0,1,2,3)],'River')
    install(q,'Water-0',(0,dock,water))
