"""The long view beyond the western truss, all in an oblique profile."""
from workshop import *
import fortress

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


def north_bank(q):
    # Return west along the Little Neva. Carry the granite steps onto
    # the tangent instead of exposing a square, unlit end to the water.
    low=r/2
    rear=low-2*span
    end=span/2
    shore=[(-low,r),(-r,r*1.39),(-2*r,end),(rear,end)]
    shape=[(rear,-end),(-low,-end)]+shore
    q.loft([[(x,y,z) for x,y in shape] for z in (0,bank-j)],'Rose',chalk)
    rng=random.Random(seed+int(r))
    for (x,y),(u,v) in zip(shore,shore[1:]):
        a,b=Vector((x,y,bank)),Vector((u,v,bank))
        normal=Vector((v-y,x-u,0)).normalized()
        def at(p,z,offset):
            return a.lerp(b,p)+Vector((0,0,z))+offset*normal
        q.beam('Stone',at(0,0,0),at(1,0,0),bank/4,bank/4,chalk)
        q.beam('Pane',at(0,-bank/4,0),at(1,-bank/4,0),bank/8,bank/6,c('sand',.44))
        count=round((a-b).length/(bank*4))
        for i in range(count):
            t=(i+.5)/count
            q.bar('Metal',at(t,0,-bank/3),at(t,bank,-bank/3),.23,slate,sides=5)
            q.oval('Lamp',at(t,bank,-bank/3),(.36,.36,.47),cream,n=6)
            if u<=-2*r:
                h=rng.uniform(bank,3*bank)
                q.oval('Lime',at(t,h/2,-bank*4),(bank*3,bank*2,h),c('porcelain',.68),n=6)


def tip():
    q=Kit()
    # Follow the nose of the Spit in three descending tiers.
    for i in range(3):
        with q.at((-r/2,0,i*bank/3)):
            q.lathe('Rose',(0,0,0),[(0,r+i*-2),(bank/3,r+i*-2)],chalk,n=rim)
    north_bank(q)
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
            h=bank*fortress.rhythm[i]+bank
            q.box('Stucco',(x,r/2,h/2),(span/7,r,h),0,c('sand' if i%2 else 'stone'))
            q.box('Metal',(x,r/2,h),(span/7,r+2,bank/2),0,slate)
            q.box('Stone',(x,-.5,h-bank/3),(span/7,1,bank/5),0,chalk)
            q.box('Stone',(x,-.5,bank),(span/7,1,bank/5),0,cream)
            for u in range(6):
                v=x+(u-2.5)*span/42
                for k,d in enumerate((h*.44,h*.73)):
                    y=-.31
                    level=fortress.shade[(i+u*3+k)%len(fortress.shade)]
                    q.quad('Pane',(v,y,d),2,3,c('cream',level))
                    q.quad('Metal',(v,y-.05,d),.16,3,slate)
                q.oval('Lamp',(v,-1,bank*1.27),(.4,.49,.47),c('gold'),n=6)
    install(q,'Landing-0',(x0,y0,water))


def build():
    tip()
    exchange()
    prows()
    fortress.build()
