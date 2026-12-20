"""Four original resort elevations. All return corners have real depth."""
from deco import *

names=['ORVELA','ZELUNA','MARIVO','SOLIRA']


def casement(m,k,w,h,colour):
    panes=4 if k%2 else 3
    # Cold sky over a warm blind. The outer frame projects past the panes.
    for q in range(panes):
        x=((q+.5)/panes-.5)*w
        low='denim' if (q+k)%3 else 'smoke'
        m.quad('Glass',(x,-j,0),w/panes,h,lambda i:c(low,.33) if i<2 else c('sky',.46))
        if (q+k)%3==0:
            for i in range(4):
                m.quad('Enamel',(x,-j*2,(.38-i/14)*h),w/panes,2*j,c('shell',.64))
    for x in line(-w/2,w/2,panes):
        m.box('Enamel',(x,-4*j,0),(6*j,9*j,h+lip),tint=c('snow'))
    for z in (-h/2,h/5,h/2):
        m.box('Enamel',(0,-5*j,z),(w+lip,8*j,5*j),tint=c('snow'))
    m.box('Lime',(0,-7*j,-h/2-lip),(w+lip*4,lip*3,lip),tint=c(colour))
    m.slab('Lime',(0,-lip*3,h/2+2*lip),(w+lip*6,lip*8,lip*2),lip,c(colour),3)
    m.box('Enamel',(0,-lip*7,h/2+2*lip),(w+lip*4,j,4*j),tint=c('snow'))


def marquee(m,k,w,trim,bright):
    # Two facing panels on a fin, linked back to the slab at every floor.
    y=-bay/3
    h=rise*1.5
    for a in [-1,1]:
        m.box('Enamel',(0,y/2,rise*2+a*h/3),(lip*2,-y,lip*2),tint=c(trim))
    with m.at((0,y,rise*2),-pi/2):
        m.box('Enamel',(0,0,0),(w,lip*3,h),lip,c(trim))
        for x in (-1,1):
            m.box('Lamp',(x*w*.41,-lip*1.625,0),(j*4,j*3,h-lip*4),tint=c(bright))
        m.sign(names[k],(0,-lip*2,0),h/9,'snow',True)
        for side in (-1,1):
            for i in range(3):
                m.box('Enamel',(0,0,side*(h/2+lip*i*2)),
                      (w*(1.3-.25*i),lip*4,lip),tint=c(bright if i==1 else trim))


