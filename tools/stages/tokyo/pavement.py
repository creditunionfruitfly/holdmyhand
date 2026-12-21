"""Delivery bikes and a different silhouette under each shop sign."""
from shop import *
from showcase import bunch

setup=finish['pavement']
r=setup['tyre']
ax=setup['axle']/2
saddle=setup['rear']
rack=setup['stand']
pitch=cup/2
trim=joint/2
rubber=tint('night',.45)
alloy=tint('glass',.96)
shine=tint('white',.85)
orange=tint('melon',.86)


def wheels(m,bike):
    rad=r if bike else r*2/3
    t=post if bike else pitch
    for i in (-1,1):
        point=(i*ax,0,rad)
        with m.at(point):
            # A crown, sidewall and tyre bead on both rims.
            with m.at((0,0,0),pitch=pi/2):
                m.revolve((0,0,0),[(rad-t,-t),(rad-trim,-t*.65),(rad,t*.5),
                          (rad-t,t),(rad-t,-t)],'Cabinet',rubber,radial*2,False)
            m.arch('Metal',(0,0,0),rad-t,rad-t-joint,2*t,steps=radial*2,tint=alloy)
            if bike:
                for k in range(radial):
                    a=k*tau/radial
                    m.bar('Metal',(0,t*(-1)**k,0),((rad-t)*cos(a),0,(rad-t)*sin(a)),trim/2,alloy,sides=3)
            else:
                m.bar('Metal',(0,-t,0),(0,t,0),rad-t,alloy)
                for side in (-1,1):
                    for k in range(6):
                        a=k*tau/6
                        at=(gutter*cos(a),t*side,gutter*sin(a))
                        m.oval('Glass',at,(post,joint,post),rubber,6,4)
            m.bar('Metal',(0,-t*2,0),(0,t*2,0),t,shine,sides=8)
            m.arch('Cabinet',(0,0,0),rad+post+joint,rad+post,3*t,pi/9,pi*.9,
                   steps=radial,tint=alloy if bike else m.key)


def stand(m):
    m.pipe('Metal',[(-post,0,r),(-cup,-gutter,0),(-cup-post,-gutter,0)],joint,alloy,5)


def basket(m):
    # A rolled, open mesh basket on an angled stay.
    for j in (0,1,2):
        z=j*gutter
        x,y=cup+j*joint,r/2
        p=[(a*x,b*y,z) for a,b in [(-1,1),(-1,-1),(1,-1),(1,1),(-1,1)]]
        m.pipe('Metal',p,trim,alloy,4)
    for j in range(-3,4):
        for s in (-1,1):
            m.bar('Metal',(j*cup/3,s*r/2,0),(j*(cup+post)/3,s*r/2,gutter*2),trim,alloy,sides=4)
            if abs(j)!=3:
                m.bar('Metal',(s*cup,j*r/6,0),(s*(cup+post),j*r/6,gutter*2),trim,alloy,sides=4)
    m.box('Metal',(0,0,0),(2*cup,r,joint),tint=alloy)
    m.box('Cabinet',(0,0,gutter),(cup,r-pitch,gutter*2),joint,m.stripe)
    m.arch('Metal',(0,0,2*gutter),pitch,pitch-trim,trim,0,pi,8,alloy)


