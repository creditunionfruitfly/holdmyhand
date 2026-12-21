"""The noodle bar and the coffee window share a counter and a wet threshold."""
from shop import *

porcelain=tint('white',.86)
timber=tint('rust',.62)
brass=tint('gold',.58)
sauce=tint('melon',.38)
stone=tint('glass',.7)
pitch=cup/2
table=ledge+gutter
back=depth-shelf
front_edge=-shelf
lip=joint/2


def lantern(m,x,z,r,paper,mark):
    where=(x,-reach+cup,z)
    profile=[(.59,-1.5),(.9,-1.15),(1,-.7),(1,.7),(.9,1.15),(.59,1.5)]
    m.revolve(where,[(r*a,r*b) for a,b in profile],'Ray',paper)
    with m.at(where):
        m.revolve((0,0,0),[(r*.61,-1.63*r),(r*.61,1.63*r)],'Cabinet',m.dark)
        m.bar('Metal',(0,0,r*1.5),(0,0,clearance-z+cup),joint,m.dark,sides=6)
        for j in range(-3,4):
            z=j*r/3
            u=r*(1 if abs(j)<3 else .94)+lip
            m.revolve((0,0,z),[(u,-lip),(u,lip)],'Jacket',cover(m.frame,.35),closed=False)
        for j in range(4):
            with m.at((0,0,0),j*pi/2):
                m.button((0,-r,0),r*.72,m.dark,'Jacket',lip)
                m.tag(mark,(0,-r-joint,0),r*1.16,'cream','Office')


def noren(m):
    rod=wall-unit
    m.bar('Metal',(-wall,0,clearance),(wall,0,clearance),post,timber)
    w=rod/3
    h=shelf+cup
    for i in range(6):
        x=(i-2.5)*w
        with m.at((x,0,clearance)):
            pts=[]
            for j in range(5):
                s=w*(j/4-.5)
                dy=(j%2)*post
                pts.extend([(s,-dy,0),(s,-pitch-dy,h*(-1+m.rng.uniform(-.07,.07)))])
            m.poly(pts,[(j,j+1,j+3,j+2) for j in range(0,8,2)],'Fabric',m.key,True)
            m.quad('Cabinet',(0,-pitch-post,-h+post),w-post,lip,m.lamp)
            m.tag('月ラーメン月'[i],(0,-pitch-post,-h/2),shelf,'cream','Office')


def place_setting(m,soup):
    r=cup
    m.box('Cabinet',(0,0,lip),(shelf+gutter,shelf,joint),tint=m.dark)
    if soup:
        m.revolve((0,0,joint),[(r/3,0),(.78*r,r*.36),(r,r*.85),(r*.92,r*.9),
                  (r*.8,r/2)],'Cabinet',porcelain)
        m.revolve((0,0,.79*r),[(r*.88,0),(r*.88,lip)],'Cabinet',sauce)
        m.revolve((0,0,.62*r),[(r*.89,0),(r*.96,post)],'Jacket','ruby',closed=False)
        # Spirals of noodle, the cut egg, greens and bamboo rests.
        for k in range(3):
            t=tau*k/3
            x,y=post*cos(t),post*sin(t)
            corners=[(x+r*.4*cos(a),y+r*.4*sin(a),.86*r+lip*sin(a*2+t))
                     for a in [i*tau/9 for i in range(10)]]
            m.pipe('Cabinet',corners,lip,m.lamp,4)
        for s in (-1,1):
            x=s*r*.41
            m.oval('Cabinet',(x,.37*r,.92*r),(post,post,post),tint('jade',.68),6,4)
            m.bar('Jacket',(r,-r+s*lip,post),(-r/2,-r+s*joint,post),
                  lip,brass,lip/2,sides=5)
        m.oval('Cabinet',(r*.36,-post,r),(r/3,pitch*.56,post),porcelain,8,4)
        m.oval('Cabinet',(r*.36,-post,r+joint),(post*.72,)*3,tint('gold'),6,4)
    else:
        m.revolve((0,0,joint),[(pitch,0),(r*.8,joint),(r*.75,post)],'Cabinet',porcelain)
        m.revolve((0,0,post),[(post,0),(pitch,post),(pitch,r*.7)],'Cabinet',porcelain)
        m.revolve((0,0,r*.83),[(pitch-joint,0),(pitch-lip,lip)],'Cabinet',timber)
        m.arch('Cabinet',(pitch,0,r*.55),post+joint,post,lip,-pi/2,pi/2,6,porcelain)
        m.bar('Metal',(-r,0,joint),(-r,-r,joint),lip,porcelain,sides=4)
        m.oval('Metal',(-r,post,joint),(joint,post,lip),stone,6,4)


