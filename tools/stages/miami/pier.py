"""A timber landing on the seaward side and the long view through the gate."""
from deco import *
from launch import sheets

plan=finish['pier']
edge=solid['reef']
side=bay/2
radius=plan['rail']
cut=plan['panels']
halfPost=lip/2
width=plan['bench']
top=solid['canopy']
start=plan['approach']
end=start+plan['bays']*bay


def rail_section(m):
    # Pale casings with a varnished cap. Avoid fine repeating wire
    # that is smaller than a pixel in the view from the runner.
    for i in range(cut+1):
        x=i*bay/cut-side
        m.box('Enamel',(x,0,radius/2),(lip,lip,radius),tint=c('shell'))
    m.box('Timber',(0,0,radius),(bay,lip*2,lip),tint=c('bark'))
    m.box('Enamel',(0,0,lip),(bay,lip,lip),tint=c('snow'))
    for i in range(1,cut):
        m.box('Metal',(0,0,i*radius/cut),(bay,j,j*2),tint=c('trim'))


def pier():
    m=Deco()
    m.box('Lime',(0,0,-lip*2),(bay,bay,lip*2),tint=c('smoke'))
    step=bay/plan['slats']
    for i in range(plan['slats']):
        m.box('Timber',(0,-side+step*(i+.5),-lip/2),(bay,step-j,lip),
              tint=c('shell' if i%cut else 'sunset'))
    for sign in [-1,1]:
        x=sign*(side-lip*2)
        m.bar('Lime',(x,-side,-rail),(x,-side,-lip),lip*2,c('smoke'),sides=8)
        m.box('Lime',(x,0,0),(lip*2,bay,j),tint=c('snow'))
    with m.at((side,0,0),pi/2):
        rail_section(m)
    m.make('Apron')
    for i in range(plan['bays']):
        place('Apron','Landing-'+str(i),(edge+side,start+(i+.5)*bay,0))
    for y,hand in [(start,-1),(end,1)]:
        m=Deco()
        with m.at((0,hand*halfPost,0)):
            rail_section(m)
        drop(m,'Return-'+str(hand),(edge+side,y,0))


def seat(m):
    h=rail/2-halfPost
    for x in (-rail,rail):
        m.box('Lime',(x,0,h/2),(lip*2,rail/2,h),lip/2,tint=c('snow'))
        m.bar('Metal',(x,0,lip),(x,rail/4,radius),lip/2,c('trim'),sides=6)
    for q in range(cut):
        m.box('Timber',(0,(q-cut/2)*lip,h),(width,lip-j,lip),tint=c('shell'))
        m.box('Enamel',(0,rail/4,h+lip*(q+2)),(width,lip/2,lip-j),tint=c('mint'))


def awning(m,tone):
    # Two overlapping sails. Convex seams and a lifted corner read
    # clearly from the far side of the final two wake landings.
    r=side-lip*2
    poles=[]
    for i in range(4):
        a=(i-1)*pi/2
        dx,dy=cos(a),sin(a)
        x,y=r*(dx+dy),r*(dy-dx)
        t=top+(rail if i%2 else 0)
        poles.append(Vector((x,y,t)))
        m.bar('Metal',(x,y,0),(x,y,t+lip),lip,c('peacock'),sides=8)
        m.oval('Lamp',(x,y,t+lip),(lip*2,)*3,c('shell'),8,4)
        m.bar('Enamel',(x,y,0),(x,y,radius),lip*2,c(tone),sides=8)
    for k,shade in enumerate((tone,'shell')):
        a,b,c0=(poles[(2*k+j)%4] for j in range(3))
        rows=[]
        for t in line(0,1,cut*2):
            line0=[]
            for f in line(0,1,cut):
                p=a.lerp(c0,f).lerp(b,t*(1-j))
                p.z+=lip*2*k-rail/2*(1-t)*sin(pi*f)
                line0.append(p)
            rows.append(line0)
        sheets(m,rows,'Canvas',shade)
        for p in (a,c0):
            m.bar('Enamel',b,p,j*2,c('lemon'),sides=5)
    with m.at((0,r-lip*5,0)):
        seat(m)


