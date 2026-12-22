"""Raised shearing floors, loading apron, scoured iron and original enamel letters."""
from country import *
from geology import grade
from typecase import letters

length,width,eaves,peak=yard['building']
baywidth=length/yard['yard']
roof=width/2
lip=12*j
front=-roof
rust=c('rust')
steel=c('glint')
water=c('marine')
black=c('diesel')
s=rail


def nameplate(f,title,p,size,colour,trim):
    x,y,z=p
    w=(len(title)+1)*size
    h=size*1.75
    f.box('Paint',p,(w,6*j,h),2*j,c(colour))
    for side in (-1,1):
        f.box('Metal',(x,y-3*j,z+side*(h/2-2*j)),(w-j,j,2*j),0,c(trim))
        f.box('Metal',(x+side*(w/2-2*j),y-3*j,z),(2*j,j,h-6*j),0,c(trim))
        for sign in (-1,1):
            f.rivet((x+side*(w/2-6*j),y-4*j,z+sign*(h/2-6*j)),j,c('amber'))
    u=size/6
    for n,letter in enumerate(title):
        if letter==' ':
            continue
        base=x+size*(n-(len(title)-1)/2)-u*2
        for path in letters[letter].split():
            coords=[(base+int(a)*u,y-4*j,z+(int(b)-3)*u)
                    for a,b in zip(path[::2],path[1::2])]
            f.pipe('Paint',coords,u*.41,c(trim),n=5)


def board(title,num):
    h=rail*1.75
    f=Kit()
    extent=s if num==0 else s*.74
    for x in (-extent,extent):
        f.bar('Timber',(x,0,-s/6),(x,0,h+s/3),6*j,.83,sides=6)
        f.box('Paint',(x,0,s/2),(s/7,s/7,lip),0,c('paper'))
    nameplate(f,title,(0,-9*j,h),extent/4,'marine' if num%2==0 else 'umber','paper')
    return f.make('Direction-'+str(num))


