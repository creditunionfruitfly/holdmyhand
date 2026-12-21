"""Original window dressings. Reuse the trays, not the entire facade."""
from veranda import *

work=height+lip/2
counter=fig['apron']/2-lip
fac=finish['stalls']
jar=fac['radius']
cap=jar*2


def bottle(m,x,y,z,h,paint,neck=True):
    n=solid['shaftSides']//2
    # Shoulder, neck, label and rolled top catch the edge of the strip light.
    def band(steps,key,tint):
        m.loft([[(x+jar*r*cos(a),y+jar*r*sin(a),z+h*u) for a in line(0,tau,n)[:-1]]
              for u,r in steps],key,tint,cap=False,smooth=True)
    shoulder=.63 if neck else .82
    band([(0,.88),(.1,1),(shoulder,1),(.83,.44 if neck else .87),(1,.4 if neck else .85)],'Glass',c(paint))
    band([(.19,1.03),(.51,1.03)],'Enamel',c('shell',.88))
    m.bar('Metal',(x,y,z+h*.91),(x,y,z+h),jar*(.48 if neck else .9),brass,sides=n)


def stock(m,k):
    # Bottle groupings leave gaps for menu panels or ceramic bowls.
    rng=random.Random(seed+k)
    for row in range(2):
        z=work+row*rail/2
        for g,paint in enumerate(fac['stock'][k]):
            x=(g-2)*wide/6
            if (g+row+k)%5==0:
                nested(m,x,depth-lip*2,z,paint)
                continue
            for t in range(-1,2):
                bottle(m,x+t*cap*1.44,depth-lip*(2+(t%2)/2),z,
                       jar*rng.uniform(4,7),paint,(g+row)%2==1)


def nested(m,x,y,z,tone):
    for i in range(4):
        low=z+i*jar*.55
        m.bar('Enamel',(x,y,low),(x,y,low+cap),cap,c(tone if i%2 else 'snow'),cap*1.5,8)


def fruit(m,x,y,z,tone):
    h=jar*1.13
    m.oval('Enamel',(x,y,z),(jar,jar,h),c(tone),7,4)
    m.poly([(x-jar/6,y,z+h),(x+jar,y-jar/3,z+h*1.42),(x+jar,y+jar/3,z+h*1.2)],
           [(0,1,2)],'Palm',c('fern'))


def crate(m,x,y,z,tone):
    w,d=cap*5,cap*3
    m.box('Timber',(x,y,z+jar),(w,d,cap),tint=c('sunset'))
    for sign in [-1,1]:
        m.box('Enamel',(x+sign*w/2,y,z+cap),(2*j,d,2*cap),tint=c('lemon'))
        for q in range(2):
            m.box('Timber',(x,y+sign*d/2,z+cap*(q+.5)),(w,j,jar),tint=c('shell'))
    for q in [-1,0,1]:
        for t in [-1,0,1]:
            fruit(m,x+t*cap*1.14,y+q*cap*.86,z+jar*3,tone if q else 'mango')
    for side in [-1,1]:
        fruit(m,x+side*jar,y,z+jar*4.4,tone)


def ice(m,x):
    # Folded paper cones with wafer stripes and a sugar bowl.
    for q,colour in enumerate(('blush','mint','lemon')):
        u=x+(q-1)*cap*2
        upper=work+cap*(2+q/4)
        m.bar('Canvas',(u,counter,work),(u,counter,upper),j,c('sunset'),jar*1.3,12)
        m.oval('Enamel',(u,counter,upper+jar*.5),(jar*1.47,)*3,c(colour),16,10)
        cherry=upper+jar*2.12
        m.oval('Enamel',(u,counter,cherry),(jar*.47,)*3,c('punch'),10,6)
        m.pipe('Palm',[(u,counter,cherry),(u+jar/4,counter,cherry+jar*.74),
                       (u+jar/2,counter,cherry+jar)],j/3,c('fern'),n=4)
        for i,a in enumerate(line(0,tau,solid['shaftSides'])[:-1]):
            m.oval('Enamel',(u+jar*1.21*cos(a),counter+jar*1.21*sin(a),upper+jar*.24),
                   (jar*.4,jar*.4,jar*(.52+.18*(i%3))),c(colour),7,4)
        for z in (upper-j,upper-3*j):
            m.bar('Canvas',(u,counter,z),(u,counter,z+j),jar*1.32,c('shell'),sides=12)
        m.bar('Metal',(u,counter-jar,work),(u,counter-jar,upper-cap),j,c('trim'),sides=6)
        with m.at((u,counter,upper-cap),pitch=pi/2):
            m.arch('Metal',(0,0,0),jar+j,jar,j*2,steps=12,tint=brass)
    m.box('Timber',(x,counter,work+j),(cap*6,cap*2,2*j),tint=c('rust'))


