"""Open the full ground floor up to the walk. The copper frames sit outside
the plaster line. Daylight can travel between the sails and the counters."""
from deco import *

fig=finish['frontage']
depth=fig['depth']
top=solid['canopy']
height=fig['counter']
wide=rise-2*lip
brass=(c('lemon')[0],(ink['lemon'][1]+ink['sunset'][1])/2,ink['sunset'][2])


def hall(m,w,base,accent,trim):
    # Leave the first half-bay open, with a real back wall, pilasters
    # and a ceiling return, so sun patches run into the shaded arcade.
    m.slab('Lime',(0,bay+depth/2,rise/2),(w,chunk-depth,rise),rail,c(base))
    m.box('Lime',(0,depth/2-j,rise/2+top/2),(w-2*lip,depth+lip,rise-top),tint=c(base))
    m.box('Timber',(0,depth/2,-lip/2+j),(w,depth+2*lip,lip),tint=c('shell'))
    for hand in (-1,1):
        x=hand*(w+5*rise)/4
        m.box('Lime',(x,depth/2,top/2),((w-5*rise)/2,depth+lip*2,top),lip,c(base))
    for i,x in enumerate(line(-2.5*rise,2.5*rise,5)):
        octagon='shell' if i%3 else accent
        m.box('Lime',(x,depth/2,top/2),(lip*2,depth,top),tint=c(base,.52))
        m.box('Lime',(x,-lip,top/2),(lip*3,lip*4,top),lip,c(octagon))
        for z in (lip,top-lip*2):
            m.box('Enamel',(x,-lip,z),(lip*3+4*j,lip*4+2*j,lip*2),tint=c(trim))
            m.box('Metal',(x,-lip,z+lip),(lip*3+6*j,lip*4+4*j,2*j),tint=brass)
        for d in (-1,0,1):
            m.quad('Enamel',(x+lip*d/2,-lip*3-j,top/2),2*j,top-lip*7,c(trim,.8))
    # Two thin shadow gaps around the curved frieze.
    for z in (rise-rail/2,rise-lip*3):
        m.slab('Enamel',(0,0,z),(w,lip*4,4*j),lip,c(trim),3)


def opal(m,x,y,h,drop=1):
    r=fig['lantern']*drop
    m.bar('Metal',(x,y,h),(x,y,top),j,brass,sides=5)
    m.bar('Metal',(x,y,h+r/2),(x,y,h+r),r*.65,brass,r*.5,8)
    m.oval('Lamp',(x,y,h),(r,r,r),c('sunset'),10,6)
    m.bar('Metal',(x,y,h-j),(x,y,h+j),r+j,brass,sides=10)


def fanlight(m,i,k,accent,trim):
    # Tinted clerestory glazing in three strips over a ventilated opening.
    y=-lip
    high=top*3/4
    m.box('Metal',(0,y,high),(wide,lip,lip),tint=c(trim))
    m.quad('Lamp',(0,y-lip*.54,high),wide,2*j,c('sunset'))
    parts=fig['panels']//(4 if k%2 else 3)
    for q in range(parts):
        x=((q+.5)/parts-.5)*wide
        m.quad('Glass',(x,y,high+top/8),wide/parts,top/4,
               lambda p:c('denim' if p<2 else 'sky',.29 if (i+k)%2 else .44))
        m.box('Metal',(x+wide/(2*parts),y-j,high+top/8),(j*4,lip,top/4),tint=brass)
        if k%2:
            m.arch('Enamel',(x,y-j*2,high),top/8,top/8-2*j,j,0,pi,12,c('shell'))
        else:
            for hand in (-1,1):
                m.bar('Enamel',(x,y-2*j,high),(x+hand*wide/(2*parts),y-2*j,top),
                      j*1.5,c('shell'),sides=4)


