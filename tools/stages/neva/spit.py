"""The long view beyond the western truss, all in an oblique profile."""
from workshop import *

city=finish['city']
span=bridge['length']
bank=city['bank']
upper=water+bank
x0,y0,r=city['island']
chalk=c('putty')
cream=c('cream')
slate=c('roof')


def exchange():
    x,y,n,h=city['exchange']
    q=Kit()
    span=(n+1)*city['bay']
    for k in range(6):
        q.box('Rose',(0,h/2,(k+.5)/2),(span+7-k,2*h+7-k,.5),0,chalk)
    for hand in (-1,1):
        for u in samples((span-city['bay'])/2,0,n)[:-1:2]:
            q.bar('Stucco',(hand*u,-h/2,3),(hand*u,-h/2,h),1.02,cream,.83)
            q.box('Stucco',(hand*u,-h/2,h),(2.31,2.31,1.1))
        for v in samples(-h/2,h*1.5,n)[1:]:
            q.bar('Stucco',(hand*(span-city['bay'])/2,v,3),(hand*(span-city['bay'])/2,v,h),1.02,cream,.83)
    q.box('Stucco',(0,h/2,h/2),(span-9,h*1.56,h),0,c('sand'))
    q.box('Stucco',(0,h/2,h+1),(span+.53,h*2+.26,2))
    for z in (h+.15,h+2.38):
        q.box('Pane',(0,-h/2-.34,z),(span+1,2.74,.31),0,cream)
    # Sculptured pediment and roof ridge.
    for u in (-1,1):
        q.beam('Stucco',(u*span/2,-h/2-1,h+2),(0,-h/2-1,h+8),.74,1.7)
        q.poly([(0,-h/2,h+8),(u*span/2,-h/2,h+2),(u*span/2,1.5*h,h+2),(0,1.5*h,h+8)],
               [(0,1,2,3) if u>0 else (0,3,2,1)],'Metal',slate)
        for i in range(3):
            q.oval('Metal',(u*(2+2*i),-h/2,h+8.5-i),(.94,1.4,2.48-.46*i),slate,n=8)
    q.poly([(-span/2,-h/2,h+2),(span/2,-h/2,h+2),(0,-h/2,h+8)],
           [(0,1,2)],'Stucco',c('sand'))
    install(q,'Exchange-0',(x,y,upper),pi/2.8)


def prows():
    q=Kit()
    m=city['red']
    for w,z,d in [(11,.34,.68),(10,1,1),(8,3.72,4.47),(8.6,6,.54)]:
        q.box('Stone',(0,0,z),(w,w,d),.12,chalk)
    q.lathe('Stucco',(0,0,0),[(6,3.16),(6.8,3.21),(7,2.89),(.77*m,2.08),(.8*m,2.34)],
            c('carmine'),n=tube*2)
    # Eight copper ships' prows, staggered at right angles.
    for level in range(4):
        for hand in (0,pi):
            with q.at((0,0,6+5*level),yaw=level*pi/2+hand):
                for offset,width in [(.25,1),(1.3,1.37),(1.6,1.67)]:
                    q.oval('Metal',(0,-3.27,offset),(width,2.65,.64),c('rail'),n=8)
                q.taper('Metal',[(0,-4.89,1,.81),(0,-6.01,2,.51),(0,-6.44,3,.34),
                        (0,-6.17,3.58,.19)],slate,n=8)
                q.oval('Gilt',(0,-6.16,3.56),(.29,)*3,cream,n=6)
    for t in (0,pi):
        with q.at((0,0,0),yaw=t):
            q.oval('Stone',(1,-5,1.31),(3.71,1.46,.79),cream,n=8)
            q.oval('Stone',(-1,-4.87,2.83),(1.27,1.52,2.03),cream,n=8)
            q.oval('Stone',(-1,-5,4.83),(.74,)*3,cream,n=8)
    q.box('Metal',(0,0,.81*m),(7.5,7.5,.91),.13,slate)
    q.lathe('Metal',(0,0,0),[(.81*m,2.34),(.89*m,1.18),(.94*m,.74),
            (.98*m,1.94),(m,1.82)],slate,n=tube)
    q.box('Gilt',(0,0,.82*m),(7.63,7.63,.11))
    q.make('Rostrum')
    for i,(x,y) in enumerate(city['spires']):
        place('Rostrum','Rostrum-'+str(i),(x,min(y,end),upper),pi/4)
        # Align the second centre with the curved tip in a distant instance.
        if y>end:
            obj=bpy.data.objects['Rostrum-'+str(i)]
            obj.location.y=y0
            obj.data=obj.data.copy()
            obj.data.transform(Matrix.Translation((sin(pi/4)*(y-y0),cos(pi/4)*(y-y0),0)))


