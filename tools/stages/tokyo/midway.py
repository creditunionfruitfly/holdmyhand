"""Electric Rain cabinets with inset displays, service plates and controls."""
from shop import *

span=traps['caseSpan']
case=traps['caseDepth']
full=traps['caseRise']
half=span/2
u=span/16
lip=joint/2
rim=fit['drinks']
pod=fit['capsule']
pitch=cup/2
porcelain=tint('white',.87)
metal=tint('glass',.85)
black=tint('night',.6)
bulb=tint('cream',.86)
pairs=[('jade','gold'),('petal','aqua'),('blue','melon'),('lilac','lime')]


def grill(m,p,n,w):
    with m.at(p):
        m.box('Metal',(0,0,0),(w,joint,(n+2)*joint),tint=metal)
        for j in range(n):
            m.quad('Glass',(0,-joint,joint*(j-(n-1)/2)),w-post,lip)


def sides(m,skin,index):
    # The side panels remain visible across all three positions of a fall.
    for s in (-1,1):
        with m.at((s*half,0,full/2),s*pi/2):
            m.ad(index,(0,-lip,0),case-u*2)
            for j in (-1,1):
                m.led((0,-lip,j*half),case-u*3,skin,post)
                grill(m,(0,-lip,j*half+j*u*2),7,case*.6)
    m.box('Metal',(0,0,u/2),(span-u,case-u,u),joint,black)
    with m.at((0,case/2,full/2),pi):
        m.quad('Cabinet',(0,-joint,0),span-u,full-4*u,cover(skin,.43))
        for s in (-1,1):
            grill(m,(0,-post,s*(half+u*2)),9,span-u*4)


def dispenser(m,c,variant=0):
    n=fit['vendor']
    m.box('Cabinet',(0,u,full/2),(span,case-2*u,full),post,cover(c))
    sides(m,c,1)
    y=-case/2
    with m.at((0,y,0)):
        # Light well and three lit racks. The raised buttons, bottles,
        # ticket and coin return stay between the door and the rear pivot.
        for s in (-1,1):
            m.box('Cabinet',(s*7*u,u,full/2),(u*2,u*2,full),post,cover(c,.9))
            m.led((s*7*u,-lip,full/2),joint,'cream',full-2*u)
        m.box('Cabinet',(0,u,6*u),(14*u,u*2,11*u),joint,cover(c))
        m.box('Cabinet',(0,u,27*u),(14*u,u*2,2*u),joint,cover(c))
        m.quad('Office',(0,u*2-joint,19*u),u*12,15*u,cover('aqua',.47))
        for i in range(3):
            z=full/2+4*i*u
            m.box('Metal',(0,u,z-u/2),(12*u,u*2,u),joint,metal)
            m.led((0,-lip,z-lip),12*u,'white',lip)
            for j in range(n):
                x=(j-(n-1)/2)*2*u
                c1=spark[(i*n+j+variant)%len(spark)]
                m.led((x,-lip,z-u/2),u,'jade' if j!=n-1 else 'ruby')
                with m.at((x,u,z)):
                    if (i+variant)%2:
                        m.revolve((0,0,0),[(rim*.9,0),(rim,joint),(rim,2*u),
                                  (rim/2,2*u+post),(rim/2,2*u+u*.7)],'Cabinet',c1,8)
                        m.revolve((0,0,u*2.6),[(rim*.6,0),(rim*.6,joint)],'Metal',bulb,8)
                    else:
                        m.revolve((0,0,0),[(rim*.85,0),(rim,joint),(rim,2*u),
                                  (rim*.88,2*u+lip)],'Cabinet',c1,8)
                        m.revolve((0,0,2*u),[(rim,0),(rim,joint)],'Metal',metal,8)
                    m.revolve((0,0,u),[(rim+lip/2,-post),(rim+lip/2,post)],
                              'Office',bulb,8,False)
                    m.button((0,-rim-lip/2,u),joint,c1,'Cabinet',lip,6)
        m.tag('ソーダ',(-u*3,-joint,8*u),u*2,bulb,'Office')
        with m.at((u*3,0,u*8)):
            m.box('Metal',(0,0,0),(u*4,post,u*5),joint,metal)
            m.quad('Glass',(0,-post,u),u*3,u)
            m.led((0,-post-lip,u),u*2,'jade')
            m.button((-u,-post,-u),u/2,'gold','Cabinet')
            m.led((u/2,-post,-u),u,'cream',joint)
        m.box('Cabinet',(0,0,u*3),(10*u,post,2*u),joint,black)
        m.quad('Metal',(0,-post,u*3),9*u,u,metal)
        m.led((0,-post-lip,u*3+u/2),9*u,'aqua')
        m.led((0,-post-lip,25*u),11*u,'white',joint)
        grill(m,(0,-joint,u),5,10*u)


