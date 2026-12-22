"""Profile and face. Paired cupped ears, cheek bar, dark nose and cornea."""
from pelage import *

brow,r,canal,snout=hop['face']


def portrait(f):
    # Turn forward along Y from the occiput to the pad of the nose.
    n=f.n*2
    skull=[(.257,1.377,.024,.036),(.275,1.389,.053,.062),(.302,1.393,.08,.087),
           (.334,1.392,.091,.095),(.36,1.392,.098,.102),(.39,1.391,.094,.1),
           (.414,1.387,.084,.092),(.438,1.383,.073,.087),(.456,1.374,.064,.076),
           (.478,1.366,.056,.063),(.514,1.345,.049,.052),(.549,1.334,.054,.043),
           (.566,1.329,.046,.036),(.58,1.33,.033,.022)]
    rings=[[V((x*cos(tau*i/n),y,z-d*sin(tau*i/n))) for i in range(n)] for y,z,x,d in skull]
    def tone(i,k,p):
        plane=sin(tau*k/n)
        tea=f.dark.lerp(f.gold,clip(.41+.68*plane))
        cream=clip((plane-.38)*2.5)
        # Pale cheek, then a short dark stroke from the corner of the jaw.
        y,z=p.y,p.z
        cheek=clip((y-.344)/.064)*clip((.543-y)/.08)
        stripe=1.367-(y-.4)*.38
        mask=clip(1-abs(z-stripe)/(brow*1.21))*cheek
        band=clip(1-abs(z-stripe+brow*1.6)/brow)*cheek
        shade=clip(1-(((y-.422)/.066)**2+((z-1.411)/.052)**2))**.7
        bridge=clip((y-.456)/.123)*clip(.5-plane)
        base=tea.lerp(f.light,cream).lerp(white,mask).lerp(mink,band*.94)
        return base.lerp(mink,clip(shade*.93+bridge*.76))
    f.skin(rings,lambda i:interp('Neck','Head',min(1,.79+i/6)),tone)
    with f.bind('Head'):
        f.oval('Fur',(0,.523,1.304),(.039,.056,.026),f.light,n=f.n)
        f.oval('Snout',(0,.571,1.344),(snout*.76,snout*.4,snout*.43),black,n=f.n)
        f.bar('Snout',(0,.583,1.339),(0,.582,1.315),j*.19,black,sides=6)
        f.oval('Snout',(0,.55,1.312),(.043,.031,j*.41),mink,n=f.n)
        for side,_ in sides:
            f.oval('Fur',(side*.021,.553,1.323),(.026,.024,.017),f.light*.78,n=f.n)
            f.oval('Snout',(side*.028,.584,1.346),(.011,.0068,.006),black*.12,n=10,m=6)
            f.oval('Glint',(side*.024,.586,1.356),(.007,.003,.002),ink['slate'],n=8,m=4)
            eye=V((side*.06,.415,1.407))
            with f.at(eye,yaw=-side*pi/3,roll=side*.14):
                f.oval('Fur',(0,0,0),(r*1.5,r*.78,r*1.16),mink,n=f.n)
                f.oval('Eye',(0,r*.51,0),(r*.98,r*.54,r*.81),black*.24,n=f.n)
                f.oval('Eye',(0,r*.83,0),(r*.73,r*.3,r*.68),mink*.95,n=f.n)
                f.oval('Eye',(0,r*1.04,0),(r*.49,r*.16,r*.53),black*.03,n=f.n)
                f.oval('Glint',(-side*r/4,r*1.19,r*.21),(r*.147,r*.046,r*.127),white,n=8,m=6)
                f.oval('Glint',(side*r/3,r*1.12,-r*.23),(r*.047,r*.032,r*.046),ink['glint'],n=6,m=4)
                for hand in [-1,1]:
                    top=hand>0
                    path=[(r*1.08*cos(i*pi/8),r*.56,r*hand*.8*sin(i*pi/8)) for i in range(9)]
                    f.pipe('Snout',path,j*(.42 if top else .28),black,n=5)
                f.oval('Fur',(0,r*.04,r*1.01),(r*1.36,r*.42,brow*.45),f.dark*.76,n=f.n)
            if not f.actor.k:
                for i in range(5):
                    p=V((side*.044,.531+i*.006,1.331-i*.003))
                    f.bar('Fur',p,p+V((side*.043,.036,.009-i*.006)),j/26,mink,j/52,4)
    for side,s in sides:
        ear=point('ear',side)
        tip=point('tip',side)+V((side*canal*.72,0,-canal*.15))
        with f.bind('Ear'+s):
            # A recessed open cup with a cream helical rim. Rotate the
            # hollow slightly outwards so the ear reads in profile.
            v=(tip-ear).normalized()
            axial=V((side*.26,1,0)).normalized()
            across=axial.cross(v).normalized()
            facing=v.cross(across).normalized()
            points=[]
            shades=[]
            m=f.n//2
            for i in range(m+1):
                u=i/m
                p=ear.lerp(tip,u)
                width=canal*(.72*(1-u)+.81*sin(pi*u)+.04)
                for k in range(m+1):
                    t=2*k/m-1
                    points.append(p+across*t*width+facing*(t*t-.38)*width*.64)
                    edge=clip((abs(t)-.59)*3)
                    shades.append(rgb(mink.lerp(V(ink['blush']),.39*u).lerp(f.light,edge)))
            faces=[(i,i+1,i+m+2,i+m+1) for i in range(len(points)-m-1) if (i+1)%(m+1)]
            f.poly(points,[q[::-1] for q in faces],'Inner',lambda i:shades[i],True)
            shell=[p-facing*j*(.29+sin(pi*(k%(m+1))/m)) for k,p in enumerate(points)]
            f.poly(shell,faces,'Fur',lambda k:rgb(f.gold.lerp(mink,(k//(m+1))/m)),True)
            for edge in (0,m):
                path=[points[i*(m+1)+edge] for i in range(m+1)]
                f.pipe('Fur',path,j*.36,f.light,n=5)
                if not f.actor.k:
                    for i,p in enumerate(path[1:-1]):
                        f.bar('Fur',p,p+v*j+facing*(j/2)*(i%3),j*.09,white,j*.02,4)
