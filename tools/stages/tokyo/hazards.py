"""All contact meshes use the dimensions in hazards.json."""
from district import *
span=traps['caseSpan']
depth=traps['caseDepth']
rise=traps['caseRise']
band=traps['bandDepth']
lip=traps['underside']
unit=span/16


def cabinet(vendor,c):
    m=Kit()
    half=span/2
    y=-depth/2
    # The cabinet stands on local Z. Its +Y rear edge is the pivot.
    m.box('Cabinet',(0,0,rise/2),(span,depth,rise),unit,tint(c))
    m.box('Cabinet',(0,y+unit,rise/2),(span-unit*2,unit,rise-unit*3),tint=tint('night'))
    m.box('Metal',(0,0,unit),(span-unit,depth,2*unit),unit,tint('steel'))
    for side in (-1,1):
        m.box('Tube',(side*(half-unit),y+joint,rise/2),(unit/2,2*joint,rise-unit*2),tint=tint('cream'))
        with m.at((side*(half-unit+joint),0,rise/2),side*pi/2):
            m.ad(1 if vendor else 0,(0,-unit,0),depth-unit)
    if vendor:
        for i in range(3):
            z=rise/2+(i+1)*unit*4
            m.quad('Office',(0,y-joint,z-unit),span-4*unit,4*unit,tint('cream'))
            for j in range(6):
                x=(j-2.5)*2*unit
                m.bar('Cabinet',(x,y-unit,z-2.5*unit),(x,y-unit,z),unit*.75,tint(spark[(i+j)%len(spark)]),sides=8)
                m.bar('Metal',(x,y-unit,z),(x,y-unit,z+joint),unit*.75,sides=8)
                m.quad('Tube',(x,y-unit,z-unit*3),unit,joint,tint('jade'))
        m.ad(1,(-span/5,y-joint,rise/3),span/3)
        m.quad('Tube',(span/5,y-joint,rise/3),3*unit,unit,tint('gold'))
        m.quad('Glass',(0,y-joint,rise/7),span*.75,2*unit)
    else:
        m.ad(0,(0,y-joint,rise*.70),span*.72)
        m.ad(11,(0,y-joint,rise/4),span/2)
        m.box('Metal',(0,y,rise*.46),(span-unit,4*unit,unit*2),unit/2,tint('steel'))
        m.bar('Metal',(-half/2,y-unit,rise*.46),(-half/2,y-unit,rise*.58),joint*2)
        m.oval('Tube',(-half/2,y-unit,rise*.58),(unit,unit,unit),tint('ruby'))
        for j in (0,1,2):
            m.oval('Ray',(j*unit*2,y-unit,rise*.5),(unit*.7,unit*.7,unit/2),tint(spark[j]))
        # On its back the control deck points up. Put a striped light rail
        # at the foot so the fallen block remains legible on approach.
        for i in range(4):
            m.quad('Tube',((i-1.5)*span/5,y-joint,rise*.08),span/8,unit,tint('gold'))
    return m


def spill(m):
    # One connected row of cans, knocked out of the adjacent dispenser.
    side=width/2
    r=band/4-joint
    n=int(width/(2*r))
    for k in range(n):
        with m.at(((k+.5)*width/n-side,0,r+joint),pitch=pi/2):
            c=spark[k%len(spark)]
            m.bar('Cabinet',(0,0,-r),(0,0,r),r,tint(c))
            for s in (-1,1):
                m.bar('Metal',(0,0,r*s),(0,0,(r+joint)*s),r,tint('glass'))
            m.bar('Ray',(0,0,-joint*3),(0,0,joint*3),r+joint,tint('gold'))
            m.bar('Ray',(0,0,r+joint),(0,0,r+2*joint),r/2,tint('aqua'))


def cloth(m):
    # Loose fabric trails back, the straight leading bar hangs lowest.
    y=traps['bandDepth']
    n=solid['divisions']
    for k in range(n):
        def p(i,b):
            u=i/n
            return ((u-.5)*(width+gutter),b*(y+gutter*sin(u*tau*4)),b*(rise+gutter*sin(u*tau*2)))
        m.poly([p(k,0),p(k+1,0),p(k+1,1),p(k,1)],[[0,1,2,3]],'Fabric',
               tint('ruby' if (k*12//n)%2 else 'white'))
    m.bar('Tube',(-width/2,0,gutter/2),(width/2,0,gutter/2),gutter/2,tint('gold'))
    m.ad(9,(0,-joint,rise/2),rise*.65)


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
        m=Kit()
        if kind=='arcade':
            m=cabinet(False,'lilac' if x>0 else 'blue')
        elif kind=='cans':
            spill(m)
            s=1 if z<viaduct else -1
            place(machine,'Shop-'+str(j),(s*(walk+gutter),z,gutter),-s*pi/2)
        elif kind=='awning': cloth(m)
        else: sonar(m,kind=='wake')
        drop(m,label,(x,z,lip if kind in ('awning','whisker') else 0))
