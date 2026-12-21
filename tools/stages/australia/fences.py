"""Split hardwood posts, wire strainers, tie plates and draped cable."""
from country import *
from geology import grade

pitch=chunk/yard['yard']
x=yard['wire']
s=rail
wire=c('slate')
patina=c('rust')
chalk=c('paper')


def span(k,wire_only):
    form=Kit()
    w=pitch
    # Two runs of wire on the open plain, plank and cable at the yards.
    for z in ([s/4,s/2,s*.78,s] if wire_only else [s/4,s*.62]):
        path=[(-7*j,y,z-j*(k+1)*sin(pi*y/w),j*.56) for y in line(0,w,4)]
        form.sweep('Metal',path,wire,n=4)
    if not wire_only:
        for z in [s*.42,s*.88]:
            form.box('Timber',(-s/9,w/2,z),(4*j,w-j,12*j),0,.9+k*.09)
    return form.make('Link-'+str(k))


def upright(k):
    form=Kit()
    width=(6+k)*j
    # A hewn crown, small lean and an oxidised round nail head on each tie.
    a=(k-1)*j
    ring=[(-1,-1),(.75,-1),(1,-.72),(1,1),(-.65,1),(-1,.46)]
    form.loft([[(u*width+x0,v*width,h+(v-u)*d) for u,v in ring]
               for h,x0,d in [(-s/3,0,0),(s,0,0),(s*1.16,a,1.5*j)]],'Timber',.96-k*.12)
    for z in ([s/4,s/2,s*.78,s] if k<2 else [s*.42,s*.88]):
        form.bar('Metal',(-width+j,0,z),(-width-j*4,0,z),1.65*j,patina,sides=tube//2)
    if k==2:
        form.box('Paint',(0,0,s*1.09),(2*width+3*j,2*width+2*j,5*j),j,chalk)
        form.box('Beacon',(-width-2*j,0,s*1.09),(2*j,9*j,4*j),0,c('amber'))
    return form.make('Post-'+str(k))


def brace():
    f=Kit()
    f.bar('Timber',(0,s/16,s*.96),(0,pitch-s/12,s*.28),s/15,.76,sides=tube//2)
    f.bar('Metal',(0,s/16,s*.22),(0,pitch-s/12,s*.88),j,wire,sides=4)
    z=s*.55
    f.bar('Metal',(0,pitch/2-s/6,z-s/24),(0,pitch/2+s/6,z+s/24),j*3,patina,sides=tube//2)
    for sign in (-1,1):
        f.bar('Metal',(0,pitch/2+sign*s/8,z+sign*s/32),(0,pitch/2+sign*s/8,z+sign*s/32+j*2),
              j*4,patina,sides=tube//2)
    return f.make('Raker')


def build():
    stakes=[upright(i) for i in range(3)]
    runs=[span(i,i<2) for i in range(3)]
    end=brace()
    for i,(side,first,last) in enumerate(yard['fences']):
        count=round((last-first)/pitch)
        assert count*pitch==last-first
        stile=i in (0,4,5,8)
        a=0 if side>0 else pi
        for k in range(count+1):
            y=first+k*pitch if side>0 else last-k*pitch
            root=(side*x,y,grade(side*x,y))
            post=2 if stile or k in (0,count) else (i+k)%2
            place(stakes[post],f'Stake-{i}-{k}',root,a)
            if k<count:
                place(runs[2 if stile else (i+k)%2],f'Fence-{i}-{k}',root,a)
                if k in (0,count-1):
                    place(end,f'Brace-{i}-{k}',root,a)