def promenades():
    pier()
    for i,tone in enumerate(plan['sunshades']):
        m=Deco()
        awning(m,tone)
        drop(m,'Lookout-'+str(i),(edge+side,start+bay/2+i*chunk,0))
    # Reuse mature palms and the low-detail crown past the active
    # walkway. Plant them between the shelters, in pairs of beds.
    stem=bpy.data.objects['BarkFar-0']
    tip=bpy.data.objects['FanFar-0']
    offset=(tip.location-stem.location)/stem.scale.z
    trunk=Deco()
    # At this distance resolve the bend but leave the rough rings to
    # the fifteen trees that the runner actually reaches.
    for i in range(cut):
        def stem_point(t):
            return Vector((offset.x*t*t,offset.y*t,offset.z*t))
        trunk.bar('Timber',stem_point(i/cut),stem_point((i+1)/cut),
                  trees['bark'],c('bark'),sides=8)
    trunk.make('Remote')
    for i,(east,y,scale) in enumerate(plan['palms']):
        if east:
            assert (y-start)%chunk==bay+side
        z=lip if not east else 0
        x=edge+side if east else -edge-width/2-lip
        base=Vector((x,y,z))
        m=Deco()
        m.slab('Lime',(0,0,rail/4),(width,width,rail/2),rail/2,c('shell'))
        m.slab('Enamel',(0,0,rail/2),(width+lip,width+lip,lip),rail/2,c('lagoon'))
        drop(m,'Tub-'+str(i),base)
        for k in (-1,1):
            place('Bed'+str(i%3),'Petals-'+str(i)+'-'+str(k),base+Vector((0,k*rail/2,rail/2)))
        place('Remote','Tree-'+str(i),base,0,(scale,)*3)
        place('Horizon0','Fan-'+str(i),base+offset*scale,0,(scale,)*3)


def skyline():
    n=solid['shaftSides']
    for k,(x,y,storeys,r) in enumerate(plan['stacks']):
        m=Deco()
        # Curved blue casements with white spandrels. Use a single
        # curved surface for each tower and alternate strips of shade.
        height=storeys*rise
        def circle(h,w):
            return [(w*cos(a*tau/n),w*sin(a*tau/n),h) for a in range(n)]
        m.loft([circle(0,r),circle(height,r)],'Glass',
               lambda i:c(('denim','surf','sky')[i%n%3],.5 if i<n else 1),smooth=True)
        for i in range(storeys+1):
            h=i*rise
            w=r+rail*(1 if i%cut else 2)
            m.loft([circle(h,w),circle(h+lip*4,w)],'Lime',c('snow'),smooth=True)
            if i<storeys:
                m.loft([circle(h+lip*4,w-lip),circle(h+radius,w-lip)],'Glass',
                       c('sky' if i%cut else 'denim'),cap=False,smooth=True)
        for i in range(n):
            with m.at((0,0,0),i*tau/n):
                m.box('Metal',(0,-r,height/2),(lip*2,lip*2,height),tint=c('trim'))
                if i%cut:
                    continue
                m.box('Enamel',(0,-r,height/2),(rail,rail,height),tint=c('mint'))
        m.loft([circle(height,r*3/4),circle(height+rise,r*3/4)],'Glass',c('peacock'),smooth=True)
        m.loft([circle(height+rise,r),circle(height+rise+lip*4,r)],'Enamel',
               c(plan['sunshades'][k]),smooth=True)
        m.slab('Lime',(0,0,lip),(2*r+rail*2,2*r+rail*2,rail),rail,c('shell'))
        drop(m,'Vista-'+str(k),(x,y,0))
    # Tie the two distant rotundas together above head height. Let
    # light pass through the glazed balusters above the rounded rib.
    a,b=plan['stacks'][-2:]
    az,bz=a[1],b[1]
    half=hypot(b[0]-a[0],bz-az)/2-min(a[-1],b[-1])+lip
    level=rise*plan['footbridge']
    m=Deco()
    m.slab('Lime',(0,0,level),(2*half,rise,rail),rail/2,c('shell'))
    for s in (-1,1):
        with m.at((0,0,0),pi if s<0 else 0):
            m.box('Enamel',(0,-rise/2,level),(2*half,lip,lip*2),tint=c('coral'))
            m.box('Glass',(0,-rail,level+rail),(2*half,lip,radius),tint=c('peacock'))
            m.bar('Metal',(-half,-rail,level+rail+radius/2),(half,-rail,level+rail+radius/2),
                  lip,c('trim'))
            for x in line(-half,half,n):
                m.box('Enamel',(x,-rail,level+rail),(lip,lip*2,radius),tint=c('snow'))
            m.pipe('Lime',[(x,-rail,level-rail/2-rise*(x/half)**2) for x in line(-half,half,n)],
                   rail/3,c('snow'),n=6)
    drop(m,'SkyBridge',((a[0]+b[0])/2,(az+bz)/2,0),atan2(bz-az,b[0]-a[0]))