def lobby(m,k,accent,trim):
    for i in range(-2,3):
        x=i*rise
        # Recessed pairs of doors. A highlight on the transoms picks out
        # the underside of the canopy from the running eye.
        with m.at((x,-2*j,0)):
            top=solid['canopy']
            w=rise-2*lip
            for sign in (-1,1):
                m.quad('Glass',(sign*w/4,0,top/2),w/2,top,
                       lambda n:c('indigo' if n<2 else 'smoke',.25))
                m.box('Metal',(sign*w/2,-lip,top/2),(lip,3*lip,top),tint=c('trim'))
                m.box('Enamel',(sign*w/4,-4*j,top/5),(w/2,5*j,top/3),tint=c(trim))
                if not i:
                    m.bar('Metal',(sign*lip,-lip,top*.34),(sign*lip,-lip,top*.61),j*2,c('lemon'))
            m.box('Metal',(0,-j,top/2),(6*j,lip,top),tint=c('trim'))
            m.box('Enamel',(0,-lip,top*.75),(w,lip,lip),tint=c('shell'))
            m.box('Lamp',(0,-lip,top*.43),(w,4*j,2*j),tint=c('lemon'))
            if not i:
                m.slab('Lime',(0,-bay/4,top),(bay+1,bay*.61,lip*4),rail,c(accent))
                m.sign(names[k],(0,-bay*.55-lip,top+3*lip),rail*.64,trim,material='Enamel')
                for hand in (-1,1):
                    x=hand*(bay/2-lip)
                    m.bar('Lime',(x,-bay/3,0),(x,-bay/3,top),lip*2,c('shell'))
                    for z in (lip,top-lip*3):
                        m.bar('Metal',(x,-bay/3,z),(x,-bay/3,z+lip),lip*2+j,c('trim'))
                continue
            # Stitched alternating runs and a scalloped valance. The ribs
            # recess so they can be seen from below at a grazing angle.
            strips=9
            edge=-bay*.42
            band=rise/strips
            for col in range(strips):
                x=(col-strips//2)*band
                tint=c(accent if col%2==0 else 'snow')
                l,r=x-band/2,x+band/2
                z=top-rail/2
                m.poly([(l,0,top),(l,edge,z),(r,edge,z),(r,0,top)],[(0,1,2,3)],'Canvas',tint)
                hem=[(x+band*.5*cos(u),edge,z-lip-band*.25*sin(u)) for u in line(0,pi,5)]
                m.poly([(l,edge,z),(r,edge,z),*hem],[tuple(range(len(hem)+2))],'Canvas',tint)
            for side in [-1,1]:
                m.bar('Metal',(side*w/2,0,top-rail),(side*w/2,edge,top-rail/2),
                      2*j,c('trim'),sides=6)


def hotel(k):
    base,trim,bright,pale=schemes[k]
    m=Deco()
    w=chunk*2-lip*6
    height=rise*3
    # Repeated projecting slabs with the same return as the glazed wings.
    m.slab('Lime',(0,bay,height/2),(w,chunk,height),rail*(1+k/3),c(base))
    for z in (rise,height):
        m.slab('Lime',(0,bay,z),(w+lip*3,chunk+rail,lip*4),rail,c(pale))
        m.slab('Enamel',(0,bay,z+lip),(w+lip*4,chunk+rail+lip,lip),rail,c(trim))
    for level in range(2):
        z=(level+1.5)*rise
        for hand in [-1,1]:
            for i in [1,2]:
                with m.at((hand*(i-.25)*bay*.83,0,z)):
                    if k==2 and i==2:
                        m.dial(0,-lip,0,rail,trim,'denim',True)
                    else:
                        casement(m,k,bay*.6,rise*.52,bright if k%2 else trim)
            with m.at((hand*w/2,bay,z),hand*pi/2):
                casement(m,k,bay,rise*.52,trim)
    # A different crown for each silhouette. Some wings have promenade
    # balconies, others a central cascade of ceramic sunburst fins.
    if k%2:
        for side in (-1,1):
            for level in (1,2):
                with m.at((side*bay,0,rise*level+lip*3)):
                    m.slab('Lime',(0,-rail/2,0),(rise*2,rail*1.75,lip*2),rail/2,c(pale))
                    with m.at((0,-rail*1.33,lip)):
                        m.rail(rise*2-rail,rail,trim)
    for i in range(3):
        m.slab('Lime',(0,bay/2,height+rail*i/2),
               (bay*(1.6-i/3),bay+rail/(2+i),rail*.6),rail/2,c(pale if i!=1 else trim))
    m.slab('Lime',(0,0,2*rise),(rise,rail*1.5,height*2/3),rail/2,c(pale))
    m.dial(0,-rail*.8,height-lip*2,rail*.82,trim,'surf',True)
    for i in range(-1,2):
        top=height-rail*1.5
        m.box('Lime',(i*rail*.74,-rail,(top+rise)/2),(rail*.4,rail,top-rise),
              lip,c(trim if k%2 else bright))
        m.box('Enamel',(i*rail*.74,-rail*1.5,(top+rise)/2),(lip,j,top-rise-lip*4),tint=c('snow'))
    with m.at((-rise*2,0,0)):
        marquee(m,k,rail*1.25,trim,bright)
    lobby(m,k,bright,trim)
    return m.make('Front'+str(k))


def row():
    models=[hotel(i) for i in range(len(names))]
    for i,(k,back) in enumerate(zip(solid['hotels'],solid['setback'],strict=True)):
        y=floor+chunk*(2*i+1)
        place(models[k],'Hotel-'+str(i),(-solid['front']-back,y,lip),pi/2)