def machine(m,x):
    # Slatted espresso machine, two groups, sight glasses and handles.
    h=rail/2
    m.box('Enamel',(x,counter,work+h/2),(rail*.79,lip*4,h),lip/2,c('punch'))
    m.box('Metal',(x,counter-lip*2,work+h*.35),(rail*.66,j,lip*3),tint=c('indigo'))
    m.box('Metal',(x,counter-lip*2,work+h*.7),(rail*.84,lip,lip),2*j,c('trim'))
    m.box('Metal',(x,counter-lip*2,work+j*2),(rail*.84,lip*3,4*j),tint=c('trim'))
    for q in [-1,1]:
        u=x+q*lip*1.75
        m.dial(u,counter-lip*2,work+h*.88,jar,'shell','denim')
        m.bar('Metal',(u,counter-lip*2,work+h*.57),(u+q*jar,counter-lip*4,work+h*.52),
              2*j,c('bark'),sides=6)
        nested(m,u,counter,work+h,'shell')
    for t in range(9):
        m.quad('Enamel',(x+(t-4)*jar,counter-lip*2-j,work+h/3),j,lip*2,c('smoke'))


def board(m,x,y,z,tone,trim,big=False):
    # Convex rails and a curved stringer, with an upturned nose. Use
    # the same deck profiles in the shop and the water rescue stands.
    h=fac['board'] if big else rail
    with m.at((x,y,z),pi/6 if big else -pi/8,0,-pi/12 if big else -pi/15):
        rows=[]
        spline=[]
        for t in line(0,1,solid['shaftSides']):
            r=h*(.12*sin(pi*t)**.42+.006+.058*(1-t)**7)
            off=h*.055*t**6
            rows.append([(r*cos(u),off+h*.021*sin(u),t*h)
                         for u in line(0,tau,8)[:-1]])
            spline.append((0,off-h*.021-j,t*h))
        m.loft(rows,'Enamel',c(tone),smooth=True)
        m.pipe('Enamel',spline,j*.85,c(trim),n=4)
        for t in (.2,.27):
            m.quad('Enamel',(0,-h*.021-j,t*h),h*.22,h*.038,c(trim))


def chalk(m,hue,k):
    # Printed menu on an easel. Short and long rules mark prices.
    with m.at((wide*.33,counter,work),-pi/9,-pi/16):
        w,h=lip*6,lip*7
        m.box('Timber',(0,0,h/2),(w,lip,h),tint=c('sunset'))
        m.quad('Enamel',(0,-lip/2-j,h/2),w-4*j,h-4*j,c('indigo'))
        m.sign(fig['displays'][k],(0,-lip,h*.79),lip*.79,hue)
        for r in range(5):
            z=h*(.2+r/10)
            m.quad('Enamel',(-lip*.55,-lip/2-2*j,z),lip*(2.26+.5*(r%3)),j,c('shell'))
            m.quad('Enamel',(lip*1.62,-lip/2-2*j,z),lip*.58,j,c(hue))


def show(k):
    m=Deco()
    stock(m,k)
    chalk(m,'seafoam' if k%2 else 'lemon',k)
    if k==0:
        machine(m,-rail*.65)
        nested(m,lip*3,counter,work,'lagoon')
    if k==1:
        for i,tone in enumerate(('punch','mint','lemon')):
            board(m,lip*4-i*lip*4,counter,work,tone,'shell')
    if k==2:
        ice(m,-rail*.77)
        ice(m,0)
        nested(m,lip*6,counter,work,'punch')
    if k==3:
        for i,tone in enumerate(('lemon','lime','coral')):
            crate(m,(i-1)*lip*6-lip*3,counter,work,tone)
    return m.make('Trade'+str(k))


def displays():
    products=[show(k) for k in range(len(fac['stock']))]
    for i,(k,back) in enumerate(zip(solid['hotels'],solid['setback'],strict=True)):
        y=floor+chunk*(2*i+1)
        for n in (-2,-1,1,2):
            kind=(k+(n in (-1,2)))%len(products)
            place(products[kind],'Counter-'+str(i)+'-'+str(n),
                  (-solid['front']-back,y+n*rise,lip),pi/2)