def hall():
    f=Kit()
    apron=s/2
    ridge=eaves+peak
    # Trusses, tie beams and diagonal bracing on the working floor.
    for x in line(-length/2,length/2,yard['yard']):
        for y in (front,roof):
            f.box('Timber',(x,y,eaves/2),(lip,lip,eaves+s/3),tint=.8)
            f.bar('Timber',(x,y,eaves),(x,0,ridge),7*j,.92,sides=4,smooth=False)
            f.bar('Timber',(x,y,eaves-s),(x,y*.72,eaves),6*j,.72,sides=4,smooth=False)
            f.bar('Timber',(x,y/2,eaves),(x,0,ridge),5*j,sides=4,smooth=False)
            f.box('Paint',(x,y,s/4),(lip+j,lip+j,s),tint=black)
            f.rivet((x,y-lip/2,eaves-s),2*j,rust)
        f.box('Timber',(x,0,eaves),(lip,width,lip),tint=.61)
        f.box('Timber',(x,0,eaves+peak/2),(lip,lip,peak))
    for sign in (-1,1):
        theta=sign*atan2(peak,roof)
        reach=hypot(peak,roof)
        with f.at((0,0,ridge),pitch=theta):
            f.box('Iron',(0,-sign*(reach/2+lip),lip),
                  (length+4*lip,reach+2*lip,lip),j,c('glint'))
            for x in line(-length/2,length/2,yard['yard']*2):
                f.box('Paint',(x,-sign*(reach/2+lip),lip*1.5),
                      (j*4,reach+2*lip,3*j),tint=rust)
            for k in line(s/4,reach,yard['yard']):
                f.box('Timber',(0,-sign*k,0),(length+3*lip,lip,lip),tint=.73)
        x=sign*(length/2+lip*.65)
        f.box('Iron',(x,0,eaves/2),(5*j,width,eaves),tint=.79)
        f.loft([[(u,y,z) for y,z in [(front,eaves),(roof,eaves),(0,ridge)]]
                for u in [x-j,x+j]],'Timber',.82)
        for t in line(-1,1,8):
            f.box('Paint',(x+sign*4*j,t*width/5,eaves+peak/4),
                  (2*j,j*4,peak*.36),tint=black)
        for z in (apron,eaves):
            f.box('Paint',(x+sign*4*j,0,z),(j*5,width+lip,lip),tint=water)
        y=sign*(roof+lip*2)
        f.bar('Metal',(-length/2,y,eaves),(length/2,y,eaves),lip*.61,steel)
        f.bar('Metal',(x,y,0),(x,y,eaves),4*j,steel)
    f.bar('Metal',(-length/2-lip*2,0,ridge+lip),(length/2+lip*2,0,ridge+lip),lip,rust)
    f.box('Iron',(0,roof+lip,eaves/2),(length,lip,eaves),tint=.65)
    f.box('Timber',(0,0,apron/2),(length,width,apron),tint=.61)
    # A loading ramp and two stalls between the sliding leaves.
    f.box('Timber',(0,front-s/2,apron-lip/2),(length,s,lip),tint=.95)
    for x in line(-length/2,length/2,8):
        f.bar('Timber',(x,front-s+lip,-lip),(x,front-s+lip,apron),6*j,sides=4)
    with f.at((0,front-s,apron-4*j),pitch=atan2(apron,s)):
        f.box('Timber',(0,-s/2,0),(2*s,s+lip,8*j))
        for y in line(-s,-lip,5):
            f.box('Timber',(0,y,5*j),(2*s,4*j,3*j),tint=.74)
    f.box('Metal',(0,front-lip,eaves-s/4),(length,lip,lip),tint=steel)
    for side in (-1,1):
        x=side*(length-baywidth)/2
        f.box('Iron',(x,front-lip,eaves/2),(baywidth,lip/2,eaves),tint=1.11)
        with f.at((x,front-1.5*lip,eaves*.6)):
            f.box('Glass',(0,0,0),(baywidth/2,4*j,s),tint=c('ink'))
            for q in line(-baywidth/4,baywidth/4,4):
                f.box('Paint',(q,-3*j,0),(4*j,4*j,s),tint=c('paper'))
            for z in (-s/2,0,s/2):
                f.box('Paint',(0,-5*j,z),(baywidth/2+4*j,3*j,j*4),tint=c('paper'))
        # Cross-braced sliding doors and wheel hangers.
        with f.at((side*baywidth*.76,front-lip*2,eaves*.48)):
            w,h=baywidth*.6,eaves*.65
            f.box('Timber',(0,0,0),(w,lip/2,h))
            for hand in (-1,1):
                f.box('Paint',(0,-6*j,hand*h/2),(w,7*j,lip),tint=water)
                f.box('Paint',(hand*w/2,-6*j,0),(lip,6*j,h),tint=water)
                f.bar('Metal',(hand*w*.38,0,h/2),(hand*w*.38,0,h/2+s/2),j*3,steel)
                f.ring('Metal',(hand*w*.38,0,h/2+s/2),s/8,j*3,rust,tube)
            f.bar('Timber',(-w/2,-7*j,-h/2),(w/2,-7*j,h/2),6*j,sides=4)
    for x in (-s,s):
        for y in line(front+rail,roof-rail,6):
            f.box('Timber',(x,y,s),(s/8,s/8,s*1.7))
        for z in (s*.75,s*1.25,s*1.75):
            f.box('Timber',(x,0,z),(7*j,width-s*2,8*j))
    nameplate(f,'EMBER CREEK',(0,front-3*lip,eaves+.22*s),s*.43,'red','paper')
    # Goosenecks pass above the enamel letters. Warm reflectors in the
    # open bays put three planes of depth behind the sliding doors.
    for x in (-baywidth,0,baywidth):
        height=eaves+(s if x==0 else 0)
        f.sweep('Metal',[(x,front,eaves-2*j,3*j),(x,front-s/2,height+lip,3*j),
                         (x,front-s,height+s/4,3*j),(x,front-s*1.5,height+lip,3*j)],rust)
        f.bar('Paint',(x,front-s*1.5,height+lip),(x,front-s*1.5,height),
              s/10,water,s/3)
        f.oval('Beacon',(x,front-s*1.5,height),(s/7,s/7,s/7),c('cream'))
    for y in (-width/4,0,width/4):
        f.bar('Metal',(0,y,eaves),(0,y,eaves-s),j,black)
        f.bar('Paint',(0,y,eaves-s/2),(0,y,eaves-s*.75),s/12,water,s/3)
        f.oval('Beacon',(0,y,eaves-s*.82),(s*.25,s*.25,s*.15),c('cream'))
        for side in (-1,1):
            f.box('Beacon',(side*s*1.24,y,s*.96),(s/10,s/10,s*.41),j,c('amber'))
            for i in range(3):
                w=s*(2+i*.88)
                f.box('Timber',(side*w,y,s),(s*.84,s*.96,s),j,tint=1.22)
                for sign in (-1,1):
                    f.box('Metal',(side*w+s*.24*sign,y,s),(s/12,s*.98,s+j),tint=steel)
    return f.make('Creek hall')


