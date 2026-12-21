"""Small, reefed sailboats beyond the two powerboat approaches."""
from deco import *
from launch import sheets

chart=finish['sailing']
length=marine['length']
span=marine['beam']/2
board=chart['freeboard']
hub=-span/2
sides=chart['cloth']
mast=chart['mast']
boom=chart['boom']


def keel(m,tone):
    # Rounded midsection and a narrow stern. Keep the cockpit above
    # the moving surface even when the keel is at its fullest roll.
    stations=solid['shaftSides']
    port=[]
    for u in line(0,1,stations):
        beam=(1-(2*u-1)**2)*(span-lip-rail/8)
        beam+=lip+u*rail/4
        y=length*(u-.5)
        z=board*(1+(1-u)**4/2+u**6/4)
        port.append([(0,y,-board),(beam/2,y,-board/2),(beam,y,z/2),
                     (beam,y,z-lip),(beam,y,z),(0,y,z+j)])
    for sign in (-1,1):
        for i,tint in enumerate(('denim','snow',tone,'indigo','shell')):
            rows=[[(sign*x,y,z) for x,y,z in strip[i:i+2]] for strip in port]
            sheets(m,rows,'Enamel',tint,sign<0)
    for side,row in [(-1,port[0]),(1,port[-1])]:
        pts=row+[(-x,y,z) for x,y,z in row[-2:0:-1]]
        m.poly(pts,[range(len(pts)) if side<0 else range(len(pts)-1,-1,-1)],
               'Enamel',c('shell'))
    m.slab('Enamel',(0,0,board),(span+rail,span*2,rail/2),rail/2,c('snow'),3)
    m.slab('Glass',(0,0,board+rail/4),(span+rail-lip,span*2-lip,lip*2),rail/2,c('denim'),3)
    m.slab('Enamel',(0,0,board+rail/3),(span+rail,span*2,lip),rail/2,c('shell'),3)
    m.slab('Glass',(0,span+rail/2,board+lip),(span,rail,lip),lip,c('indigo'),2)
    for side in (-1,1):
        bar=[]
        for p in port[1:-1:2]:
            foot=Vector(p[4])
            foot.x*=side
            tip=foot+Vector((0,0,rail/2))
            m.bar('Metal',foot,tip,j*2,c('trim'),sides=4)
            bar.append(tip)
        m.pipe('Metal',bar,j,c('trim'),n=4)
        m.bar('Metal',(0,hub,mast),bar[len(bar)//2],j,c('indigo'),sides=4)
        x=side*span/2
        m.bar('Metal',(x,hub,mast/2),(0,hub,mast/2),j*2,c('trim'),sides=4)


def panel(m,key,sign):
    # Cut each panel on a separate curved chord. Leave air between
    # the luffs where the mainsail and the smaller jib overlap.
    high=mast*(1-chart['reef']) if sign>0 else mast/2
    high+=board+rail
    low=board+rail
    chord=boom if sign>0 else span*2
    def point(u,v):
        taper=1-v*(1-lip)
        camber=chart['belly']*sin(pi*u)*sin(pi*v)
        drift=chart['reef']*chord*u*taper
        return (-drift-camber,hub+sign*(lip+chord*u*taper),low+v*(high-low))
    for k in range(sides):
        tone=key if k==sides-1 else ('shell' if sign<0 else 'snow')
        rows=[[point(t,v) for v in (k/sides,(k+1)/sides)] for t in line(0,1,sides)]
        sheets(m,rows,'Canvas',tone,sign<0)
        if k in (0,sides//2):
            m.pipe('Ribbon',[row[0] for row in rows],2*j,c(key),n=4)
    m.bar('Metal',(0,hub,low),point(1,0),3*j,c('trim'),sides=6)
    m.bar('Metal',(0,hub,mast),point(0,1),j,c('trim'),sides=4)
    m.bar('Metal',(0,hub,mast),(0,sign*(length/2-lip),board),j,c('smoke'),sides=4)
    for v in line(0,1,sides):
        p=point(0,v)
        m.bar('Metal',(0,hub,p[2]),p,j*2,c('trim'),sides=4)
    m.bar('Metal',point(1,0),(0,sign*(length/2-lip),board),j*2,c('shell'),sides=4)


def fleet():
    models=[]
    for i,tone in enumerate(chart['headers']):
        m=Deco()
        keel(m,tone)
        m.bar('Metal',(0,hub,board),(0,hub,mast),lip/2,c('trim'),sides=6)
        m.bar('Enamel',(0,hub,mast-rail/2),(0,hub,mast),lip,c(tone),sides=6)
        for sign in (-1,1):
            panel(m,tone,sign)
        models.append(m.make('Sloop'+str(i)))
    for i,(x,y,a,index) in enumerate(chart['anchorage']):
        assert x>solid['ocean']+length
        assert y+length/2<solid['reach']
        place(models[index],'Reef-'+str(i),(x,y,finish['look']['waterLine']),radians(a))
