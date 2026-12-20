"""Wet street, diagonal crossings and illuminated street furniture."""
from district import *


def boulevard():
    # Marking faces sit just above their joint. No coplanar road pieces.
    b=Kit()
    base=solid['ground']
    count=(solid['reach']-base)//chunk
    for k in range(count):
        m=Kit()
        y=base+chunk*k
        far=solid['far']*2
        m.box('Rain',(0,0,-gutter/2),(2*far,chunk,gutter))
        if y<cross or y>=ring:
            for s in (-1,1):
                edge=walk if y<cross else walk*2
                m.box('Paint',(s*(edge-gutter*3),0,joint/2),(gutter,chunk,joint))
                for sign in (-1,1):
                    m.box('Paint',(s*(edge-gutter*6),sign*bay/2,joint/2),(gutter,bay/2,joint))
                m.box('Tile',(s*(edge+bay/2),0,gutter/2),(bay,chunk,gutter),tint=tint('glass'))
                m.box('Tile',(s*(edge+gutter),0,gutter/2),(gutter*2,chunk,gutter+joint))
                m.box('Tile',(s*(edge+bay/4),0,gutter),(gutter*3,chunk,joint),tint=tint('gold'))
                for f in range(-1,2):
                    x=s*(edge-gutter*1.5)
                    m.box('Metal',(x,f*step,joint/2),(gutter*2,gutter*5,joint),tint=tint('night'))
                    for j in range(-3,4):
                        m.box('Metal',(x,f*step+j*gutter/2,joint),
                              (gutter*2,joint*2,joint),tint=tint('glass'))
                    m.box('Cabinet',(s*(edge-gutter*4),f*step,gutter/4),(gutter,gutter*2,gutter/2),
                          joint,tint('steel'))
                    m.quad('Ray',(s*(edge-gutter*4),f*step-gutter-joint,gutter/4),
                           gutter,gutter/4,tint('gold' if s<0 else 'aqua'))
        drop(m,'Street-'+str(k),(0,y+chunk/2,0))
    paint,empty=solid['zebra']
    centre=(cross+ring)/2
    for s in (-1,1):
        with b.at((0,0,0),s*pi/4):
            for i in range(-int(solid['far']/(paint+empty)),int(solid['far']/(paint+empty))+1):
                # Both zebra arms share a clear central diamond.
                if s==1 and abs(i*(paint+empty))<(bay+paint)/2: continue
                b.box('Paint',(0,i*(paint+empty),joint/2),(bay,paint,joint))
        for i in range(-int(walk/(paint+empty)),int(walk/(paint+empty))+1):
            b.box('Paint',(i*(paint+empty),s*(chunk-gutter*2),joint/2),(paint,bay/2,joint))
    drop(b,'Scramble',(0,centre,0))


def lights():
    for k,y in enumerate(range(solid['ground'],end+chunk,chunk)):
        m=Kit()
        for s in (-1,1):
            if cross<=y<ring: continue
            x=s*((walk if y<cross else walk*2)+gutter*2)
            z=solid['post']
            arm=solid['handrail']
            # Squared mast with a curved elbow and two-colour glass.
            m.bar('Metal',(x,0,0),(x,0,z),gutter,tint('steel'),gutter*.625,sides=8)
            m.bar('Metal',(x,0,gutter),(x,0,arm),gutter*1.5,tint('steel'),sides=8)
            m.bar('Tube',(x,0,arm),(x,0,arm+gutter),gutter*1.5,tint('cream'),sides=8)
            m.pipe('Metal',[(x,0,z),(x-s*arm/2,0,z+arm/2),(x-s*arm,0,z+arm/2)],gutter/2,tint('steel'),6)
            m.box('Metal',(x-s*arm,0,z+arm/2),(arm,arm/3,gutter*2))
            m.box('Tube',(x-s*arm,0,z+arm/2-gutter),(arm,arm/3,gutter/2),tint=tint('cream'))
            for j in range(1,4):
                v=j*chunk/4
                m.bar('Metal',(x,v,0),(x,v,arm),gutter/2,tint('steel'),sides=6)
                if j==3: break
                m.bar('Metal',(x,v,arm),(x,v+chunk/4,arm),gutter/2,sides=6)
                m.bar('Metal',(x,v,arm/2),(x,v+chunk/4,arm/2),gutter/3,sides=6)
        if m.verts: drop(m,'Lights-'+str(k),(0,y,0))
    for k,y in enumerate([cross,ring]):
        m=Kit()
        for s in (-1,1):
            x=s*front
            z=solid['post']
            m.bar('Metal',(x,0,0),(x,0,z+gutter),gutter,tint('steel'))
            m.bar('Metal',(x,0,z),(x/2,0,z),gutter,tint('steel'))
            m.box('Metal',(x/2,0,z),(step/2,4*gutter,7*gutter),gutter,tint('night'))
            for i,key in enumerate(['jade','gold','ruby']):
                with m.at((x/2+(i-1)*5*gutter,-gutter*2,z),pitch=pi/2):
                    m.bar('Tube' if i==0 else 'Cabinet',(0,0,0),(0,0,gutter),gutter*2,tint(key))

        drop(m,'Beacon-'+str(k),(0,y,0))
