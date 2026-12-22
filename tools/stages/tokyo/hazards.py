"""All contact meshes use the dimensions in hazards.json."""
from shop import *
import midway
span=traps['caseSpan']
depth=traps['caseDepth']
rise=traps['caseRise']
band=traps['bandDepth']
lip=traps['underside']
unit=span/16


def cabinet(vendor,c):
    m=Bay(4 if vendor else 1)
    if vendor:
        midway.dispenser(m,c)
    else:
        midway.game(m,c,int(c=='blue'))
        # Runners see the skid plate as soon as the case hits the ground.
        with m.at((0,0,0),pitch=pi/2):
            midway.grill(m,(0,0,-unit),solid['shaftSides'],span-unit*4)
            for i in (-1,1):
                m.led((i*(span/2-unit),-joint,-unit),unit/2,'aqua',depth-3*unit)
                for j in (-1,1):
                    m.button((i*(span/2-unit),0,j*(depth/2-unit)),joint,'steel','Metal',joint)
                m.led((0,-joint,i*(depth/2-unit)),span-unit*4,'gold',post)
    # The vents, sockets and skid plate count towards the swept volume.
    # Register the finished shell, including the inset grille on its back.
    for axis,extent,low in [(0,span,-span/2),(1,depth,-depth/2),(2,rise,0)]:
        a,b=min(p[axis] for p in m.verts),max(p[axis] for p in m.verts)
        assert abs((b-a)-extent)<gutter
        for p in m.verts:
            p[axis]=low+(p[axis]-a)*extent/(b-a)
    return m


def tin(m,c,detail=True):
    # One soda size throughout the district, including the dispenser.
    r=midway.rim
    w=unit
    m.revolve((0,0,0),[(r-joint/2,-w),(r,-w+joint),(r,w-joint),
              (r-joint/2,w)],'Cabinet',c,8)
    m.revolve((0,0,0),[(r+joint/4,-post),(r+joint/4,post)],'Office','cream',8,False)
    m.revolve((0,0,w),[(r,-joint/2),(r,joint/4)],'Metal','glass',8)
    if detail:
        m.box('Metal',(0,0,w+joint/2),(joint,post,joint/2),tint=tint('gold'))


def spill(m):
    # The breakaway display slides out in short trays. Its broken front
    # gathers loose cans. A continuous amber lip reads above wet paint.
    w=fit['service']
    n=round(width/w)
    r=midway.rim
    dy=band/2
    for i in range(n):
        k=width/n
        with m.at(((i-(n-1)/2)*k,0,0)):
            m.box('Cabinet',(0,0,unit),(k-joint,dy,unit*2),joint,cover(m.frame))
            m.box('Metal',(0,dy/2,unit*2),(k-joint,post,unit*3),joint,midway.metal)
            for j in range(fit['vendor']):
                x=(j-(fit['vendor']-1)/2)*(r*2+joint)
                with m.at((x,0,unit*3)):
                    tin(m,spark[(i+j)%len(spark)],False)
            for j in (-1,1):
                with m.at((j*k/4,-unit*3,r),m.rng.uniform(-.35,.35),pi/2,0):
                    tin(m,spark[(i+j)%len(spark)])
                m.box('Metal',(j*(k/2-post),0,unit),(post,dy+post,unit*2),tint=midway.metal)
            m.box('Ray',(0,-dy/2,unit*2),(k-post,post,post),tint=tint('gold'))
            m.led((0,-dy/2-joint,unit*.53),k*.6,'aqua')
            with m.at((0,-dy/2-joint,unit*.8),roll=0):
                for j in (-1,1):
                    m.bar('Ray',(0,0,post),(j*midway.pitch,0,-joint),joint,tint('cream'),sides=4)


