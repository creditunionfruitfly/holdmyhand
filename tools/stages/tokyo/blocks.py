"""Different street depths, light boxes and setbacks open up to the crossing."""
from shop import *


def arcades():
    # All occurrences of a counter share the same mesh. A profile stays
    # independent of its upper floors so each view can cull the interior.
    import kitchen
    import midway
    import showcase
    keys=[]
    for i,spec in enumerate(fit['units']):
        m=Bay(i)
        if m.id in ('Noodles','Roast'):
            kitchen.furnish(m)
        elif m.id in ('Play','Toys','Fizz'):
            midway.furnish(m)
        else:
            showcase.furnish(m)
        keys.append(m.complete())
        assert keys[-1]=='Unit-'+spec[0]
    for side,row in zip((-1,1),fit['street'],strict=True):
        assert (cross-solid['ground'])==bay*len(row)
        for j,k in enumerate(row):
            base=solid['ground']+j*bay
            x=front if side<0 or base<viaduct-chunk else solid['far']
            loc=(side*x,base+bay/2,0)
            placed=place(keys[k],keys[k]+'-'+str(side)+'-'+str(j),loc,-side*pi/2)
            assert min(x+v.co.y for v in placed.data.vertices)>walk


def screen(m,index,level,x,z,w):
    # Slim black mullions, a single sliding window and blinds caught
    # part-way down. Work from the same daylight opening as the towers.
    if (index+level)%3!=2:
        m.quad('Metal',(x,-gutter*2-joint/2,z),post,step*.59,tint('steel'))
        if level<4:
            z0=z+step/4
            for k in range(1+(index+level)%3):
                m.quad('Cabinet',(x,-gutter*2-joint,z0-k*gutter),
                       w-2*gutter,gutter-joint,tint('glass',.38))
    if (index+level)%2 and level<4:
        # Some offices have interior mullions or a suspended warm light.
        m.quad('Ray',(x,-gutter*2,z+step/4+gutter),w*.65,post,tint('cream',.43))


def stair(m,side,index):
    # Offset door reveal and louvred plant room at roof level.
    roof=step*solid['building'][index%len(solid['building'])]
    c=tint('steel')
    x=side*bay/4
    m.box('Tile',(x,bay/2,roof+step/3),(step/2,step,step*2/3),tint=tint('cream'))
    m.box('Glass',(x,bay/2-step/2,roof+step/3),(step/3,cup*2,step/2))
    for k in range(6):
        m.quad('Metal',(x,bay/2-step/2-cup-joint,roof+step/3+(k-2.5)*gutter),step/4,post,c)
    for i in (-1,1):
        m.bar('Metal',(i*bay/3,0,roof),(i*bay/3,0,roof+ledge),post,c,sides=6)
    m.bar('Metal',(-bay/3,0,roof+ledge),(bay/3,0,roof+ledge),post,c,sides=6)
    # Service pipes turn up behind the blade signs, clear of the
    # storefront lamps. Leave a flashing-free marker on the aerial.
    x=side*(bay/2-gutter)
    m.pipe('Metal',[(x,0,step),(x,-gutter*2,step+cup),(x,-gutter*2,roof+cup),
                    (x,cup,roof+cup)],post,c,6)
    m.oval('Office',(0,bay,roof+step),(gutter,)*3,tint('ruby'),8,4)


def shop(m,s,index):
    # Local -Y faces the street. A store has one five-metre bay.
    colour=spark[index%len(spark)]
    count=solid['building'][index%len(solid['building'])]
    h=count*step
    shade=tint(random.choice(['glass','white','cream','steel','white']))
    size=bay-gutter
    # Leave the full ground floor open down to the threshold.
    m.box('Tile',(0,bay,(h+high)/2),(size,chunk,h-high),tint=shade)
    m.box('Tile',(0,bay+bay/4+gutter,high/2),(size,chunk-depth,high),tint=shade)
    stair(m,s,index)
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
            screen(m,index+j,i,u,top,w)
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
        m.box('Tube',(s*size/2,0,(h+step)/2),(gutter,gutter*3,h-step),tint=tint(colour,.65))
    m.box('Tile',(0,bay,h+gutter),(bay,chunk,gutter*2))
    m.bar('Metal',(0,bay,h),(0,bay,h+step),gutter/2,sides=6)


