"""Gentoos on a separate outcrop. The drawing unit is one standing bird."""
from ice import *

cast=finish['rookery']
bench=Vector(cast['ledge'])
eye=cast['eye']
bone=Vector(cast['pivot'])
w=cast['wings']
sole=cast['foot']


def front(n):
    # Split the rings at the bib so a single, crisp change of colour
    # can follow the moving edge of its pattern on the chest.
    rings=[]
    for z,y,a,b,sector in cast['knots']:
        angles=[]
        half=pi*max(sector,j)
        for u,v in [(-half,half),(half,tau-half)]:
            angles.extend(samples(u,v,n//2)[:-1])
        rings.append([(a*sin(t),y-b*cos(t),z) for t in angles])
    form=Ice()
    form.loft(rings,'Plumage',rgb('coal'),cap=False,smooth=True)
    for i in range(len(form.sides)):
        if i%n<n//2:
            form.labels[i]=('Plumage',rgb('white'),True)
    # Individual stiff tail feathers terminate just above the snow.
    for i in range(-tube//3,tube//3+1):
        x=i*eye
        tip=.43-abs(x)
        form.taper('Plumage',[(x,.112,.18,eye*2),(x*1.3,.24,.09,eye*1.5),
                              (x*1.4,tip,.041,eye*.36)],rgb('coal'),tube//2)
    return form.make('Chest')


def head():
    q=Ice()
    n=rim
    # Two narrow sectors widen towards the crown. Give the border
    # its own contour rather than quantising the feather patch by row.
    rings=[]
    for z,y,a,b in cast['hood']:
        spread=.038+.61*ramp(.1,.22,z)
        centre=pi*.5+.136-.17*ramp(.115,.21,z)
        arc=samples(0,centre-spread,n//6)[:-1]
        arc+=samples(centre-spread,centre+spread,n//6)[:-1]
        arc+=samples(centre+spread,pi,n//6)
        angles=arc+[tau-t for t in reversed(arc[1:-1])]
        rings.append([(a*sin(t),y-b*cos(t),z) for t in angles])
    q.loft(rings,'Plumage',rgb('coal'),cap=False,smooth=True)
    for i in range(len(q.sides)):
        row,col=divmod(i,n)
        if row>=3 and n//6<=col%(n//2)<n//3:
            q.labels[i]=('Plumage',rgb('white'),True)
    # White saddle across the crown. The dark patch immediately above
    # each eye stays separate from the sideways glint.
    q.poly(rings[-1],[range(n)],'Plumage',rgb('white'),True)
    for side in (-1,1):
        with q.at((side*.106,-.122,.11),side*radians(51)):
            q.oval('Plumage',(0,0,0),(eye*1.27,eye*.91,eye*1.36),rgb('indigo',1.45),tube)
            q.oval('Eye',(0,-eye*.46,0),(eye,eye*.89,eye),rgb('coal',.29),tube)
            q.oval('Eye',(-eye*.27,-eye*1.32,eye*.37),(eye*.225,)*3,rgb('white'),tube//2)
    # A flattened mandible, orange lower edge and dark culmen.
    profile=[(-.113,.089,.057,.047),(-.177,.081,.039,.034),(-.264,.074,.022,.024),
             (-.307,.063,.019,.019),(-.329,.057,.006,.008)]
    q2=Ice()
    q2.loft([[(rx*cos(i*tau/tube),y,z+rz*sin(i*tau/tube)) for i in range(tube)]
             for y,z,rx,rz in profile],'Bamboo',rgb('bill'),cap=False,smooth=True)
    for k in range(len(q2.sides)):
        if k%tube in (1,2,3,4) or k>=tube*(len(profile)-2):
            q2.labels[k]=('Bamboo',rgb('coal'),True)
    q2.poly([(profile[-1][2]*cos(i*tau/tube),profile[-1][0],
              profile[-1][1]+profile[-1][3]*sin(i*tau/tube)) for i in range(tube)],
            [range(tube)],'Bamboo',rgb('coal'))
    for k,face in enumerate(q2.sides):
        q.sides.append(tuple(x+len(q.verts) for x in face))
        q.labels.append(q2.labels[k])
    q.verts.extend(q2.verts)
    return q.make('Cap')


def fin(which):
    q=Ice()
    n=tube
    length=cast['flipper']
    path=[(0,0,.023,.06),(.22,.026,.027,.072),(.49,.058,.023,.065),
          (.8,.123,.016,.041),(.97,.166,.009,.019),(1,.18,.004,.005)]
    rings=[[(which*t*.081+width*cos(i*tau/n),y+depth*sin(i*tau/n),-t*length)
            for i in range(n)] for t,y,width,depth in reversed(path)]
    q.loft(rings,'Plumage',rgb('coal'),cap=False,smooth=True)
    for i in range(len(q.sides)):
        if i//n>0 and which*cos((i+.5)*tau/n)<-.38:
            q.labels[i]=('Plumage',rgb('white'),True)
    return q.make('Flipper'+str(which))


def feet():
    q=Ice()
    h=sole[2]
    q.oval('Bamboo',(0,0,0),(.039,.044,.052),rgb('flesh'))
    q.oval('Plumage',(0,.012,.049),(.053,.058,.084),rgb('coal'))
    web=[]
    for i in range(cast['claws']):
        x=(i-1)*.043
        y=-.12+abs(x)/2
        a=(x/2,0,0)
        b=(x,y,-h*.73)
        q.bar('Bamboo',a,b,eye,rgb('bill'),eye*.57,sides=tube//2)
        q.bar('Bamboo',b,(x*1.1,y-eye,-h*.91),eye*.58,rgb('indigo'),eye*.17,sides=tube//2)
        if i:
            web.append((x-.021,y+.031,-h*.72))
        web.append(b)
    q.poly([(0,0,0),*web],[(0,k,k+1) for k in range(1,len(web))],'Duck',rgb('flesh'))
    return q.make('Webs')


def island():
    q=Ice()
    rand=random.Random(seed)
    a,b=cast['radii']
    ring=samples(0,tau,rim)[:-1]
    def contour(u,z,relief):
        return [(a*cos(t)*u*(1+.065*sin(t*7)),b*sin(t)*u*(1+.05*cos(11*t)),
                 z+relief*sin(t*7)) for t in ring]
    q.loft([contour(u,z,r) for u,z,r in [(1.23,water-link,.12),(1.12,-link,.25),
            (1,-.39,.13),(.98,-.21,.07)]],'Andesite')
    q.loft([contour(1.,-.36,.1),contour(1.,-.17,.076),contour(.95,0,0)],'Firn',smooth=True)
    for i in range(cast['talus']):
        t=tau*i/cast['talus']
        x,y=a*cos(t),b*sin(t)
        h=rand.uniform(0,link)
        r=rand.uniform(.17,.31)
        q.spike('Andesite',(x,y,water-link),(r,r*2,link-water-h),
                rgb('white'),(cos(t)*r,sin(t)*r),i,n=tube//2)
    install(q,'Island-0',bench)


def build():
    island()
    templates=[('Bird',front(rim),(0,0,0)),('Look',head(),bone)]
    foot=feet()
    for side,key in [(-1,'L'),(1,'R')]:
        templates.append(('Wing'+key,fin(side),(side*w[0],*w[1:])))
        templates.append(('Foot'+key,foot,(side*sole[0],*sole[1:])))
    for i,(x,y,yaw,size,walk) in enumerate(cast['birds']):
        angle=radians(yaw)
        h=cast['height']*size
        origin=bench+Vector((x,y,0))
        for tag,key,local in templates:
            shift=Matrix.Rotation(angle,3,'Z')@Vector(local)
            place(key,tag+'-'+str(i),origin+h*shift,angle,(h,)*3)