def bicycle(m):
    wheels(m,True)
    rear=(-ax,0,r)
    crank=(-pitch,0,r)
    stem=(r,0,r+saddle)
    postTop=(-cup,0,r+saddle)
    bars=(r+pitch,0,ledge)
    m.pipe('Cabinet',[rear,crank,(post,0,r+pitch),stem,bars],post,m.key,8)
    m.bar('Cabinet',crank,postTop,post,m.key,sides=8)
    m.pipe('Cabinet',[(-gutter,0,r+cup),(pitch,0,r+cup),(r,0,r+saddle-pitch)],joint,m.key,8)
    m.bar('Metal',postTop,(-cup,0,r+saddle+gutter),post,alloy,sides=8)
    m.oval('Cabinet',(-cup,0,r+saddle+gutter),(cup,gutter,post*1.5),rubber)
    m.bar('Metal',bars,(r+pitch,0,ledge+gutter),joint,alloy,sides=8)
    for i in (-1,1):
        y=i*pitch
        m.pipe('Cabinet',[(ax,y,r),(ax-pitch,y,r+cup),stem],joint,m.key,6)
        m.pipe('Cabinet',[postTop,(-ax,y,r),crank],joint,m.key,6)
        m.pipe('Metal',[(r+pitch,0,ledge+gutter),(r+pitch,3*y,ledge+gutter),
                        (r,4*y,ledge+gutter)],joint,alloy,6)
        m.bar('Cabinet',(r,4*y,ledge+gutter),(r-gutter,5*y,ledge+gutter),post,rubber,sides=6)
        m.bar('Metal',(crank[0],y,r),(crank[0]+i*cup,y,r),joint,alloy,sides=6)
        m.box('Cabinet',(crank[0]+i*cup,y*2,r),(pitch,cup,post),trim,rubber)
        m.bar('Metal',(-ax,y,r),(-ax,y,r*2+pitch),trim,alloy,sides=4)
        m.bar('Metal',(ax,y,r),(ax,y,r*2+gutter),trim,alloy,sides=4)
    m.box('Metal',(-ax,0,r*2+pitch),(r,2*cup,post),joint,alloy)
    m.oval('Ray',(-ax-r/2,0,r*2+pitch),(post,pitch,post),tint('ruby'),8,4)
    m.arch('Metal',(-pitch,-pitch,r),gutter,gutter-post,joint,steps=16,tint=alloy)
    m.pipe('Metal',[(-pitch,-pitch,r-gutter),(-ax,-pitch,r-post),
                    (-ax,-pitch,r+post),(-pitch,-pitch,r+gutter)],trim,rubber,5)
    with m.at((ax+post,0,r*2+gutter)):
        basket(m)
    m.bar('Metal',(ax,0,r*2),(ax+cup,0,r*2),joint,alloy,sides=6)
    m.oval('Ray',(ax+cup,0,r*2),(post,pitch,pitch),shine,8,4)
    stand(m)


def motor(m):
    wheels(m,False)
    stand(m)
    # Deep-drawn valances, skirt and a separate sprung saddle.
    for side in (-1,1):
        m.oval('Cabinet',(-ax+pitch,side*cup,r+pitch),(r,cup,r*.52),m.key)
        m.oval('Office',(-ax+pitch,side*(2*cup),r+pitch),(cup,trim,post),m.lamp,8,4)
        m.bar('Metal',(ax,side*gutter,r*2/3),(r,side*gutter,seat),post,alloy,sides=8)
        for i in range(3):
            m.box('Metal',(-ax+post*i,side*(cup+pitch),r+cup),(joint,post,cup),tint=alloy)
    m.box('Cabinet',(-r,0,r+shelf/2),(saddle,r,r),pitch,m.key)
    m.oval('Cabinet',(-r,0,seat),(r,r*.6,gutter),rubber)
    m.box('Cabinet',(0,0,r),(saddle*2,r,pitch),post,m.key)
    m.box('Metal',(0,0,r+post),(r+pitch,r,post),post,alloy)
    with m.at((r,0,seat),roll=-pi/16):
        m.box('Cabinet',(0,0,0),(gutter,saddle,seat+cup),pitch,m.key)
        m.box('Cabinet',(0,0,r),(cup,r+pitch,cup),post,m.key)
        with m.at((pitch,0,r),yaw=pi/2):
            m.button((0,0,0),gutter,'glass','Metal',pitch)
            m.button((0,-pitch,0),gutter-joint,'cream','Ray',trim)
        for i in (-1,1):
            m.bar('Metal',(0,0,r),(0,i*r,r),post,alloy,sides=8)
            m.bar('Cabinet',(0,i*cup,r),(0,i*r,r),post+trim,rubber,sides=8)
            m.bar('Metal',(0,i*cup,r),(0,i*r,r+cup*2),joint,alloy,sides=6)
            m.oval('Metal',(0,i*r,r+cup*2),(post,gutter,pitch),alloy,8,4)
            m.oval('Ray',(pitch,i*cup,r),(post,post,post),tint('gold'),8,4)
    # Insulated box and rear reflector.
    m.box('Metal',(-ax-gutter,0,seat),(saddle,r,post),tint=alloy)
    for side in (-1,1):
        m.pipe('Metal',[(-ax+saddle/2,cup*side,r+post),(-ax-gutter,cup*side,seat),
                        (-ax-cup*2,cup*side,seat)],joint,alloy,6)
    m.box('Cabinet',(-ax-cup*2,0,r+cup),(cup,r,post*3),joint,rubber)
    m.box('Metal',(-ax-cup*2,0,seat-pitch),(post,r,cup),joint,alloy)
    m.bar('Metal',(-ax-gutter,0,r+pitch),(-ax-cup*2,0,seat),post,rubber,sides=6)
    with m.at((-ax-cup,0,r+pitch),yaw=-pi/2):
        m.quad('Office',(0,-gutter,0),cup,pitch,shine)
    m.box('Cabinet',(-ax-gutter,0,seat+r/2),(saddle,saddle,r),post,m.stripe)
    m.box('Cabinet',(-ax-gutter,0,seat+r),(saddle+joint,saddle+joint,pitch),post,m.key)
    m.ad(12,(-ax-gutter,-saddle/2-joint,seat+r/2),cup*2)
    m.oval('Ray',(-ax-r+joint,0,r+cup),(post,cup,post),tint('ruby'),8,4)