def tower(m,w,h,c,lit,edge):
    # The strips remain large enough for a distinct silhouette above the rail.
    m.box('Cabinet',(0,bay,h/2),(w,chunk,h),tint=tint(c))
    floor=step
    for i in range(int(h/floor)):
        z=(i+.5)*floor
        m.quad('Glass',(0,-gutter,z),w-gutter*2,step-gutter*3)
        for j in range(5):
            u=(j-2)*w/5
            c=random.choice([lit,'cream','aqua','glass'])
            brightness=random.choice([.025,.06,.125,.33,.6]) if j+i else .02
            m.quad('Office',(u,-gutter*2,z),w/5-gutter*2,step*.61,
                   lambda corner:tint(c,brightness if corner>1 else brightness/3))
            if (i+j)%3==0:
                m.quad('Cabinet',(u,-gutter*3,z),gutter,step*.62,tint('steel'))
            if brightness>.15:
                m.quad('Ray',(u,-gutter*3,z+step*.25),w/5-gutter*4,gutter,tint(c,brightness))
        m.quad('Metal',(0,-gutter*3,z-step*.36),w,gutter*2,tint('steel'))
    if edge:
        m.quad('Tube',(-w/2+gutter,-gutter*3,h/2),gutter,h,tint(lit,.8))
        m.quad('Tube',(0,-gutter*2,h-gutter),w,gutter,tint(lit))
    m.box('Metal',(0,bay,h+bay/4),(w/2,bay,bay/2),tint=tint('steel'))
    if edge:
        m.bar('Metal',(0,bay,h),(0,bay,h+chunk),gutter,tint('steel'),sides=6)
        m.oval('Tube',(0,bay,h+chunk),(gutter*2,)*3,tint('ruby'),6,4)


def lantern(m,index,w):
    # Lift the boards over the station canopy to expose the gate line.
    w=step if w<=bay else bay
    rise=solid['awning']+bay/2
    for s in (-1,1):
        x=s*w/3
        m.bar('Metal',(x,0,0),(x,0,rise+gutter),gutter*2,sides=6)
    z=rise+w/2
    m.box('Metal',(0,0,z),(w+gutter*4,gutter*5,w+gutter*4),gutter,tint('steel'))
    m.ad(index,(0,-gutter*3,z),w)
    m.box('Tube',(0,0,z-w/2-gutter*2),(w,gutter*4,gutter),tint=tint(spark[index%8]))


def blocks():
    arcades()
    for s in (-1,1):
        # Broken roof line on both sides, recess the right under the tracks.
        for k,y in enumerate(range(solid['ground'],cross,int(2*bay))):
            m=Kit()
            offset=front if s<0 or y<viaduct-chunk else solid['far']
            if offset!=front:
                edge=walk+bay
                m.box('Walk',((edge+offset)/2,bay,gutter/2),
                      (offset-edge,chunk,gutter),tint=tint('glass'))
            for j in range(2):
                with m.at((s*offset,j*bay+bay/2,0),-s*pi/2):
                    shop(m,s,k*2+j+(1 if s>0 else 0))
            drop(m,'Block-'+str(s)+'-'+str(k),(0,y,0))
        for k,y in enumerate(range(solid['ground'],solid['reach']-chunk,chunk)):
            m=Kit()
            x=solid['far']+random.choice([bay,chunk,solid['far']])
            if y>=cross and y<end: x+=bay
            angle=-s*pi/2 if y<cross else -s*pi/3
            with m.at((s*x,0,0),angle):
                high=solid['roof']+random.randint(-2,4)*bay
                tower(m,chunk,high,random.choice(['night','steel']),spark[k%8],k%2)
            if y>=cross and y<end:
                with m.at((s*(solid['far']+bay/2),0,0),-s*pi/4):
                    lantern(m,(k+(s+1)*2)%16,bay if k%2==0 else bay+bay/2)
            drop(m,'Skyline-'+str(s)+'-'+str(k),(0,y,0))
    for k in range(-4,5):
        m=Kit()
        high=solid['roof']-bay*abs(k)/2
        with m.at((k*chunk,abs(k)*bay,0)):
            tower(m,chunk-gutter,high,'night',spark[k],True)
            if k%2==0: lantern(m,(k+8)%16,chunk-gutter*4)
        drop(m,'Terminus-'+str(k),(0,solid['terminal'],0))


