"""Folded collars of refrozen water, loose prisms and the snow beneath them."""
from ice import *
import grotto

falls=finish['icefalls']
reed=falls['reed']
chip=grotto.chip


def drapery(k,s,side,x,length):
    q=Ice()
    # Vertical flow lines converge on the same cold base. The top
    # terminates in the shell above each group of hanging teeth.
    rand=random.Random(k+seed)
    anchor=station(s,side*x)
    samples_y=samples(-length,length,round(rim*length/link))
    count=tube
    crown=grotto.vault['crown']
    rows=[]
    for y in samples_y:
        bell=sin(1.5*y+k)
        toe=cos(5*y)+.42*sin(11*y)
        wave=cos(23*y+bell)+.54*cos(9*y+toe)
        phase=tau*(y/length+1)/4
        arch=sin(phase)
        col=[]
        for t in samples(0,1,count):
            h=t*(crown+chip*bell)-kerb
            slope=ramp(0,.24,t)*ramp(1,.43,t)
            root=arch*(.82+.18*toe)
            lip=reed*(1+wave*1.13+toe*.5+sin(t*7+y))
            skew=sin(t*3+bell)*chip*slope
            lateral=(1-root)*link*2+(t**3)*half
            col.append((side*(lateral-lip+skew),y,h+floor_at(s+y)-floor_at(s)))
        rows.append(col)
    q.patch('Blue',rows,lambda i:mix(rgb('blue'),rgb('white'),.5+.2*cos(i/(count+1))+.17*sin(i)),
            inverse=side==-1)
    for i in range(tube):
        y=rand.uniform(-length,length)
        r=rand.uniform(reed/4,reed)
        h=rand.uniform(chip,link*2)
        p=(side*(chip+rand.uniform(-reed,reed)),y,h)
        q.taper('Needle',[(p[0],y,0,r*1.6),(p[0]*.8,y,h/2,r),
                          (p[0]*1.1,y,h*.83,r*.63),(*p,r*.17)],rgb('white'),tube//2)
    install(q,'Fold-'+str(k),anchor)


def talus(a,index):
    rand=random.Random(seed+a)
    q=Ice()
    p=station(a)
    for side in (-1,1):
        for k in range(falls['group']):
            y=rand.uniform(0,chunk)
            x=rand.uniform(edge,falls['shoulder'])
            size=rand.uniform(chip/3,chip)
            h=rand.uniform(chip/2,chip*2)
            at=station(a+y,x*side,-chip)-p
            q.spike('Rime',at,(size,size*1.4,h+chip),
                    mix(rgb('mint'),rgb('white'),rand.random()),(-side*reed,0),k,n=tube//2)
            for j in (-1,1):
                q.spike('Glaze',at+Vector((-side*size,j*size,0)),(size/2,size,h*.7+chip),
                        rgb('white'),seed=k+j,n=tube//2)
    install(q,'Fallout-'+str(index),p)


def build():
    for k,(side,s,x,length) in enumerate(falls['runs']):
        drapery(k,s,side,x,length)
    for i,a in enumerate(range(grotto.lo,grotto.hi,chunk)):
        talus(a,i)
