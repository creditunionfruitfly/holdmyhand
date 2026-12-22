"""June audience. Reuse the original commuter portraits with new tailoring and poses."""
from workshop import *
from types import SimpleNamespace
import sys

sys.path.append(str(Path(__file__).resolve().parents[1]/'tokyo'))
from faces import Costume,skull,eyes,lips,glasses,style
from pedals import hip,neck,top,arm,palm,heel,width,ankle,sole,waist,chin,upper

crowd=finish['audience']
smoke=c('wire')
seam=finish['details']['piping']
pip=finish['details']['pip']
linen=c('putty')
thread=c('steel')
hero_clearance=read('tether')['link_m']
types=['bob','cap','crop','knot','tail','crop','cap','bob']


def dyed(q,key):
    # Contiguous vertex colour at the fabric seams. These models have no
    # tangent maps and all skin and fabric are matte under the lanterns.
    rows=[]
    for face,(_,t,smooth) in zip(q.sides,q.labels):
        # At the corners of the lips the two crease rows meet.
        keep={tuple(q.verts[i]):i for i in face}
        if len(keep)>=3:
            rows.append((tuple(keep.values()),('Cloth',t,smooth)))
    q.sides,q.labels=map(list,zip(*rows))
    q.make(key)
    uv=meshes[key].uv_layers
    uv.remove(uv.active)
    return key


def portrait(i,shirt,trim,hair,skin):
    look=SimpleNamespace(k=i,cut=types[i],skin=i%3,hair=0,tint=shirt,trim=trim,
                         name='press' if i in (1,4,7) else 'walker',roof='hood' if i==5 else '')
    q=Costume(look)
    q.near=True
    q.n=tube
    q.skin=skin
    q.hair=hair
    with q.at((0,0,-neck)):
        skull(q)
        eyes(q)
        lips(q)
        glasses(q)
        style(q)
    return dyed(q,'Visitor-'+str(i))


def trousers(q,k,t,trim):
    for s in (-1,1):
        x=s*(waist+(.053 if k%3 else .084))
        y=-s*(.05+.028*(k%4))
        tucked=k in (0,3,5)
        q.taper('Cloth',[(x,y,ankle,.054,.062),(x,y,.131,.068,.069),
                (x,y,.147,.063,.067),(x,y,.163,.069,.078),
                (x,y,.26,.068,.074),(x*.94,y-.019,.39,.06,.071),
                (x*.93,y-.041,.44,.077,.074),(x*.93,y-.046,.46,.068,.074),
                (x*.92,y-.04,.52,.074,.076),
                (s*waist,0,hip-(.21 if tucked else .106),.076,.077),
                (s*waist,0,hip-(.176 if tucked else .041),.061,.064)],t)
        with q.at((x,y-.35*palm,0),yaw=s*(.07+.021*k)):
            q.box('Cloth',(0,0,sole/2),(width,heel,sole),.009,c('putty'))
            q.oval('Cloth',(0,0,ankle*.76),(width*.51,heel*.506,ankle*.55),c('shoe'),n=10)
            q.oval('Cloth',(0,.043,ankle),(width*.5,heel*.27,ankle*.7),smoke,n=8)
            for i in range(3):
                q.bar('Cloth',(-.036,-.024-i*j,.107-i*j*.33),
                      (.036,-.024-i*j,.107-i*j*.33),.0037,trim,sides=4)