def concourse():
    # Low counters under the upper signs give the crossing a human scale.
    # Set back the awnings to clear the Rain Bell's turn.
    for s in (-1,1):
        for block in range((end-cross)//chunk):
            m=Kit()
            at=cross+chunk*block+bay
            for k in [-1,1]:
                with m.at((s*(solid['far']+bay),k*bay/2,0),-s*pi/2):
                    colour=spark[(block*2+(k+1)//2+s)%len(spark)]
                    m.box('Tile',(0,bay/2,step/2),(bay-gutter,bay,step),tint=tint('glass'))
                    for j in range(4):
                        x=(j-1.5)*bay/4
                        m.quad('Office',(x,-gutter,step/2),bay/4-gutter,step*.7,
                               lambda v:tint('cream' if block%2 else colour,.3 if v>1 else .075))
                        m.quad('Metal',(x,-gutter*2,step/3),bay/4,gutter,tint('steel'))
                        m.quad('Ray',(x,-gutter*2,step*.8),bay/4-gutter,gutter,tint(colour))
                    m.box('Metal',(0,-bay/5,step),(bay,bay/2,gutter*3),tint=tint('steel'))
                    for i in [-1,1]:
                        m.box('Tube',(0,-bay*.46,step+i*gutter),(bay-gutter,gutter,gutter),tint=tint(colour))
                    m.box('Metal',(bay/2,-bay/4,step/2),(gutter*2,gutter*2,step),tint=tint('steel'))
            drop(m,'Hall-'+str(s)+'-'+str(block),(0,at,0))
    # Twin interlocking halos, in the same brass and aqua as the two
    # last actions. The runner passes beneath the span after the finish.
    m=Kit()
    r=solid['parapet']
    y=step+r
    for side,c in [(-1,'gold'),(1,'aqua')]:
        x=side*front
        m.box('Tile',(x,0,y/2),(r,r,y),gutter,tint('glass'))
        for sign in [-1,1]:
            m.bar('Tube',(x+sign*r/4,-r/2,gutter),(x+sign*r/4,-r/2,y),gutter/2,tint(c))
        m.ad(0 if side<0 else 1,(x,-r/2-joint,step/2),r-gutter)
        point=(side*r*.75,-r/2+side*gutter*2,step)
        m.arch('Metal',point,r+gutter,r-gutter*2,gutter*2,tint=tint('glass'))
        face=(point[0],point[1]-gutter,point[2])
        m.arch('Tube',face,r,r-gutter,gutter,tint=tint(c))
        for i in range(1,4):
            m.quad('Ray',(side*(bay/2+gutter+3*i*gutter),-r/2,step),gutter*2,gutter*2,tint(c))
    m.box('Metal',(0,0,y),(front*2+r,r,gutter*4),tint=tint('steel'))
    for h in [-1,1]:
        m.quad('Ray',(0,-r/2-joint,y+h*gutter),front*2+r,gutter,tint('cream'))
    drop(m,'Links',(0,solid['arrival'],0))
