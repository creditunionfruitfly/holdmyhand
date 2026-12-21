"""A single, linked calving front, hinged at the water and split from the top down."""
from ice import *
from avalanche import boil

cut=finish['calve']
width,depth,height=cut['size']
n=cut['pieces']
detail=cut['ribs']
gap=cut['split']
hinge=Vector((*cut['hinge'],water))
spray=Vector((*cut['contact'],water))
pitch=width/n
base=cut['foot']


def line(i,y,t):
    # The two lips use the same fault surface. The seam tapers toward
    # the heel and widens at the crown.
    x=(i-n/2)*pitch
    x+=.14*pitch*cos(i+y*3+t)+.12*pitch*sin(7*i+8*t+y)
    return x+gap*(.61*sin(i*2+y*12+21*t)+.36*sin(y*4+37*t))


def wall(i):
    q=Ice()
    rng=random.Random(seed+i)
    levels=cut['ribs']*3
    profile=samples(0,1,levels)
    def point(u,v,w):
        t=(w*(height+base)-base)/height
        a,b=line(i,v,t),line(i+1,v,t)
        d=gap*(.08+ramp(.26,1,t)*.47)
        x=a+d+u*(b-a-2*d)
        y=depth*v
        z=t*height
        face=cos(x*3+t+v)+.46*sin(x*8+t*2+v)+.35*sin(17*t+x)
        y+=depth*(.14*sin(x*.49+v)+.059*face)+gap*cos(x*7+t*18)
        y+=ramp(.23,-.04,t)*depth*.18
        z+=ramp(.39,1,t)*(.38*face+1.36*cos(x*.61)+.64*sin(x+v*4))
        return Vector((x,y,z))
    # Use a continuous section along the two sides and the two broken
    # faces. Close the top using exactly the same perimeter vertices.
    edges=samples(0,1,detail)
    path=[(u,0) for u in edges[:-1]]+[(1,v) for v in edges[:-1]]
    path+=[(u,1) for u in edges[::-1][:-1]]+[(0,v) for v in edges[::-1][:-1]]
    rings=[[point(u,v,w) for u,v in path] for w in profile]
    def tint(i):
        z=i//len(path)
        x=i%len(path)
        u,v=path[x]
        side=(1-ramp(0,.36,min(u,1-u)))
        shade=.43*side+.36*(1-z/levels)+.11*sin(x*6+z*.29)
        return mix(rgb('white'),rgb('teal'),max(0,min(.93,shade)))
    # Wet foot, vertical split faces and a thin snow cornice.
    for a,b,mat in [(0,detail//2,'Blue'),(detail//2,levels-detail//2,'Rime'),
                    (levels-detail//2,levels,'Firn')]:
        q.loft(rings[a:b+1],mat,lambda k:tint(k+a*len(path)),cap=False,smooth=mat!='Rime')
    for w in (0,1):
        q.patch('Firn' if w else 'Blue',[[point(u,v,w) for u in edges] for v in edges],inverse=not w)
    for k in range(tube):
        p=point(rng.random(),rng.random(),1)
        q.spike('Firn',p-Vector((0,0,gap)),(gap*2,gap*2,gap*3),seed=k,n=tube//2)
    install(q,'Tower-'+str(i),hinge)
    chips=Ice()
    for k in range(tube*2):
        p=point(0 if k%2 else 1,rng.uniform(0,.25),rng.uniform(.38,1))
        r=rng.uniform(gap/3,gap*2)
        chips.spike('Rime',p,(r,r*.62,r*1.64),rgb('white'),seed=seed+k,n=tube//2)
    install(chips,'Splinter-'+str(i),hinge)


def punch(k):
    rng=random.Random(seed+k)
    v=(k+.5)/cut['jets']
    x=(v-.5)*width
    jet=Ice()
    drops=Ice()
    top=cut['throw']*(.96-.41*abs(v*2-1))
    radius=width/cut['jets']
    angles=samples(0,tau,rim)[:-1]
    pattern=[rng.uniform(.82,.95) for a in angles]
    def plume(u,i):
        a=angles[i]
        teeth=sin(4*a+k)*.064+.037*cos(7*a+k)
        lace=pattern[i]+teeth+.094*sin(3*a+u*2+k)
        h=top*u*(1+(lace-1)*u)
        r=radius*(1.54-.26*sin(3*u)+.11*sin(5*a+u)-.37*u*u)
        return Vector((x+r*cos(a)+(x*.43+cut['fling']/2)*u*u,r*sin(a)-u*u*cut['fling']*.43,h-j))
    rings=[[plume(t,i) for i in range(rim)] for t in samples(0,1,tube)]
    jet.loft(rings,'Spume',lambda i:mix(rgb('blue'),rgb('white'),i//rim/tube),cap=False,smooth=True)
    # A thick rolling lower cloud spreads at the surface. Break up
    # the crown with lofted pockets of aerated water between the jets.
    for i in range(rim):
        f=rng.uniform(.068,.93)
        p=plume(f,i)
        r=radius*rng.uniform(.31,.72)*(1.2-.52*f)
        boil(jet,p,(r,r,r*1.24),rng)
    for i in range(0,rim,3):
        end=rings[-1][i]
        a=end-rings[-2][i]
        jet.taper('Spume',[(*rings[-2][i],gap),(*end,gap*.7),(*(end+a*.43),j)],rgb('white'),tube//2)
    for i in range(cut['spray']):
        p=plume(rng.uniform(.66,1.15),rng.randrange(rim))
        r=rng.uniform(j,gap*.34)
        drops.oval('Plume',p,(r,r,r*1.51),rgb('white'),n=tube-2)
    install(jet,'Punch-'+str(k),spray)
    install(drops,'Wall-'+str(k),spray)


def runup():
    q=Ice()
    near=Vector((-spray.x,course[-1][1]-spray.y,0))
    a=atan2(near.y,near.x)
    r=near.length
    rows=[]
    for angle in samples(a-pi*.68,a+pi*.53,rim*3):
        row=[]
        for u,h in [(-1,0),(-.41,.48),(-.19,1),(0,.9),(.04,.53),(.27,.36),(.64,0)]:
            wick=.47+.14*sin(41*angle)+.14*cos(17*angle)+.14*cos(24*angle+u*5)
            reach=r+cut['spread']*u+wick
            row.append((cos(angle)*reach,sin(angle)*reach,(h*wick-.14)*(-water+cut['lip'])))
        rows.append(row)
    q.patch('Spume',rows)
    install(q,'Swash-0',spray)
    q=Ice()
    rng=random.Random(seed)
    for i in range(rim):
        y=rng.uniform(-cut['spread'],cut['spread'])
        h=(-water+cut['lip'])*rng.uniform(.8,1.1)
        x=rng.uniform(-link*.72,link*.51)
        stem=rng.uniform(j,gap)
        q.taper('Spume',[(x,y,0,stem*2),(x+stem,y-j,h*.71,stem),(x+stem*5,y-j,h,j)],
                rgb('white'),n=tube//2)
        q.oval('Plume',(x+stem*2,y,h+stem*3),(stem/2,stem/2,stem),n=tube//2)
    install(q,'Lace-0',Vector((-edge,course[-1][1],water)))


def build():
    for i in range(n):
        wall(i)
    for k in range(cut['jets']):
        punch(k)
    runup()
