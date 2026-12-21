"""The ochre east pavilion, lantern-lit garden wall and far wings of the palace."""
from workshop import *

city=finish['city']
x0,y0,w,h,depth=city['portico']
low,top,r=city['order']
cornice=city['frieze']
bay=city['bay']
storey=city['storey']
ivory=c('white')
sand=c('putty')
stone=c('stone')
ochre=c('ochre')
bronze=c('roof')
forward=-pi/2


def ledge(q,x,v,z,span,scale=1):
    # Deep cornice with a sunken cyma and a luminous lip under the soffit.
    for key,off,d,height,tint in [('Stucco',-.34,.58,.52,ivory), ('Stone',0,.97,.21,sand),
            ('Pane',.15,.86,.08,c('cream',.39)),('Stucco',.31,1.29,.23,ivory)]:
        q.box(key,(x,v,z+off*scale),(span+scale*d,d*scale,height*scale),j,tint)


def column():
    q=Kit()
    stage=top-low
    q.box('Stucco',(0,0,r/5),(r*2.56,r*2.56,r*.4),j)
    q.lathe('Stucco',(0,0,0),[(r*.4,r*1.19),(r*.52,r*1.22),(r*.66,r*1.14),
            (r*.72,r*1.05),(r*.88,r*1.04),(r,r),(stage-r*1.52,r*.88),
            (stage-r*1.44,r),(stage-r*1.32,r),(stage-r*1.21,r*.92),
            (stage-r*.54,r*1.17),(stage-r*.46,r*1.34),(stage-r*.34,r*1.39)],ivory,tube*2)
    for i in range(tube*2):
        t=tau*i/(tube*2)
        v=Vector((cos(t),sin(t),0))
        q.bar('Stone',v*r*.98+Vector((0,0,r)),v*r*.861+Vector((0,0,stage-r*1.5)),
              r/16,sand,end=r/19,sides=5)
    for i in range(8):
        with q.at((0,0,stage-.84*r),yaw=i*tau/8):
            q.oval('Gilt',(0,-r,0),(.164,.082,.21),c('gold'))
            q.arch('Stucco',(0,-r*1.13,.1),.175,.09,.15,0,pi*1.6,8)
    q.box('Stucco',(0,0,stage-r*.17),(r*2.87,r*2.87,r*.34),j)
    q.make('Order')


def garland(q,key):
    # A centre rosette, two mirrored swags of laurel and their falls.
    for s in (-1,1):
        q.spline('Stucco',[(0,0,0),(s*.86,0,-1.36),(s*2.27,0,-1.9),
                           (s*3.21,0,-.32)],.109,ivory,n=8)
        for k in range(11):
            t=k/10
            with q.at((s*3.12*t,-.072,-.34-3*t*(1-t)),roll=s*(.68-1.6*t)):
                q.oval('Stucco',(0,0,0),(.28,.089,.11),sand,8)
        q.taper('Stucco',[(s*3.21,0,-.21,.092),(s*3.14,0,-1,.182),
                           (s*3.36,0,-1.42,.043)],ivory,n=8)
    q.arch('Gilt',(0,-.21,0),.37,.25,.125,steps=24)
    q.oval('Stucco',(0,-.162,0),(.27,.21,.27),ivory)
    return q.make(key)


def victory():
    # Two relief figures lift the central rosette above the arch.
    q=Kit()
    for hand in (-1,1):
        with q.at((hand*1.84,-.22,h-1.9),roll=hand*.54):
            q.oval('Stucco',(0,0,.47),(.42,.34,.72),ivory)
            q.oval('Stucco',(0,0,1.39),(.28,.3,.32),ivory)
            q.taper('Stone',[(0,0,.19,.36),(hand*.46,0,-.54,.48),
                    (hand*1.47,0,-1.02,.63),(hand*2.65,0,-1.22,.17)],ivory)
            for i in range(6):
                with q.at((hand*.66,.02,.72-i*.12),roll=hand*(1.09+.1*i)):
                    q.oval('Stucco',(0,0,.88),(.23,.19,1.74-i*.101),ivory,n=8)
            q.taper('Stucco',[(0,-.03,.74,.17),(-hand*.88,-.14,.33,.136),
                    (-hand*1.54,-.26,.65,.093)],ivory)
            for sign in (-1,1):
                q.bar('Stucco',(hand*2.16,0,-1.22+sign*.11),
                      (hand*2.93,-.05,-1.22+sign*.18),.13,ivory,.08)
        q.arch('Stucco',(hand*4.6,.46,h+2.56),.68,.47,.37,steps=tube*2)
    return q.make('Relief')