def lobby(m,k,accent,trim):
    # Doors parked at an angle. Through the opening the back desk
    # has a sun-and-ray emblem, a stone counter and a set of room keys.
    r=rail*.54
    for hand in (-1,1):
        with m.at((hand*wide/2,0,0),-hand*pi/4):
            x=-hand*rail*.55
            h=top*.72
            m.quad('Glass',(x,0,h/2),rail*1.1,h,lambda i:c('denim',.28) if i<2 else c('sky',.33))
            for z in (0,h,h/5):
                m.box('Enamel',(x,-j,z),(rail*1.1,lip,lip),tint=c(trim))
            for u in (0,x*2):
                m.box('Metal',(u,0,h/2),(lip,lip,h),tint=brass)
            m.bar('Metal',(x*1.66,-lip,h/3),(x*1.66,-lip,h*.62),2*j,brass)
            for z in (h/3,h*.62):
                m.bar('Metal',(x*1.66,-lip,z),(x*1.66,0,z),j,brass,sides=6)
        opal(m,hand*r,rail,top*.78,.71)
        for i in range(4):
            m.quad('Timber',(hand*rise*.37,depth-4*j,height+lip*(3+2*i)),rail*.68,lip,c('bark'))
            for slot in (-1,0,1):
                m.quad('Metal',(hand*rise*.37+slot*lip*2,depth-5*j,height+lip*(3+2*i)),lip,4*j,brass)
    m.slab('Timber',(0,depth*.63,height/2),(rise*.62,rail*.72,height),lip*2,c('rust'))
    m.slab('Lime',(0,depth*.63,height),(rise*.66,rail*.82,lip),lip*2,c('shell'))
    m.quad('Enamel',(0,depth-2*j,top/2),wide,top,c(trim,.44))
    z=height+r
    m.arch('Metal',(0,depth-4*j,z),r,r-3*j,2*j,0,pi,24,brass)
    for a in line(0,pi,fig['panels']):
        m.bar('Lamp',(0,depth-6*j,z),(r*.95*cos(a),depth-6*j,z+r*.95*sin(a)),j,c('lemon'),sides=4)
    m.box('Canvas',(0,0,2*j),(wide/2,depth,2*j),tint=c(trim))
    for hand in [-1,1]:
        m.box('Canvas',(hand*(wide/4-lip),0,3*j),(j*3,depth-lip,j),tint=c('lemon'))
    m.sign('LOBBY',(0,depth-7*j,z-lip*2),lip*2,'shell')


def bar(m,i,k,accent,trim):
    # Back bars alternate mirrored shelves and ceramic end bays. Every
    # service opening keeps the width of the awning immediately above it.
    m.quad('Enamel',(0,depth-j,top/2),wide,top,c(trim,.34))
    m.quad('Glass',(0,depth-2*j,top*.51),wide*.9,top*.58,
           lambda p:c('indigo',.65) if p<2 else c('peacock',.62))
    for z in (height,height+rail/2,height+rail):
        m.box('Timber',(0,depth-lip*2,z),(wide*.94,lip*4,lip),tint=c('rust',.62))
        m.quad('Lamp',(0,depth-lip*4-j,z),wide*.94,2*j,c('sunset'))
    for x in [-rail,0,rail]:
        opal(m,x,rail*.55,top*(.73 if x else .68),.65)
    apron=fig['apron']
    m.box('Lime',(0,apron/2,height/2),(wide,apron,height),tint=c(trim,.5))
    for q in range(fig['slats']):
        x=((q+.5)/fig['slats']-.5)*wide
        m.quad('Enamel',(x,-j,height/2),wide/fig['slats']-2*j,height-lip*2,
               c(accent if (q+k)%2 else 'shell',.78))
    m.box('Metal',(0,-2*j,height-lip),(wide,lip,lip),tint=brass)
    m.slab('Lime',(0,apron/2-lip,height),(wide,apron+lip*2,lip),lip,c('shell'),3)
    m.bar('Metal',(-wide/2,-lip*2,lip),(wide/2,-lip*2,lip),2*j,brass,sides=6)
    if abs(i)==2:
        r=rail/3
        m.dial(0,-lip,height*.53,r,'shell',trim)
        m.sign(fig['displays'][(k+(i>0))%4],(0,-lip*3,height*.52),lip*1.42,'snow')