def stitching(q,shape,i,shirt,trim):
    # Follow the original loft so the darts and yoke stay outside the
    # folds even where the portrait models have different coat hems.
    def hem(index,a):
        z,r,d=shape[index]
        k=tau*a/tube
        return (r*cos(k),d*sin(k)+.009*sin(a*3+z*7)+seam,z)
    for k in (1,6):
        q.pipe('Cloth',[hem(k,a) for a in range(1,tube//2)],
               pip,tuple((2*s+t)/3 for s,t in zip(shirt,trim)),n=4)
    q.pipe('Cloth',[hem(k,tube//4) for k in (0,1,2,4,5,6)],pip,smoke,n=4)
    for side in (-1,1):
        x=side*arm*.61
        q.box('Cloth',(x,.13,hip+.124),(.043,seam,.057),0,trim)
        q.box('Cloth',(x,.13+seam,hip+.123),(.065,seam,.02),0,thread)
    if i%2==0:
        # Leather tab, flap stud and contrast binding on a satchel.
        q.box('Cloth',(.26,0,hip-.01),(.011,.039,.082),0,smoke)
        q.bar('Cloth',(.262,0,hip-.031),(.27,0,hip-.031),seam*1.6,c('gold'),sides=6)
        q.box('Cloth',(.192,.122,hip),(.086,.011,.026),0,linen)
        return
    w,d,h=finish['details']['pocket']
    with q.at((0,.217+d/2,top-.29)):
        q.pipe('Cloth',[(-w*.43,-seam,-h*.36),(-w*.32,0,-h*.46),
               (w*.32,0,-h*.46),(w*.43,-seam,-h*.36)],pip,thread,n=4)
        q.box('Cloth',(0,seam,.06*h),(w*.936,seam,h*.047),0,linen)
        q.box('Cloth',(0,seam*3,.126*h),(w*.96,pip,h*.061),0,thread)
        buckle=w*(.28 if i%3 else -.36)
        q.box('Cloth',(buckle,4*seam,0),(3*seam,seam,9*seam),0,c('gold'))
        q.box('Cloth',(buckle,5*seam,-seam),(seam,pip,4*seam),0,smoke)
        q.box('Cloth',(-buckle/2,seam,-.213*h),(w*.34,seam,h*.189),0,c('brown'))
        for k in range(2):
            q.box('Cloth',(-buckle/2,seam*1.73,(-.17-k*.072)*h),
                  (w*(.182-k*.043),pip,pip),0,linen)
        for side in (-1,1):
            q.box('Cloth',(side*w*.409,-d*.26,h*.88),(.023,.021,.174),0,thread)
            q.box('Cloth',(side*w*.409,-d*.16,h*.81),(.027,.023,.065),0,smoke)
            q.box('Cloth',(side*w*.409,-d*.046,h*.84),(.034,pip,.018),0,linen)
    q.spline('Cloth',[(-.051,.159,top-.064),(-.076,.149,top+.023),
                 (.076,.152,top+.023),(.051,.16,top-.064)],seam,smoke,n=4,steps=tube//2)


def outfit(i,shirt,trim,skin):
    q=Kit()
    canvas=c('navy' if i%3 else 'wire',.45)
    trousers(q,i,canvas,trim)
    # Flare the hem into two skirt lengths.
    hem=hip-(.239 if i in (0,3,5) else .053)
    shape=[(hem,arm*1.35,.201 if hem<hip-.1 else .143),(hem+.052,arm*1.22,.171),
           (hip+.128,arm*.841,.119),(hip+.141,arm*.88,.124),
           (hip+.158,arm*.83,.112),(top-.174,arm*.97,.143),
           (top-.058,arm*1.09,.13),(top,arm,.107),(top+.046,arm*.56,.078)]
    q.loft([[(r*cos(tau*a/tube),d*sin(tau*a/tube)+.009*sin(a*3+z*7),z)
             for a in range(tube)] for z,r,d in shape],'Cloth',shirt,smooth=True)
    q.taper('Cloth',[(0,-d-.008,z,.009) for z,_,d in shape],trim,n=5)
    q.bar('Cloth',(0,0,top),(0,0,chin+palm),palm*.63,skin,palm*.58)
    q.oval('Cloth',(0,0,top+.031),(.117,.121,.058),trim)
    for k in range(5):
        q.oval('Cloth',(.036,-.144,top-.071-k*.093),(.011,.008,.011),trim,n=6)
    if i%2:
        q.box('Cloth',(0,.17,top-.229),(.289,.153,.395),.071,smoke)
        q.box('Cloth',(0,.217,top-.29),finish['details']['pocket'],.039,trim)
        q.box('Cloth',(0,.26,top-.266),(.274,.055,.064),.012,canvas)
        for s in (-1,1):
            q.spline('Cloth',[(s*.119,.124,top-.069),(s*.177,.089,top+.221),
                           (s*.154,-.258,top),(s*.119,-.098,top-.258)],.023,canvas,n=6)
    else:
        q.taper('Cloth',[(-.15,0,top,.017),(-.096,-.132,top-.091,.023),
                       (.052,-.138,hip+.22,.021),(.201,-.051,hip,.021)],canvas,n=6)
        q.box('Cloth',(.187,0,hip),(.119,.249,.192),.037,c('brown'))
        q.box('Cloth',(.236,0,hip+.024),(.046,.252,.079),.019,trim)
    stitching(q,shape,i,shirt,trim)
    return dyed(q,'June-'+str(i))


def arms(i,coat,trim,skin):
    q=Kit()
    # Phone, binoculars, folded map and hands in the pockets.
    prop=i%4
    co=Vector((0,-.379,.112 if prop==0 else .176 if prop==1 else -.114))
    for s in (-1,1):
        a=Vector((s*(arm-.016),0,0))
        if prop==3:
            elbow=Vector((s*(arm+.043),.068,-upper))
            hand0=Vector((s*arm*.57,-.102,hip-top+.071))
        else:
            elbow=Vector((s*(arm+.056),-upper*.68,-upper*(.37 if prop==1 else .769)))
            hand0=co+Vector((s*(.068 if prop==0 else .113),.023,-.016))
        v=(hand0-elbow).normalized()
        cuff=hand0-v*palm*.68
        q.oval('Cloth',a,(.077,.085,.072),coat,n=10)
        q.bar('Cloth',a,elbow,.078,coat,.069)
        q.oval('Cloth',elbow,(.071,)*3,coat,n=10)
        q.taper('Cloth',[(*elbow,.07),(*(elbow+v*.079),.066),
                (*(cuff-v*.023),.055),(*cuff,.057)],coat)
        q.bar('Cloth',cuff,cuff+v*.018,.054,trim)
        q.oval('Cloth',hand0,(.036,.042,.053),skin,n=10)
        q.bar('Cloth',cuff,hand0,.031,skin)
        for n in range(4):
            tip=hand0+Vector((-s*.018,-.053,(n-1.6)*.018))
            q.taper('Cloth',[(*(tip+Vector((s*.043,.048,0))),.011),
                    (*(tip+Vector((s*.039,.011,0))),.01),(*tip,.008)],skin,n=6)
        q.oval('Cloth',hand0+Vector((-s*.027,.014,.016)),(.019,.017,.037),skin,n=6)
    with q.at(co):
        if prop==0:
            q.box('Metal',(0,0,0),(.106,.018,.182),.008,smoke)
            q.quad('Glass',(0,-.011,0),.093,.166,c('black'))
            q.box('Pane',(0,.009,0),(.091,.003,.158),0,c('sky',.73))
            q.box('Metal',(-.012,-.012,.067),(.061,.009,.032),pip,thread)
            for x in (-.025,.001):
                q.bar('Metal',(x,-.016,.067),(x,-.02,.067),.011,c('black'),sides=8)
                q.bar('Glass',(x,-.02,.067),(x,-.021,.067),.007,c('sky'),sides=8)
            q.bar('Metal',(.033,-.01,.067),(.033,-.014,.067),seam,linen,sides=6)
            q.box('Metal',(.053,0,.023),(pip,.009,.044),0,thread)
        if prop==1:
            for s in (-1,1):
                x=s*.045
                q.bar('Metal',(x,.245,0),(x,-.026,0),.019,smoke,.048)
                q.bar('Glass',(x,-.026,0),(x,-.032,0),.039,c('sky'))
                q.box('Metal',(x,.02,0),(.137,.082,.089),.019,c('shoe'))
                q.arch('Metal',(x,-.027,0),.049,.037,.017,steps=tube,tint=thread)
                q.arch('Metal',(x,-.029,0),.037,.031,.013,steps=tube,tint=smoke)
                q.oval('Glass',(x-.011,-.034,.009),(.009,pip,.009),linen,n=6)
        if prop==2:
            for k in (-1,0,1):
                q.box('Canvas',(.062*k,0,.033),(.074,.005,.16),0,c('edge' if k else 'teal'),k*.21)
    return q.make('Sleeve-'+str(i))


def build():
    variants=[]
    for k,(base,trim,hair,swatch,r) in enumerate(crowd['cast']):
        shirt,thread,lock=map(c,(base,trim,hair))
        skin=crowd['swatches'][swatch]
        variants.append([outfit(k,shirt,thread,skin),portrait(k,shirt,thread,lock,skin),
                         arms(k,shirt,thread,skin),r])
    for i,(k,x,y,turn) in enumerate(crowd['poses']):
        body,head,sleeves,r=variants[k]
        for tag,key,z in [('Watcher',body,0),('Glance',head,neck),('Phone',sleeves,top)]:
            obj=place(key,tag+'-'+str(i),(x,y,z*r),radians(turn),(r,)*3)
            # Keep the entire shoulder and camera volume outside both grips.
            assert min(abs((obj.rotation_euler.to_matrix()@v.co).x*r+x)
                       for v in obj.data.vertices)>hero_clearance