def counter(m,soup):
    m.box('Cabinet',(0,cup,table/2),(wall*2-post,shelf*2,table),post,timber)
    m.slats(front_edge+gutter,table/2,(wall-cup)*2,ledge-cup,radial*3,brass)
    m.box('Cabinet',(0,0,table-post),(2*wall,shelf*2,2*post),post,cover('gold',.66))
    m.box('Ray',(0,front_edge+joint,table-gutter),(wall*2-cup,post,post),tint=m.lamp)
    m.bar('Metal',(-wall,front_edge,shelf),(wall,front_edge,shelf),post,brass)
    for i in range(-3,4):
        x=unit*i
        y=front_edge-unit+cup
        m.revolve((x,y,gutter),[(shelf/2,0),(shelf/2,post),(post,pitch),
                  (post,seat-gutter),(cup,seat-gutter+joint)],'Metal',stone,8)
        m.revolve((x,y,seat),[(cup,0),(shelf/2,post),(shelf/2,pitch),(cup,gutter)],
                  'Cabinet',cover('ruby',.58) if soup else cover('jade',.4))
        if not soup and i==3: continue
        if i%2==0:
            with m.at((x,-cup,table),m.rng.uniform(-.18,.18)):
                place_setting(m,soup)
        elif soup:
            m.revolve((x,0,table),[(pitch,0),(pitch,cup)],'Cabinet',stone,8)
            for j in range(6):
                m.bar('Jacket',(x,0,table+post),(x+sin(j)*pitch,cos(j)*pitch,table+cup*2),
                      lip,brass,sides=4)
            for j,c in enumerate(['melon','gold']):
                m.revolve((x+(j+1)*gutter,0,table),[(post,0),(post,gutter),(joint,cup)],
                          'Cabinet',c,6)
    m.box('Tile',(0,back,table/2),(wall*2,2*shelf,table),tint=stone)
    m.box('Metal',(0,back,table),(wall*2,2*shelf,post),tint=porcelain)
    m.led((0,back-shelf-joint,table),wall*2,m.lamp)


def hob(m,x):
    with m.at((x,back-cup,table+joint)):
        m.box('Glass',(0,0,post),(unit,shelf,post))
        m.revolve((0,0,post),[(cup,0),(cup,post)],'Ray','blue')
        m.revolve((0,0,pitch),[(cup,0),(cup+post,post),(cup+post,shelf),
                  (cup,shelf+joint)],'Metal',stone)
        m.revolve((0,0,pitch+shelf),[(cup+post,0),(pitch,post),(post,post),
                  (post,pitch)],'Metal',porcelain)
        for s in (-1,1):
            m.box('Cabinet',(s*(cup+pitch),0,shelf),(cup,pitch,post),lip,m.dark)
    for i in range(3):
        u=x+(i-1)*cup
        m.button((u,back-shelf,ledge),post,m.dark,'Metal',post,6)
        m.led((u,back-shelf-post-joint,ledge),lip,'ruby',post)


def tickets(m):
    # An order window with shuffle keys, a posted menu and a return slot.
    x=wall-shelf
    with m.at((x,front_edge,gutter)):
        m.box('Cabinet',(0,0,ledge),(unit,shelf,ledge*2),post,stone)
        m.lightbox((0,-shelf/2,ledge*2-shelf),unit-cup,shelf,12)
        for i in range(4):
            for j in range(4):
                m.quad('Office',((i-1.5)*gutter,-shelf/2-joint,ledge+pitch*(j+1)),
                       gutter-joint,pitch-lip,m.key if i==j else m.lamp)
        m.box('Glass',(0,-shelf/2,seat),(unit-cup,gutter,cup))
        m.led((0,-shelf/2-pitch,seat),shelf,'jade')


def espresso(m):
    w=2*unit
    with m.at((-unit,back-cup,table)):
        m.box('Metal',(0,0,cup),(w,shelf,cup),joint,stone)
        m.box('Cabinet',(0,cup,shelf),(w,cup,shelf),tint=m.dark)
        m.box('Cabinet',(0,-post,shelf+cup),(w,shelf+cup,cup+pitch),post,m.key)
        m.led((0,-(shelf+cup)/2-post-joint,shelf+cup-post),w-cup,'white',lip)
        for i in (-1,0,1):
            x=i*shelf
            with m.at((x,-cup,cup+pitch)):
                m.revolve((0,0,cup),[(pitch,0),(pitch+joint,post),
                          (pitch+joint,gutter)],'Metal',stone,8)
                m.bar('Cabinet',(0,0,cup),(pitch,-shelf,cup),joint,m.dark,sides=6)
            for j in (-1,0,1):
                m.button((x+j*pitch,-(shelf+cup)/2-post,shelf+cup+post),joint,m.dark,'Glass')
            for j in range(3):
                m.revolve((x+j*gutter-gutter,0,shelf+cup+pitch*1.5),[(pitch,0),(post,cup)],'Cabinet','cream',6)
        for s in (-1,1):
            m.pipe('Metal',[(s*w/2,-cup,shelf),(s*(w/2+pitch),-shelf,shelf),
                            (s*(w/2+pitch),-shelf,cup)],joint,stone,6)
    # Chrome grinder and its bean hopper.
    m.box('Metal',(unit,back-cup,table+shelf/2),(cup,cup,shelf),joint,stone)
    m.revolve((unit,back-cup,table+shelf),[(post,0),(cup,gutter),(cup,shelf),
              (pitch,shelf+lip)],'Cabinet',timber)
    m.box('Cabinet',(unit,back-cup,table+2*shelf),(shelf,cup*2,post),joint,m.dark)