def cloth(m):
    # Wrap the screen around a bowed fabric section and stitch a rim on
    # both sides. Keep every strand above the same underside at rest.
    height=rise
    n=fit['folds']
    def p(i,t,off=0):
        u=i/n
        fold=sin(u*tau*4)*sin(pi*t)*gutter
        z=t*height+fold
        return ((u-.5)*(width+gutter),band*t+fold+off,z)
    for j in range(n):
        points=[]
        for i in range(4):
            points.extend(p(j+i/3,t) for t in (0,.15,.5,.85,1))
        m.poly(points,[(k,k+5,k+6,k+1) for k in range(15) if k%5<4],
               'Fabric',cover('ruby' if j%2 else 'white'),True)
        pts=[p(j,t,-joint) for t in (0,.15,.5,.85,1)]
        m.pipe('Jacket',pts,joint/2,midway.metal,4)
        with m.at(((j+.5-n/2)*(width+gutter)/n,0,0)):
            m.revolve((0,0,0),[(joint,0),(joint,post)],'Metal',midway.metal,6)
            m.arch('Metal',(0,0,gutter),midway.pitch,midway.pitch-joint,post,steps=8,tint=midway.metal)
    r=gutter/2
    for s in (-1,1):
        x=s*width/2
        m.bar('Cabinet',(x,0,gutter),(x,band,height),r,midway.metal,sides=8)
        m.oval('Metal',(x,0,gutter),(midway.pitch,)*3,midway.metal,8,4)
    m.bar('Tube',(-width/2,0,r),(width/2,0,r),r,tint('gold'))
    m.bar('Metal',(-width/2,band,height),(width/2,band,height),r,midway.metal,sides=8)
    with m.at((0,band/2-cup,step/4),pitch=-atan2(band,height)):
        m.box('Cabinet',(0,0,0),(bay*.48,post,height*.53),post,midway.black)
        m.ad(9,(-seat,-post,0),seat)
        m.tag('東京',(shelf,-post,0),seat,'white')
        for i in (-1,1):
            m.led((0,-post,i*(height*.25-joint)),bay*.44,'aqua',joint)


def sonar(m,wake):
    # Shape the crest to the actual swept band. The upper encounter
    # joins the long whisker, the lower one breaks into radial ripples.
    n=solid['divisions']
    # The outer beads reach 4.5 radii at the crest. Keep them
    # a paving joint below the recorded jump over the Paris keg.
    limit=read('hazards')['barrel']['small'][1]
    r=(limit-joint)/4.5 if wake else gutter/2
    for j in range(n):
        def p(i):
            t=i/n-.5
            return (t*width,0,r*(1+abs(2*t)**2))
        m.bar('Tube',p(j),p(j+1),r,tint('aqua' if wake else 'gold'),sides=8)
    for j in range(5):
        t=j/4-.5
        m.oval('Ray',(t*width,0,r*(2+abs(2*t)**2)),(2*r,1.5*r,1.5*r),tint('white'))
    if wake:
        # Two curving fronts and an uneven folded lip of light. Stop at
        # the contact depths and leave a clear gap between the bows.
        for s in (-1,1):
            def crest(i):
                t=i/n-.5
                y=s*(band/2-joint-r*(2*t)**2)
                return (t*width,y,2*joint+r*(1+sin(t*tau*4))/4)
            for i in range(n):
                a,b=crest(i),crest(i+1)
                m.bar('Ray',a,b,joint,tint('aqua'),sides=5)
                def foam(p):
                    return (p[0],p[1]/2,p[2]*2+r)
                m.poly([a,b,foam(b),foam(a)],[(0,1,2,3)],'Ray',
                       lambda j:tint('jade' if j<2 else 'blue',.75 if i%4 else .25))
                if i%3==0:
                    m.oval('Ray',foam(a),(r/3,r/4,r/2),tint('cream'),6,4)
    else:
        # Brass collars and tassels connect the broad amber band to the
        # high whisker. Nothing extends below the slide clearance.
        for i in range(1,8):
            u=i/8-.5
            base=(u*width,0,r*(2+abs(2*u)**2))
            top=(u*(width+gutter),0,base[2]+r*(2+i%3))
            m.bar('Jacket',base,top,r,tint('ruby'),r/2,sides=8)
            m.oval('Tube',top,(r,r,r/2),tint('gold'),8,4)


def build():
    machine=cabinet(True,'ruby').make('Drink')
    for j,(kind,z,x) in enumerate(course):
        label='Gate-'+str(j)
        if kind=='crowd': continue
        if kind=='vend':
            place(machine,label,(x,z,0))
            continue
        m=Bay(4)
        if kind=='arcade':
            m=cabinet(False,'lilac' if x>0 else 'blue')
        elif kind=='cans':
            spill(m)
            s=1 if z<viaduct else -1
            place(machine,'Shop-'+str(j),(s*(walk+gutter),z,gutter),-s*pi/2)
        elif kind=='awning': cloth(m)
        else: sonar(m,kind=='wake')
        drop(m,label,(x,z,lip if kind in ('awning','whisker') else 0))
