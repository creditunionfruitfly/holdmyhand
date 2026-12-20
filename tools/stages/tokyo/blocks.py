"""Different street depths, light boxes and setbacks open up to the crossing."""
from district import *


def shop(m,s,index):
    # Local -Y faces the street. A store has one five-metre bay.
    colour=spark[index%len(spark)]
    count=solid['building'][index%len(solid['building'])]
    h=count*step
    shade=tint(random.choice(['glass','white','cream','steel','white']))
    size=bay-gutter
    m.box('Tile',(0,bay,h/2),(size,chunk,h),tint=shade)
    m.box('Glass',(0,-gutter,step/2),(size-gutter*3,gutter*2,step-gutter*2))
    lanes=4
    for col in range(lanes):
        u=(col+.5-lanes/2)*bay/lanes
        m.quad('Office',(u,-gutter*3,step/2),bay/lanes-gutter,step*2/3,
               tint(random.choice(['cream',colour,'white']),.5))
        m.bar('Metal',(u+bay/8,-gutter*3,gutter),(u+bay/8,-gutter*3,step-gutter),gutter/2,sides=4)
        # Display shelves and reflected bands in the two side panes.
        if col in (0,lanes-1):
            for r in range(3):
                z=(r+1)*step/5
                m.box('Metal',(u,-gutter*4,z),(bay/lanes,gutter*2,gutter/2),tint=tint('steel'))
                for b in range(3):
                    m.quad('Cabinet',(u+(b-1)*bay/16,-gutter*4,z+gutter*2),gutter*2,
                           gutter*(2+b%2),tint(random.choice(spark)))
    z=solid['awning']
    m.box('Cabinet',(0,-walk/4,z),(size,walk/2,gutter*2),tint=tint(colour,.45))
    m.box('Tube',(0,-walk/2,z),(size,gutter/2,gutter),tint=tint(colour))
    m.box('Tube',(0,-walk/4,z-gutter),(size-gutter*3,gutter,gutter/2),tint=tint('cream'))
    for i in range(1,count):
        top=(i+.5)*step
        m.box('Glass',(0,0,top),(size-4*gutter,gutter*2,step*.72))
        for j in range(3):
            w=(size-4*gutter)/3
            u=(j-1)*w
            c=random.choice(['aqua','steel','cream','gold','white'])
            m.quad('Office',(u,-gutter*1.5,top),w-gutter,step*.62,
                   tint(c,random.choice([.02,.08,.24,.45,.68])))
            m.quad('Cabinet',(u,-gutter*2,top+step/6),w,gutter,tint('steel'))
        m.box('Metal',(0,-gutter,top-step*.4),(size,gutter*4,gutter),tint=tint('steel'))
    # Graphic light boxes face both the shop window and a runner arriving
    # down the street. Offset the second side one bay.
    with m.at((-s*bay/3,-walk/4,step*2),s*pi/2):
        w=bay/3
        m.box('Metal',(0,0,0),(w+gutter,gutter*3,3*w+gutter),gutter,tint('steel'))
        for k in range(3):
            m.ad((index+4*k)%16,(0,-gutter*2,(k-1)*w),w)
        m.box('Tube',(s*(w+gutter)/2,0,0),(gutter/2,gutter*2,3*w),tint=tint(colour))
    if index%3!=0:
        m.box('Metal',(0,-gutter*3,step*1.8),(size,gutter*2,size))
        m.ad(index%8,(0,-gutter*5,step*1.8),size)
    if index%2==0:
        m.box('Tube',(s*size/2,0,h/2),(gutter,gutter*3,h),tint=tint(colour,.65))
    m.box('Tile',(0,bay,h+gutter),(bay,chunk,gutter*2))
    m.bar('Metal',(0,bay,h),(0,bay,h+step),gutter/2,sides=6)


def tower(m,w,h,c,lit,edge):
    # The strips remain large enough for a distinct silhouette above the rail.
    m.box('Cabinet',(0,bay,h/2),(w,chunk,h),tint=tint(c))
    floor=step*2
    for i in range(int(h/floor)):
        z=(i+.5)*floor
        m.quad('Glass',(0,-gutter,z),w-gutter*2,step)
        for j in range(5):
            u=(j-2)*w/5
            m.quad('Office',(u,-gutter*2,z),w/5-gutter,step-gutter*2,
                   tint(random.choice([lit,'cream','aqua']),random.choice([.08,.32,.75])))
    if edge:
        m.quad('Tube',(-w/2+gutter,-gutter*2,h/2),gutter*2,h,tint(lit))
        m.quad('Tube',(0,-gutter*2,h-gutter),w,gutter,tint(lit))
    m.box('Metal',(0,bay,h+bay/4),(w/2,bay,bay/2),tint=tint('steel'))


def lantern(m,index,w):
    # Freestanding angled billboard and the two truss uprights.
    for s in (-1,1):
        x=s*w/3
        m.bar('Metal',(x,0,0),(x,0,w),gutter*2,sides=6)
    z=solid['awning']+w/2
    m.box('Metal',(0,0,z),(w+gutter*4,gutter*5,w+gutter*4),gutter,tint('steel'))
    m.ad(index,(0,-gutter*3,z),w)
    m.box('Tube',(0,0,z-w/2-gutter*2),(w,gutter*4,gutter),tint=tint(spark[index%8]))


def blocks():
    for s in (-1,1):
        # Broken roof line on both sides, recess the right under the tracks.
        for k,y in enumerate(range(solid['ground'],cross,int(2*bay))):
            m=Kit()
            offset=front if s<0 or y<viaduct-chunk else solid['far']
            for j in range(2):
                with m.at((s*offset,j*bay+bay/2,0),-s*pi/2):
                    shop(m,s,k*2+j+(1 if s>0 else 0))
            drop(m,'Block-'+str(s)+'-'+str(k),(0,y,0))
        for k,y in enumerate(range(solid['ground'],solid['reach']-chunk,chunk)):
            m=Kit()
            x=solid['far']+random.choice([bay,chunk,solid['far']])
            if y>=cross and y<end: x-=bay
            angle=-s*pi/2 if y<cross else -s*pi/3
            with m.at((s*x,0,0),angle):
                high=solid['roof']+random.randint(-2,4)*bay
                tower(m,chunk,high,random.choice(['night','steel']),spark[k%8],k%2)
            if y>=cross and y<end:
                with m.at((s*(solid['far']-bay/2),0,0),-s*pi/4):
                    lantern(m,(k+(s+1)*2)%16,bay if k%2==0 else chunk)
            drop(m,'Skyline-'+str(s)+'-'+str(k),(0,y,0))
    for k in range(-4,5):
        m=Kit()
        high=solid['roof']-bay*abs(k)/2
        with m.at((k*chunk,abs(k)*bay,0)):
            tower(m,chunk-gutter,high,'night',spark[k],True)
            if k%2==0: lantern(m,(k+8)%16,chunk-gutter*4)
        drop(m,'Terminus-'+str(k),(0,end+chunk,0))