def engine():
    f=Kit()
    # Horizontal single-cylinder oil engine with a pair of iron flywheels,
    # a long flat belt and a separate drive pulley on its own bearing.
    for x in (-s,s):
        f.box('Timber',(x,0,lip/2),(s/4,s*1.05,lip))
    f.box('Iron',(0,0,lip*1.6),(s*2.6,s*.65,lip*1.26),3*j,.61)
    for y in (-s/4,s/4):
        f.bar('Metal',(-s,y,s*.38),(-s/3,y,s*.91),j*7,rust,sides=5)
        f.bar('Metal',(-s/3,y,s*.91),(s/3,y,s*.38),j*7,rust,sides=5)
    f.bar('Metal',(-s/3,-s*.8,s*.91),(-s/3,s*.8,s*.91),j*6,steel)
    for side in (-1,1):
        with f.at((-s/3,side*s*.5,s*.91)):
            f.arch('Metal',(0,0,0),s*.62,s*.54,lip,tint=rust)
            f.bar('Metal',(0,-s/8,0),(0,s/8,0),lip,rust)
            for a in line(0,tau,8)[:-1]:
                f.bar('Metal',(0,0,0),(s*.55*cos(a),0,s*.55*sin(a)),3*j,rust,2*j,tube//2)
            f.ring('Paint',(0,side*lip/2,0),s*.59,j*2,water)
    f.box('Paint',(s*.69,0,s*.54),(s*.75,s*.57,s*.53),j*6,water)
    for i,x in enumerate(line(s*.56,s*1.06,tube)):
        f.bar('Metal',(x,0,s*.91),(x+2*j,0,s*.91),s/4,steel if i%4==0 else rust)
    f.bar('Metal',(0,0,s*.91),(s*1.16,0,s*.91),s/5,rust)
    f.bar('Metal',(0,-s*.16,s*.89),(-s*.48,-s*.16,s*1.11),s/18,steel)
    f.bar('Metal',(s,0,s),(s,0,s*2),s/14,black)
    f.bar('Metal',(s,0,s*1.37),(s,0,s*1.78),s/8,rust)
    f.bar('Metal',(s,0,s*2),(s,0,s*2+4*j),s/7,black,s/14)
    for y in (-s*.72,s*.72):
        for x,z in [(-s/3,s*.91),(s*1.15,s*.64)]:
            f.bar('Metal',(x,y-lip/2,z),(x,y+lip/2,z),s/6,steel)
        for z in (-s/6,s/6):
            f.bar('Paint',(-s/3,y,s*.91+z),(s*1.15,y,s*.64+z),4*j,black,sides=4)
        f.bar('Metal',(s*1.15,0,s*.64),(s*1.15,y,s*.64),4*j,rust)
    return f.make('Oil engine')


def build():
    house,motor=hall(),engine()
    for row,mesh,label in [(yard['sheds'],house,'Shed'),(yard['engine'],motor,'Flywheel')]:
        for i,(x,y,direction) in enumerate(row):
            z=grade(x,y)
            if mesh==motor:
                for tx,ty in yard['tanks']:
                    if abs(x-tx)<yard['radius'] and abs(y-ty)<yard['radius']+s/2:
                        y=ty+(1 if y>ty else -1)*(yard['radius']+s/2)
                # The apron machine stands on the raised deck. Keep its
                # long axis parallel to the rails and the other two clear of taps.
                for centre,station,side in yard['sheds']:
                    if abs(y-station)<length/2 and abs(x-centre)<roof+s:
                        x=centre-side*(roof+s/2)
                        z=grade(centre,station)+s/2
            place(mesh,label+'-'+str(i),(x,y,z),direction*pi/2 if label=='Flywheel' else -direction*pi/2)
    for i,(side,y,title) in enumerate(yard['boards']):
        x=side*yard['wire']
        place(board(title,i),'Sign-'+str(i),(x,y,grade(x,y)),-side*pi/6)