def portico():
    q=Kit()
    a=city['arch']
    spring=low+rail
    sides=w/2-a
    # A real barrel window with a coffered intrados looking into a dark courtyard.
    for side in (-1,1):
        x=side*(w/2-sides/2)
        q.box('Stucco',(x,depth/2,h/2),(sides,depth,h),0,ochre)
        q.box('Rose',(x,-1,low/2),(sides-1.48,3.6,low),j,c('porcelain'))
        q.box('Stucco',(x,-1,low-.34),(sides-1.28,4,.68),j)
        for i in range(6):
            q.box('Stone',(x,-2.84,(i+.43)*low/7),(sides-1.6,.08,low/7-.06),j,c('putty'))
        for u in samples(x-sides*.328,x+sides*.328,city['columns']-1):
            place('Order','Portico-'+str(side)+'-'+str(round(u*10)),(x0-1.7,y0-u,low))
            q.box('Pane',(u,-.108,(top+low)/2),(.37,.15,top-low-j),0,c('cream',.59))
        for u in samples(x-sides*.31,x+sides*.31,2):
            q.box('Glass',(u,-.036,2.4),(1,.142,1.7),0,c('window'))
        q.box('Stucco',(x,-1,top+.64),(sides-1,4,1.36),j,ochre)
        ledge(q,x,-2.82,top+1.12,sides-.42)
        for i in range(tube):
            q.box('Stucco',(x+(i-(tube-1)/2)*(sides-1)/tube,-3.27,top+.56),
                  (.31,.32,.36),0,ivory)
        q.box('Stucco',(side*(a+.23),-.14,spring/2),(.46,.38,spring),j,c('cream'))
        for z in (.46,spring):
            q.box('Stucco',(side*(a+.44),-.23,z),(.98,.69,.39),j)
        # Pilasters on the returns visible down the approach.
        for i in range(6):
            at=(.5+i)*depth/6
            q.box('Stucco',(side*w/2,at,h/2),(.43,1.11,h),j)
            q.box('Stucco',(side*(w/2+.1),at,low/2),(.69,1.57,low),j)
            q.box('Pane',(side*(w/2+.014),at+1.28,h/2),(.08,1.08,4),0,c('cream',.338))
    q.arch('Stucco',(0,depth/2+j,spring),a+.47,a,depth,0,pi,rim,ochre)
    # One face per voussoir between the curved reveal and the straight entablature.
    for i in range(rim):
        polygon=[]
        for u in (i+1,i):
            t=pi*u/rim
            polygon.append((a*cos(t),-.026,spring+a*sin(t)))
        polygon.extend([(x,-.026,h) for x,_,z in polygon[::-1]])
        q.poly(polygon,[(0,1,2,3)],'Stucco',ochre)
    for sz,d,pigment in [(1.07,.16,c('cream')),(.74,.23,ochre),(.28,.39,ivory)]:
        q.arch('Stucco',(0,-d,spring),a+sz,a+sz-.16,.22,0,pi,rim,pigment)
    for i in range(25):
        t=(i+.5)*pi/25
        with q.at(((a+.47)*cos(t),-.318,spring+(a+.47)*sin(t)),roll=-t):
            q.box('Stucco',(0,0,0),(.26,.27,.28),j,sand)
    for z in range(1,6):
        u=depth*z/7
        q.arch('Stone',(0,u,spring),a,a-.21,.26,0,pi,rim,c('putty',.63))
        q.arch('Pane',(0,u,spring),a-.21,a-.27,.14,0,pi,rim,c('gold'))
    q.box('Glass',(0,depth-.12,(spring+a)/2),(2*a,.16,spring+a),0,c('window',.24))
    q.box('Stucco',(0,depth/2+j,h),(w,depth,2),0,ochre)
    for x in samples(-a,a,tube):
        q.box('Stucco',(x,-.45,h+.39),(.37,.63,.51),j,ivory)
    ledge(q,0,-.19,h+1,w)
    q.box('Stucco',(0,depth/2,h+2.38),(w*.41,depth*.95,2),j,ochre)
    ledge(q,0,.41,h+3.36,w*.41)
    q.box('Metal',(0,depth/2,h+3.67),(w*.42,depth,.33),j,bronze)
    lantern=(0,depth*.33,h+3.87)
    q.lathe('Enamel',lantern,[(0,6.9),(.7,6.91),(1.01,6.32),(1.26,4.16),(2.29,2.1),(2.7,1)],
            bronze,rim)
    q.lathe('Gilt',lantern,[(2.1,2.46),(2.26,2.54),(2.67,1.83),(3.98,.44),(5,.15),(12,.07)])
    q.oval('Gilt',(0,lantern[1],h+16.07),(.25,)*3)
    q.bunting('Canvas',[(x,lantern[1]+.46*sin(x*2),h+15.7-.15*x) for x in samples(0,4,tube)],1.8,c('sky'))
    install(q,'Pavilion-0',(x0,y0,0),forward)
    swag=garland(Kit(),'Wreath')
    place(swag,'Frieze-0',(x0-.46,y0,h-.75),forward)
    place(victory(),'Relief-0',(x0,y0,0),forward)


