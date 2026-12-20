"""Different street depths, light boxes and setbacks open up to the crossing."""
from district import *


def lantern_box(m,y,z,key):
    # Ribbed paper shade, spindle, warm inner lining and end caps.
    r=step/16
    n=solid['shaftSides']
    loops=[[(cos(i*tau/n)*r*u,y+sin(i*tau/n)*r*u,z+r*level) for i in range(n)]
           for u,level in [(.5,-1.4),(.95,-1), (1,.2),(.9,1),(.6,1.5)]]
    m.loft(loops,'Ray',tint(key),smooth=True)
    for u in [-1,1]:
        m.bar('Metal',(0,y,z+u*r*1.36),(0,y,z+u*r*1.6),r*.7,tint('night'),sides=8)
    for level in [-.65,0,.65]:
        m.bar('Jacket',(0,y,z+r*level),(0,y,z+r*level+2*joint),r+joint,tint('rust'),sides=n)
    m.bar('Metal',(0,y,z+1.6*r),(0,y,solid['awning']),joint*2,tint('night'),sides=4)
    m.quad('Office',(0,y-r-joint,z),r/2,r*1.6,tint('cream'))


def frontage(m,c,k):
    bay_w=solid['parapet']
    h=step*2/3
    for col in range(4):
        u=(col-1.5)*bay_w
        panel=bay_w-gutter
        area=solid['market'][(col+k)%4]
        glow='cream' if k%3 else 'aqua'
        # Lit glazing, painted at the sill and lit from the soffit.
        m.quad('Office',(u,-gutter*3,h/2+gutter),panel,h,
               lambda j:tint(glow,(.06 if j<2 else .38)*area))
        m.box('Metal',(u+bay_w/2,-gutter*3,h/2),(gutter,gutter*2,h),tint=tint('steel'))
        if col in (1,2):
            hand=1 if col==1 else -1
            m.bar('Metal',(u+hand*panel/3,-gutter*5,h*.31),(u+hand*panel/3,-gutter*5,h*.58),
                  joint*2,tint('glass'),sides=6)
            m.quad('Ray',(u,-gutter*4,h*.58),panel-joint,gutter/2,tint(c))
            m.quad('Cabinet',(u,-gutter*4,h*.15),panel,h*.23,tint('night'))
            m.box('Metal',(u,-gutter*3,h),(panel,gutter*2,gutter),tint=tint('steel'))
            if col==1:
                m.ad((k+8)%16,(u,-gutter*4,h*.73),gutter*5)
            continue
        for r in range(3):
            z=(r+1)*step/6
            m.box('Metal',(u,-gutter*4,z),(panel,gutter*3,gutter),tint=tint('steel'))
            m.quad('Tube',(u,-gutter*6,z+joint),panel,joint*2,tint(glow,.45))
            for b in range(5):
                x=u+(b-2)*panel/6
                v=gutter*(2+(r+b)%3)
                m.box('Cabinet',(x,-gutter*4,z+(v+gutter)/2),(panel/7,gutter,v),
                      tint=tint(spark[(b+k*r+col)%8],.8))
                m.quad('Office',(x,-gutter*5,z+gutter*1.5),gutter,gutter/2,tint('cream'))
        # Interior light bounces off the top corner of the glass.
        m.quad('Ray',(u,-gutter*4,h-gutter),panel-gutter,gutter/2,tint(glow))
    cap=solid['awning']
    m.box('Metal',(0,-walk/4,cap-gutter),(bay-gutter,walk/2+gutter,gutter*2),tint=tint('steel'))
    crest=solid['marquee'][k%4]*(bay-gutter)
    m.box('Jacket',(0,-walk/2,cap),(bay-gutter,gutter*3,step/4),tint=tint('night'))
    m.quad('Tube',(0,-walk/2-gutter*2,cap+step/9),crest,gutter,tint(c))
    m.quad('Ray',(0,-walk/2-gutter*2,cap-step/9),bay-gutter*2,gutter/2,tint(c))
    for b in range(-2,3):
        with m.at((b*(bay-gutter*3)/5,0,0)):
            if (k%4==1 or k%4==3) and abs(b)>1:
                lantern_box(m,-walk/2+gutter*2,cap-step/4,'melon' if k%4==1 else 'cream')
            else:
                m.ad((k*3+b+16)%16,(0,-walk/2-gutter*2,cap),step/6)
        if b==0: continue
        m.box('Tube',(b*bay/5,-walk/4,cap-gutter*2),(gutter*2,gutter*3,joint*2),
              tint=tint('cream',.6))
    # Side banners and light strips alternate with the roof line.
    if k%3!=0:
        u=bay*.43*(1 if k%2 else -1)
        m.box('Jacket',(u,-walk/4,cap/2),(gutter*2,gutter*2,cap),tint=tint('night'))
        m.bar('Metal',(u,-walk/4,cap-gutter*3),(u,-walk/4-bay/6,cap-gutter*3),joint*2,tint('steel'),sides=6)
        with m.at((u,-walk/4-step/9,cap-step/3),pi/2):
            m.box('Fabric',(0,0,0),(bay/6,joint,step/2),tint=tint(c))
            m.ad((k*5)%16,(0,-joint,step/14),bay/7)
            for j in [-1,1]:
                m.quad('Office',(0,-joint,-step/10+j*gutter),bay/8,gutter/2,tint('cream',.65))


def shop(m,s,index):
    # Local -Y faces the street. A store has one five-metre bay.
    colour=spark[index%len(spark)]
    count=solid['building'][index%len(solid['building'])]
    h=count*step
    shade=tint(random.choice(['glass','white','cream','steel','white']))
    size=bay-gutter
    m.box('Tile',(0,bay,h/2),(size,chunk,h),tint=shade)
    m.box('Glass',(0,-gutter,step/2),(size-gutter*3,gutter*2,step-gutter*2))
    frontage(m,colour,index)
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