def fish_game(m,variant):
    # An original chase on the curved monitor. Combine neighbouring
    # pixels on each scan line to keep the fins intact from a distance.
    c,d=pairs[variant%len(pairs)]
    sprite=['   ++      ','+ .****.   ','++***..*.  ','+****.o**++','++***..*.  ',
            '+ .****.   ','   ++      ']
    px=u*.6
    if variant%2: sprite[0],sprite[-1]='  +++      ','     ++    '
    for j,row in enumerate(sprite):
        start=0
        for end in range(1,len(row)+1):
            if end<len(row) and row[start]==row[end]: continue
            char=row[start]
            if char!=' ':
                x=((start+end)/2-len(row)/2)*px-u
                ink={'*':c,'+':d,'.':'white','o':'night'}[char]
                m.quad('Ray',(x,-lip,(3-j)*px),(end-start)*px,px,cover(ink))
            start=end
    for j in range(3):
        m.led(((j-1)*u*4,-lip,u*3),u*3,c if j<2 else d)
        m.button(((j+3)*u,-lip,(j%2-.5)*u),joint,d,'Tube',lip,6)
        m.led((u*3-j*3*u,-lip,-u*3),u*2,d)


def game(m,c,variant=0):
    _,accent=pairs[variant%len(pairs)]
    # The tilt screen and deck sit inside the measured fall envelope.
    m.box('Cabinet',(0,1.5*u,full/2),(span,case-3*u,full),post,cover(c))
    sides(m,accent,0)
    with m.at((0,-case/2,0)):
        m.box('Cabinet',(0,u*2,7*u),(span-u,u*3,13*u),post,cover(c,.54))
        m.ad(11,(-u*2,u/2-lip,8*u),u*7)
        m.box('Metal',(u*4,u/2,8*u),(u*3,post,u*5),joint,metal)
        for i in (-1,1):
            m.led((u*(4+i*.5),u/2-post,u*9),joint,'gold',u)
            m.button((u*(4+i*.5),u/2-post,7*u),post,'ruby','Office')
        m.box('Cabinet',(0,u*1.5,26*u),(span,u*3,4*u),post,cover(c))
        m.ad(0,(-5*u,-joint,26*u),3*u)
        m.tag('ゲーム',(u,-joint,26*u),3*u,bulb)
        for i in (-1,1):
            m.box('Metal',(i*7*u,u*2,19*u),(u*2,u*3,11*u),post,black)
            m.led((i*7*u,u/2-lip,19*u),joint,accent,9*u)
        with m.at((0,u*2,19.5*u),pitch=-pi/20):
            m.box('Cabinet',(0,0,0),(12*u,u,9*u),joint,black)
            m.quad('Office',(0,-u/2-lip,0),11*u,8*u,cover(c,.16))
            with m.at((0,-u/2-lip,0)):
                fish_game(m,variant)
        m.box('Metal',(0,2*u,14*u),(span,4*u,u*1.5),post,metal)
        m.led((0,-joint,14*u),span-2*u,accent,post)
        for i in (-1,1):
            x=i*5*u
            m.bar('Metal',(x,u*.74,14*u),(x,u*.74,16*u),joint,metal,sides=6)
            m.oval('Cabinet',(x,u*.74,16*u),(u*.63,)*3,tint('ruby'),10,6)
            for j in (0,1,2):
                m.revolve((x+(j-1)*u-i*2*u,u*.67,u*14.7),
                          [(post,0),(post,joint)],'Ray',spark[j],8)
        # Safety stripes turn upwards when the machine falls. The
        # underside repeats them where the approaching runner can see.
        for j in range(-2,3):
            x=j*3*u
            m.led((x,u/2-lip,2*u),2*u,'gold',u)
            with m.at((x,0,0),pitch=pi/2):
                m.led((0,-lip,-u*2),2*u,'gold',u)