def sandwich(m):
    for side in (-1,1):
        with m.at((0,0,ledge),yaw=0 if side<0 else pi,pitch=-pi/12):
            for i in (-1,1):
                m.box('Metal',(i*unit/2,0,-ledge/2),(post,post,ledge+pitch),tint=alloy)
            m.box('Cabinet',(0,0,-saddle),(unit,post,seat),joint,m.frame)
            m.ad(m.icon,(0,-post,-r),saddle,saddle)
            for i in (-1,0,1):
                m.led((0,-post,-seat-i*pitch),unit/(2 if not i else 1.5),m.lamp)
    m.bar('Metal',(-rack/2,0,ledge),(rack/2,0,ledge),post,alloy,sides=6)
    for i in (-1,1):
        m.bar('Metal',(i*unit/2,-cup,ledge/2),(i*unit/2,cup,ledge/2),trim,alloy,sides=5)


def cones(m):
    for i in (-1,1):
        with m.at((i*r,0,0),yaw=i*pi/12):
            m.box('Cabinet',(0,0,post),(r,r,pitch),joint,rubber)
            m.revolve((0,0,pitch),[(cup,0),(cup,post),(post,seat),(post-joint,seat)],
                      'Cabinet',orange)
            for j in (2,4):
                z=j*gutter
                width=cup-z/seat*(cup-post)+joint
                m.revolve((0,0,z+pitch),[(width,0),(width-joint,pitch)],'Office',shine,8,False)


def crate(m):
    for k in (-1,1):
        with m.at((k*r,0,0)):
            m.box('Cabinet',(0,0,cup),(unit,unit,cup*2),joint,m.frame)
            for j in (1,2):
                m.led((0,-unit/2-joint,j*gutter),unit-cup,m.stripe)
            with m.at((0,0,cup*2)):
                bunch(m,'petal' if k<0 else 'gold',6)


templates=dict(bike=bicycle,scooter=motor,cone=cones,menu=sandwich,bunch=crate)


def street():
    cache={}
    for row,side in enumerate([-1,1]):
        for i,(shop,kind) in enumerate(zip(fit['street'][row],setup['parking'][row],strict=True)):
            if kind=='gap': continue
            profile=shop if kind=='menu' else (row+1 if kind in ('bike','scooter') else 0)
            key='Kerb-'+kind+'-'+str(profile)
            if key not in cache:
                m=Bay(profile)
                templates[kind](m)
                assert max(abs(p.x) for p in m.verts)<bay/4
                assert min(p.z for p in m.verts)>-gutter/2
                cache[key]=m.make(key)
            station=solid['ground']+(i+.5)*bay
            angle=-side*pi/2
            x=setup['park']
            if kind in ('bunch','menu'):
                x=setup['sign']
                if kind=='menu':
                    angle=side*pi/12
                    station+=bay/2-unit
                else: station-=saddle
            if kind=='bike' and (i+row)%2: angle+=pi
            obj=place(key,key+'-'+str(side)+'-'+str(i),(side*x,station,gutter),angle)
            turn=obj.rotation_euler.to_matrix()
            assert min(abs(side*x+(turn@v.co).x) for v in obj.data.vertices)>walk