def bay_panel(q,wall,lit,grand=False):
    w=city['bay']
    span,rise=city['window']
    height=storey
    q.box('Stucco',(0,1,height/2),(w,2,height),0,wall)
    q.box('Glass',(0,-.064,height/2),(span+.15,.128,rise+.14),0,c('window'))
    q.quad('Pane' if lit else 'Glass',(0,-.15,height/2),span-j,rise,c('sand',.66) if lit else c('window'))
    for s in (-1,1):
        q.box('Stucco',(s*(span/2+.079),-.169,height/2),(.16,.18,rise+.31),0,ivory)
    for x,z,b,d in [(0,0,.068,rise),(0,.61,span,.085),(0,-.25,span,.064)]:
        q.box('Stone',(x,-.183,height/2+z),(b,.046,d),0,c('ash'))
    for z,s,d in ((.91,.43,.18),(4.15,.38,.21),(4.32,.45,.12)):
        q.box('Stucco',(0,-s/2,z),(span+s,s,d),0,ivory)
    q.box('Stucco',(0,-.18,height-.3),(w,.38,.22),0,sand)
    if grand:
        q.bar('Stone',(-w/2,-.38,0),(-w/2,-.38,height),.292,ivory,sides=tube)
        q.box('Gilt',(-w/2,-.38,height-.37),(.76,.75,.37))
        q.arch('Stucco',(0,-.17,4.12),1.46,1.24,.52,pi/4,pi*3/4,tube,ivory)
    else:
        q.box('Stucco',(-w/2,-.14,height/2),(.42,.33,height),0,sand)


def wings():
    # Batch a row of bays to keep the long oblique sightline economical.
    for k,(x,a,n,paint) in enumerate(city['facades']):
        for i in range(0,n,3):
            count=min(n-i,3)
            key='Wing-'+paint+str(count)
            if key not in meshes:
                q=Kit()
                for u in range(count):
                    for level in range(3):
                        with q.at((-u*bay,0,level*storey)):
                            bay_panel(q,c(paint),(u+level*3+k)%4==1)
                q.box('Enamel',(-(count-1)*bay/2,.92,3*storey),(count*bay,3,.51),0,bronze)
                q.make(key)
            place(key,'Front-'+str(k)+'-'+str(i),(x,a+i*bay,0),forward)
    x,a,n=city['palace']
    q=Kit()
    q.transform=Matrix.Translation((-bridge['length'],0,0))
    for u in range(6):
        for level in range(4):
            with q.at((u*bay,0,level*storey)):
                bay_panel(q,c('mint'),(level*5+u)%4!=2,True)
        q.bar('Stone',(u*bay,0,4*storey),(u*bay,0,4*storey+2),.41,ivory,end=.16,sides=6)
        q.oval('Stone',(u*bay,0,4*storey+2.1),(.27,)*3,sand,n=6)
    q.box('Enamel',(bay*2.5,2,4*storey),(6*bay,6,.71),0,bronze)
    q.box('Pane',(bay*2.5,-.985,4*storey-.248),(6*bay,.13,.146),0,c('cream'))
    q.make('Palace')
    # Keep the root on the bank datum even for the opposite skyline.
    for i in range(n//6):
        place('Palace','Palace-'+str(i),(x+(i%3==1)*1.5,a+6*i*bay-bridge['length'],0),forward)


def build():
    column()
    portico()
    wings()