def pastry(m):
    # Two levels of crescent rolls, enamel handles and a striped shade.
    with m.at((wall-unit,-shelf,table)):
        for j in range(3):
            z=j*(cup+pitch)
            m.box('Metal',(0,0,z),(unit*2,shelf,post),joint,stone)
            m.led((0,-shelf/2-lip,z),unit*2,'cream',post)
            if j==2: break
            for k in range(5):
                with m.at(((k-2)*gutter*2,0,z+pitch),m.rng.random()*.5):
                    for i in range(-2,3):
                        m.oval('Cabinet',(i*post,i*i*-lip,0),
                               (post*1.5,pitch-joint*abs(i),pitch*.8-lip*abs(i)),
                               tint('gold',.71 if i%2 else .53),6,4)
        for s in (-1,1):
            m.box('Metal',(s*(unit-joint),0,pitch*3),(post,shelf,pitch*6),tint=stone)
            m.bar('Metal',(s*unit,-cup,0),(s*unit,-cup,pitch*6),joint,brass,sides=6)


def prep(m,soup):
    # Back-lit tile splashback, order rail and a pair of high service shelves.
    m.quad('Office',(0,depth-gutter,table+unit),2*wall,2*unit,cover(m.lamp,.275))
    for j in range(1,5):
        m.quad('Metal',(0,depth-gutter-joint,table+unit*j/2),2*wall,lip,stone)
    for j in range(-radial,radial+1):
        m.quad('Metal',(j*(2*gutter),depth-gutter-post,table+unit),lip,2*unit,stone)
    for i in (-1,1):
        # Pyramids of cups at each side leave a window over the range.
        x=i*(wall-shelf-cup)
        m.box('Metal',(x,back,table+seat),(unit,shelf,post),tint=brass)
        m.box('Ray',(x,back-shelf/2,table+seat-post),(unit,post,post),tint=m.lamp)
        for j in range(3):
            for k in range(3-j):
                m.revolve((x+(k-1+j/2)*cup,back,table+seat+joint+j*cup),
                          [(pitch,0),(pitch-joint,cup)],'Cabinet',porcelain,8)
    for i in (-1,1):
        with m.at((i*(wall-cup),depth/2,table+shelf),-i*pi/2):
            m.box('Metal',(0,0,0),(unit*3,cup*2,post),tint=brass)
            for j in range(9):
                h=cup+pitch*(1+m.rng.randrange(3))
                x=(j-4)*(cup+pitch)
                m.revolve((x,0,joint),[(pitch,0),(pitch,h),(post,h+post),(post,h+gutter)],
                          'Cabinet',cover(['jade','rust','gold','blue'][j%4],.42),6)
                m.quad('Office',(x,-pitch,h/2),gutter,gutter,cover(m.lamp,.4))
                m.revolve((x,0,joint+h+gutter),[(post,0),(post,joint)],'Metal',brass,6)
            m.led((0,0,unit),unit*3,m.lamp,post)
    if soup:
        m.box('Metal',(0,back,table+seat+gutter),(step/2,unit,cup),post,stone)
        return
    for i in (-1,0,1):
        x=i*unit*2
        m.bar('Metal',(x,-cup,clearance),(x,-cup,clearance-shelf),joint,m.dark,sides=5)
        m.revolve((x,-cup,clearance-shelf),[(cup,-gutter),(post,0)],'Metal',brass)
        m.oval('Ray',(x,-cup,clearance-shelf-gutter),(pitch,)*3,m.lamp,8,4)


def furnish(m):
    soup=m.id=='Noodles'
    assert soup or m.id=='Roast'
    m.soffit()
    m.canopy()
    m.fascia()
    counter(m,soup)
    prep(m,soup)
    if soup:
        noren(m)
        tickets(m)
        for i in (-1,0,1): hob(m,i*unit)
    else:
        espresso(m)
        pastry(m)
    for s in (-1,1):
        lantern(m,s*(wall-shelf),clearance-shelf,shelf/2,'melon' if soup else 'cream','月' if soup else '星')
        with m.at((s*(wall-unit),back,table+joint)):
            for i in range(5):
                m.revolve((0,0,i*post),[(pitch,0),(cup,pitch),(cup-joint,pitch)],
                          'Cabinet',porcelain,8)
            m.lightbox((0,-cup,unit*2),unit,unit,1 if s<0 else m.icon)
    for i in range(-4,5):
        x=i*(shelf-joint)
        m.box('Cabinet',(x,back,clearance-shelf),(shelf-post,post,unit+post),tint=m.lamp)
        word=('ソーダ','ラーメン' if soup else 'カフェ','月','雨','星')[i%5]
        m.tag(word,(x,back-post,clearance-shelf),cup,timber,'Cabinet',True)
        m.led((x,back-post,clearance-unit),cup,'ruby',post)
    m.box('Ray',(0,back,clearance+gutter),(wall+unit,cup,post),tint=m.lamp)
