"""Five spans. Draw each moving leaf in its heel frame (+X towards the joint)."""
from workshop import *

span=bridge['length']
width=bridge['width']
arm=bridge['opening']/2
gap=(span-2*arm)/4
reach=width/2
y=bridge['centre']
datum=bridge['elevation']
beam=bridge['depth']
curb=bridge['farFace']
green=c('rail')
iron=c('roof')
light=(.55,.51,1.)
cream=c('cream')
pipe=bridge['halo']
high=bridge['post']
unit=bridge['base']


def lantern(q,x,y,z,twins=True):
    a=pipe
    q.bar('Metal',(x,y,z),(x,y,z+high),a,green,a*.6,sides=tube//2)
    q.bar('Gilt',(x,y,z),(x,y,z+rail),a*2,sides=tube//2)
    d=high-rail
    # Keep the pole continuous between the scrolls and add the brass
    # collar at the lip of the cast base. The leaf lights tilt with it.
    q.bar('Metal',(x,y,z+rail),(x,y,z+rail+2*a),2*a,iron,a,sides=tube//2)
    q.bar('Gilt',(x,y,z+high),(x,y,z+high+3*a),a,cream,a/5,sides=tube//2)
    if twins:
        q.box('Metal',(x,y,z+d),(2*rail+a,a,a),0,c('green'))
    for side in ((1,-1) if twins else (1,)):
        s=x+side*rail if twins else x
        if twins:
            q.bar('Metal',(x,y,z+d-rail),(s,y,z+d),a/2,green,sides=tube//2)
            q.arch('Metal',(x+side*rail/3,y,z+d-rail/4),a*1.92,a*1.42,
                   a*.65,steps=tube,tint=iron)
        q.bar('Lamp',(s,y,z+d),(s,y,z+d+rail*.72),a*1.25,c('gold'),a*1.92,sides=tube//2)
        q.bar('Metal',(s,y,z+d+rail*.72),(s,y,z+high),a*2,iron,a/3,sides=tube//2)
        q.bar('Metal',(s,y,z+d-a/3),(s,y,z+d),a*1.42,iron,sides=tube//2)
        for u in (-1,1):
            q.bar('Metal',(s+u*a*1.25,y,z+d),(s+u*a*1.92,y,z+d+rail*.72),
                  a/6,iron,sides=4)


def panels(q,length,count,moving):
    # Parabolic chord across each fixed span. Prime the top and toe
    # with different lamps so both edges stay separate in silhouette.
    dx=length/count
    for side in (-1,1):
        v=(reach-pipe)*side
        q.box('Enamel',(length/2,v,rail),(length,pipe,pipe),0,green)
        q.box('Pearl',(length/2,v,.32),(length,pipe,pipe),0,light)
        q.box('Metal',(length/2,v,-.21),(length,pipe*2,.43),0,green)
        q.box('Pearl',(length/2,v+side*pipe,-.29),(length,pipe,pipe),0,light)
        def h(t):
            return -beam*((1-t/3) if moving else (1-.28*(4*t*(1-t))))
        for i in range(count):
            x=i*dx
            base=h(i/count)
            top=h((i+1)/count)
            for k in range(3):
                # Individual cast rail panels, grouped in thirds.
                w=x+(k+.5)*dx/3
                q.box('Metal',(w,v,.49),(pipe,pipe,rail),0,c('green'))
            q.box('Metal',(x,v,.49),(pipe*1.7,pipe*1.7,rail),0,green)
            q.box('Metal',(x,v,base/2),(pipe*2,pipe*2,-base),0,green)
            a,b=(x,v,base),(x+dx,v,top)
            q.beam('Enamel',a,b,2*pipe,3*pipe,green)
            edge=(x+dx,v,-.38) if moving or i<count/2 else (x,v,-.38)
            origin=a if edge[0]!=x else b
            q.beam('Metal',origin,edge,pipe*1.6,pipe*1.6,green)
            q.beam('Pearl',(origin[0],v+side*pipe,origin[2]),(edge[0],v+side*pipe,edge[2]),
                   pipe*.66,pipe*.66,light)
            q.box('Gilt',(x,v+side*pipe,-.54),(pipe*2,pipe,pipe*2))
        if moving:
            lantern(q,length-1,v,0,False)
            q.box('Core',(length-j,v,rail),(pipe*2,pipe*2,pipe*2),0,c('scarlet'))
        else:
            for v0 in (.25,.75):
                lantern(q,v0*length,v,0)


def rolling():
    q=Kit()
    depth=bridge['ties']
    q.box('Stone',(arm/2,0,-pipe*2),(arm-2*j,width-pipe*3,pipe*4),0,c('ash'))
    # Road face with the broken white lines and two outer maintenance walks.
    for s in (-1,1):
        v=s*(reach-curb/2-pipe)
        q.box('Rose',(arm/2,v,pipe/2),(arm-2*j,curb,pipe),0,c('putty'))
        q.box('Stone',(arm/2,s*(reach-curb-2*pipe),j),(arm-2*j,pipe,2*j),0,c('porcelain'))
    strip=width-2*(curb+pipe)
    for v in samples(-strip/2,strip/2,bridge['axles'])[1:-1]:
        for x in samples(0,arm,depth)[1::2]:
            q.box('Stone',(x,v,j),(arm/depth,pipe,2*j),0,c('putty'))
    # Deep bays and diagonal tension members on the underside.
    lines=samples(-reach+curb,reach-curb,bridge['axles'])
    def low(x):
        return -beam*(1-x/arm/3)
    for k,v in enumerate(lines):
        q.beam('Enamel',(0,v,low(0)/2),(arm,v,low(arm)/2),
               2*pipe,-low(arm)-pipe,green)
        q.beam('Enamel',(0,v,low(0)),(arm,v,low(arm)),3*pipe,2*pipe,c('steel'))
        # Rack wheels under the pivots.
        q.arch('Metal',(0,v,0),beam*1.38,beam*.99,pipe*3,pi,pi*1.5,tube,iron)
        for angle in samples(pi,1.5*pi,tube//2):
            q.beam('Metal',(0,v,0),(beam*cos(angle),v,beam*sin(angle)),2*pipe,2*pipe,green)
        if k==0:
            continue
        for i in range(depth):
            x=arm*i/depth
            e=x+arm/depth
            p=lines[k-1]
            z=low(x)+pipe
            for a,b in ((p,v),(v,p)):
                q.beam('Enamel',(x,a,z),(e,b,low(e)+pipe),pipe,pipe,c('steel'))
            q.box('Metal',(x,(v+p)/2,z),(2*pipe,v-p,pipe*2),0,green)
    panels(q,arm,depth,True)
    return q.make('Wing')


def fixed():
    q=Kit()
    q.box('Enamel',(gap/2,0,-pipe*2),(gap-j,width-3*pipe,pipe*4),0,iron)
    for off in samples(-reach+curb,reach-curb,bridge['axles']):
        q.box('Metal',(gap/2,off,-beam/2),(gap-j,pipe*2,beam/2),0,iron)
    panels(q,gap,bridge['stays'],False)
    return q.make('Fixed')


def pier_section(moving):
    q=Kit()
    r=unit if moving else unit*.65
    height=datum-water
    top=height-pipe
    q.box('Rose',(0,0,top/2),(2*r,width,top),0,c('putty'))
    # The salmon stone end courses are lit from the cap. Leave the
    # reveal between adjacent blocks dark around each bulb.
    strips=bridge['blocks']
    for s in (-1,1):
        v=s*(reach+r/2)
        for k in range(strips):
            z=top/strips*(k+.5)
            q.box('Rose',(0,v,z),(r*2,r,top/strips),j*3,c('white',.69+.28*k/strips))
        q.box('Gilt',(0,v,top),(2*r+pipe,r+pipe,pipe*2))
        # Split the cap on the stone courses and return the dark line
        # around the corners of the machinery house.
        for x in (-r/2,r/2):
            q.box('Rose',(x,v,top+.55),(r,r,rail),2*j,c('porcelain'))
        q.box('Metal',(0,v,top+rail),(2*r+pipe,r+pipe,pipe),0,iron)
        for x in (-r*.72,0,r*.72):
            q.box('Metal',(x,s*(reach+r+j),top*.44),(pipe,pipe,top*.79),0,c('rail'))
        for x in (-r/2,r/2):
            q.box('Lamp',(x,s*(reach+r+pipe/2),top-.52),(r*.45,pipe*2,pipe*2),0,c('gold'))
        q.box('Rose',(0,v+s*pipe,pipe),(2*r+pipe,r+2*pipe,pipe*3),pipe,c('ash'))
        if moving:
            q.box('Pane',(0,s*(reach+r+j),top-.95),(2*r-j,j,1.45),0,c('cream',.45))
        else:
            lantern(q,0,v,top+rail)
    return q.make('Caisson' if moving else 'Buttress')


def build():
    fixed()
    rolling()
    pier_section(True)
    pier_section(False)
    centre=-span/2
    skew=radians(bridge['skew'])
    def location(x,z):
        return (centre+(x-centre)*cos(skew),y+(x-centre)*sin(skew),z)
    for number,sign in enumerate((1,-1)):
        pivot=centre+sign*arm
        # The near leaf points left. Rotation about local Y raises
        # both free tips, leaving the heels and abutments stationary.
        turn=pi if sign>0 else 0.
        leaf=place('Wing','Leaf-'+str(number),location(pivot,datum),turn+skew)
        leaf.rotation_euler[1]=-radians(bridge['openingAngle'])
        place('Caisson','Seat-'+str(number),location(pivot+sign*unit,water),skew)
        place('Buttress','FixedSeat-'+str(number),location(pivot+sign*gap,water),skew)
        for i in range(2):
            at=location(pivot+sign*gap*i,datum-i*bridge['rise']/2)
            plate=place('Fixed','Span-'+str(number)+'-'+str(i),at,pi-turn+skew)
            plate.rotation_euler[1]=atan2(bridge['rise']/2,gap)
        # Seat the outer trusses on stonework overlapping the embankments.
        q=Kit()
        h=datum-bridge['rise']-water
        q.box('Rose',(0,0,h/2),(unit*8,width+2*curb,h),pipe,c('putty'))
        q.box('Stone',(0,0,h),(unit*8+curb,width+3*curb,rail),pipe,c('stone'))
        for v in (-reach,reach):
            lantern(q,0,v,h)
        install(q,'Abut-'+str(number),location(centre+sign*span/2,water),skew)
