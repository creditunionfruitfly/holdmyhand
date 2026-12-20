"""Sedimentary towers and the perforated sill at the far end of the road."""
from atelier import *
from dunes import ground, edge, front
cfg=finish['stone']
rand=random.uniform


def outcrop(sides,layers,scale):
    # Keep the main vertical fractures aligned over the whole stack.
    m=Form()
    line = [(i+rand(0,cfg['variation']))*tau/sides for i in range(sides)]
    relief = [rand(-cfg['rim'],cfg['rim']) for _ in line]
    skew = rand(-cfg['variation'],cfg['variation'])
    rake = rand(-cfg['rim'],cfg['rim'])
    beds=cfg['beds']
    def ring(x,w):
        return [(scale*(cos(t)*(1+a)+skew*x)*w,scale*sin(t)*w,
                 scale*(x*(1+rake*cos(t)+a/2)-1/layers)) for t,a in zip(line,relief)]
    for i in range(layers):
        z,r=beds[i]
        y,s=beds[i+1]
        tint=cfg['tints'][i]
        m.loft([ring(z,r),ring(y,s)],'Ridge',tint,cap=False)
    m.poly(ring(y,s),[range(sides)],'Ridge',cfg['tints'][-1])
    return m


def vault():
    station,outer,inner,base,depth=cfg['arch']
    n=solid['divisions']
    strata=cfg['strata']
    keys=[rand(-cfg['rim'],cfg['rim']) for _ in range(n+1)]
    m=Form()
    def rim(i,u,v):
        t=pi*i/n
        ripple=keys[i]*inner/4
        r=inner+(outer-inner)*u
        r+=ripple+cos(t*strata+u)+sin(t*2)*u+u+cos(strata*2*t)/4
        slide=depth*(v+keys[i])+cos(t*strata)
        return r*cos(t),slide,base+r*sin(t)*(1+kerb*sin(t))
    def face(a,b,c,d):
        prev=[rim(i,a,b) for i in range(n+1)]
        nxt=[rim(i,c,d) for i in range(n+1)]
        v=prev+nxt
        for i in range(n):
            mat='Ridge'
            tint=cfg['tints'][int(a*strata)]+keys[i]/4
            m.poly([v[i],v[i+1],v[i+n+2],v[i+n+1]],[(0,1,2,3)],mat,tint)
    for j in range(strata):
        u,w=j/strata,(j+1)/strata
        face(w,-1,u,-1)
        face(u,1,w,1)
    face(0,-1,0,1)
    face(1,1,1,-1)
    place(m.make('Eye of the Wind'),'Eye',(0,station,0))
    # Buried haunches take the arc down to the ground at either end.
    for s in (-1,1):
        x=s*(outer+inner)/2
        key='Shelf-'+str(s)
        f=outcrop(solid['shaftSides'],len(cfg['beds'])-1,bay)
        place(f.make(key),key,(x,station,solid['bottom']),
              scale=((depth+bay/4)/bay,depth*2/bay,(base-solid['bottom']+depth)/bay))


def talus():
    # Share small rock forms, but profile and place each cluster against
    # the same reconstructed relief as the shore. The running bed is clear.
    for y in range(front,finish['sections'][-1],chunk):
        m=Form()
        def cobble(x,y0,w,n,mat):
            z=ground(x,y+y0)
            angle=rand(0,tau)
            axis=rand(.5,1)
            rise=rand(.5,1)
            lean=rand(-cfg['variation'],cfg['variation'])
            radii=[rand(1-cfg['variation'],1) for i in range(n)]
            def layer(level,d):
                ring=[]
                for i,r in enumerate(radii):
                    t=angle+tau*i/n
                    q=r*d
                    u=q*cos(t)
                    v=q*sin(t)*axis
                    k=level*rise+rand(-cfg['rim'],cfg['rim'])+lean*v
                    ring.append((x+w*(u+lean*level),y0+w*v,z+w*k))
                return ring
            ledges=[layer(-1,.75),layer(0,1),layer(.5,rand(.5,1)),layer(1,rand(cfg['rim'],.5))]
            shade=random.choice(cfg['tints'])
            def tint(i):
                t=i//n
                c=shade*(.5+t/4)
                return c,c,c
            m.loft(ledges,mat,tint,cap=False)
            m.poly(ledges[-1],[range(n)],mat,shade)
        for _ in range(cfg['debris']):
            sign=random.choice([-1,1])
            w=kerb+bay/4*random.random()**2
            x=sign*(edge+2*w+bay*random.random()**2)
            q=rand(0,chunk)
            n=solid['shaftSides']
            mat='Stone' if random.getrandbits(1) else 'Ridge'
            cobble(x,q,w,n,mat)
            for i in range(cfg['strata']):
                angle=rand(0,tau)
                r=w*rand(cfg['rim']/2,cfg['variation'])
                along=min(chunk,max(0,q+sin(angle)*w))
                cobble(x+cos(angle)*w,along,r,n//2,mat)
        name='Debris-'+str(y)
        place(m.make(name),name,(0,y,0))


def build():
    copies=[]
    for i in range(cfg['strata']):
        copies.append(outcrop(solid['shaftSides'],len(cfg['beds'])-1,bay).make('Scarp-'+str(i)))
    for i,(x,y,w,d,h) in enumerate(cfg['pillars']+cfg['broken']):
        z=ground(x,y)-min(h,d,w)/2
        place(copies[i%len(copies)],'Bluff-'+str(i),(x,y,z),rand(-cfg['rim'],cfg['rim']),
              (w/bay,d/bay,(h+min(h,d,w)/2)/bay))
    vault()
    talus()