def capsule(m,where,c):
    with m.at(where,m.rng.random()*pi,m.rng.uniform(-1,1),m.rng.uniform(-1,1)):
        for s,mat,col in [(-1,'Cabinet',c),(1,'Office',cover('white',.48))]:
            m.revolve((0,0,0),[(pod*.42,s*pod*.9),(pod*.83,s*pod*.56),(pod,0)][::(-s)],
                      mat,col,8)
        m.revolve((0,0,0),[(pod+lip/2,-lip/2),(pod+lip/2,lip/2)],'Cabinet',black,6,False)


def crank(m,col,icon):
    # A turn handle in a stepped bezel, arrow above the rim, coin
    # slot and a curved door. Only the bottom of the hopper is opaque.
    h=unit/2
    m.box('Cabinet',(0,0,u*6),(unit-joint,unit,12*u),post,cover(col))
    with m.at((0,-h,0)):
        m.box('Cabinet',(0,0,unit/2),(unit-post,post,unit-joint),joint,porcelain)
        m.arch('Metal',(0,-post,3*u),cup,cup-post,post,steps=16,tint=metal)
        m.button((0,-post,3*u),cup-post,black,'Glass',lip)
        with m.at((0,-pitch,3*u),roll=pi*(2+icon%4)/10):
            m.box('Cabinet',(0,0,0),(cup+post,pitch,u),joint,cover(col))
        m.arch('Ray',(0,-post,3*u),cup+post,cup+joint,joint,pi/4,pi,9,cover(col))
        m.led((cup,-post,5*u),joint,'steel',u)
        m.quad('Glass',(0,-post,u),unit*.5,u)
        m.led((0,-post-lip,u),cup,'gold')
        m.ad(icon,(0,-lip,10*u),unit-post,u*4)
        m.box('Metal',(0,-post,7*u),(unit-post,post,u*2),joint,black)
        for i in range(5):
            capsule(m,((i-2)*gutter,-post*2,7*u),spark[(icon+i)%8])
        m.led((0,-u*1.25,6*u),unit-joint,'cream')
        m.led((0,-lip,12*u-joint),unit-post,col)


def toys(m):
    for i in range(-3,4):
        x=i*(unit+post)
        with m.at((x,-cup,gutter),yaw=0):
            for k in range(2):
                with m.at((0,0,k*12*u)):
                    crank(m,spark[(i+2*k+1)%8],(i*5+k+7)%16)
            if i%2==0:
                # A larger openable sample on the top shelf.
                m.revolve((0,0,24*u),[(cup,0),(gutter,post)],'Metal',metal,8)
                m.oval('Office',(0,0,24*u+cup),(cup,)*3,cover('cream',.56))
                m.revolve((0,0,24*u+cup),[(cup+lip,-joint),(cup+lip,joint)],'Cabinet',m.key,8)
    for s in (-1,1):
        m.lightbox((s*(wall-shelf),0,clearance-shelf),unit,unit,11)
    m.box('Glass',(0,0,clearance-shelf),(unit*3,cup,unit),post)
    m.tag('カプセル',(0,-cup/2-joint,clearance-shelf),shelf,bulb)


def row(m,drink):
    for i in range(4):
        x=(i-1.5)*(span+u)
        c=spark[(i*3+m.slot)%8]
        with m.at((x,-cup if i%2 else 0,gutter)):
            if drink:
                dispenser(m,c,i)
            else:
                game(m,c,i)
                m.revolve((0,-case,0),[(cup,0),(cup,post),(post,post),(post,seat-cup),
                          (cup,seat-cup)],'Metal',metal,8)
                m.revolve((0,-case,seat-cup),[(cup,0),(shelf/2,post),(shelf/2,gutter)],
                          'Cabinet',c)
        m.lightbox((x,-post,clearance-shelf),shelf*2,shelf,[1,9,14,1][i] if drink else [5,0,7,13][i])
    for i in (-1,1):
        m.box('Ray',(0,-cup,clearance-shelf+i*(cup+u*2)),(wall*2-u,post,post),tint=m.stripe)


def furnish(m):
    assert m.id in ('Play','Toys','Fizz')
    m.soffit()
    m.canopy()
    m.fascia()
    if m.id=='Toys':
        toys(m)
    else:
        row(m,m.id=='Fizz')
    for i in (-1,1):
        m.box('Office',(i*(wall-gutter),-cup,ledge),(joint,shelf,ledge*2),tint=m.key)
        m.box('Ray',(i*(wall-gutter),-shelf,ledge),(joint,post,ledge*2),tint=m.stripe)