def tip():
    q=Kit()
    # Follow the nose of the Spit in three descending tiers.
    for i in range(3):
        with q.at((-r/2,0,i*bank/3)):
            q.lathe('Rose',(0,0,0),[(0,r+i*-2),(bank/3,r+i*-2)],chalk,n=rim)
    q.box('Stone',(-span,0,bank/2-j),(2*span-r,span,bank),0,c('stone'))
    for k in range(tube*2):
        a=(k/tube-1)*pi
        x,y=(r-6)*cos(a)-r/2,(r-6)*sin(a)
        q.bar('Metal',(x,y,bank),(x,y,bank+4),.23,slate,sides=5)
        q.oval('Lamp',(x,y,bank+4),(.36,.36,.47),cream,n=6)
    # The university waterfront recedes left, closing the open horizon.
    with q.at((-r/2,-span,0),yaw=pi/2):
        q.box('Rose',(0,r,bank/2-j),(span*2,r*2,bank),0,c('stone'))
        for i in range(-7,4):
            x=(i+.5)*span/7
            h=bank*(4+i%3)
            q.box('Stucco',(x,r/2,h/2),(span/7,r,h),0,c('sand' if i%2 else 'stone'))
            q.box('Metal',(x,r/2,h),(span/7,r+2,bank/2),0,slate)
            for u in range(6):
                v=x+(u-2.5)*span/42
                q.box('Pane',(v,-.23,h*.71),(2,.54,3),0,cream)
                q.box('Lamp',(v,-.15,bank*1.27),(1,.54,1),0,c('gold'))
    install(q,'Landing-0',(x0,y0,water))


def needle():
    x,y,h=city['needle']
    q=Kit()
    with q.at((0,y-y0,0)):
        for w,z,top,t in [(34,0,.18*h,chalk),(23,.18*h,.31*h,cream),
                          (15,.31*h,.42*h,c('sand'))]:
            q.box('Stucco',(0,0,(z+top)/2),(w,w,top-z),0,t)
            q.box('Stone',(0,0,top),(w+3,w+3,1.45),0,cream)
            for u in (-1,1):
                q.box('Glass',(u*w/4,-w/2,(top+z)/2),(w/5,1,(top-z)*.72),0,c('window'))
        q.lathe('Gilt',(0,0,0),[(h*.42,8),(.51*h,4),(.55*h,5),(.6*h,2),(h,.41)])
        q.oval('Gilt',(0,0,h),(1.34,1.27,1.63),n=6)
        q.box('Rose',(0,0,3*bank),(span*4,span,bank*6),0,c('stone'))
        for k in range(-tube,tube):
            a=(k+.5)*span/6
            m=bank*(3+(k*19%6))
            q.box('Stucco',(a,0,m/2),(span/6,span/2,m),0,c('sand',.53+.32*(k%2)))
            for j in range(5):
                q.oval('Lime',(a+j*7,-span/2,bank*5+(k*j%7)),
                       (11,11,8+k*j%4),c('white',.48+.067*j),n=6)
                q.box('Lamp',(a+j*7,-span/2-bank,3*bank),(1.16,1,1.31),0,c('gold'))
    install(q,'Skyline-0',(x,y0,water))


def build():
    tip()
    exchange()
    prows()
    needle()
