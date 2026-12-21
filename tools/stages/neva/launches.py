"""River launches moored clear of both the approach and the falling stone."""
from workshop import *

plan=finish['harbour']
length,beam,roof=plan['motor']
bow=length/2
side=beam/2
deck=plan['waterline']
ivory=c('white')
aft=-bow*.43
stem=bow*.57


def shell(q,trim):
    def hull():
        # Long flat stern, a hard chine into a narrow, flared bow.
        for x,y in ((1,-.92),(1,.43),(.92,.61),(.76,.76),(.51,.893),(.16,.987),(.025,1)):
            yield (x*side,y*bow)
    shape=list(hull())
    shape=[(side*.82,-bow),*shape]
    shape+=[(-x,y) for x,y in reversed(shape)]
    def ring(k,z):
        return [(x*k,y*k,z+max(0,y/bow-.36)**2) for x,y in shape]
    for mat,colour,spine in [
            ('Enamel',c('navy'),[(.74,-.68),(.95,.12),(.971,deck*.48)]),
            ('Gilt',trim,[(.971,deck*.48),(.993,deck*.57)]),
            ('Enamel',ivory,[(.993,deck*.57),(1,deck*.95),(1.014,deck)]),
            ('Metal',c('wire'),[(1.014,deck),(1.017,deck+.11)])]:
        q.loft([ring(k,z) for k,z in spine],mat,colour,cap=False)
    floor=ring(1.017,deck+.11)
    q.poly(floor,[range(len(floor))],'Oak',c('edge'))
    # Guardrail panels and rings of rubber on the rubbing strake.
    for d in (-1,1):
        for y in samples(-.92*bow,.47*bow,plan['rails']):
            q.bar('Metal',(d*side*.954,y,deck),(d*side*.954,y,deck+.86),.026,ivory,sides=4)
        for z in (.45,.86):
            q.bar('Metal',(d*side*.954,-.92*bow,deck+z),(d*side*.954,.47*bow,deck+z),
                  .026,ivory,sides=4)
        for y in (aft,bow*.28,bow*-.8):
            with q.at((d*(side+.13),y,deck*.62),yaw=pi/2):
                q.arch('Metal',(0,0,0),.356,.194,.171,steps=tube,tint=c('black'))
                q.bar('Canvas',(0,0,.16),(0,.1,1.06),.043,c('putty'),sides=4)
    q.box('Enamel',(0,-.87*bow,deck+.49),(side*1.37,.88,.69),.09,ivory)
    q.oval('Lamp',(0,0.94*bow,deck+.65),(.11,.12,.18),n=8)


def saloon(q,trim):
    W=side*1.69
    L=stem-aft
    D=L/plan['panes']
    centre=(stem+aft)/2
    with q.at((0,centre,deck)):
        q.box('Enamel',(0,0,.51),(W,L,1),.11,ivory)
        q.box('Enamel',(0,0,1),(W+.14,L+.08,.18),0,trim)
        q.box('Glass',(0,0,(roof+1)/2),(W-.14,L-.056,roof-1),0,c('window'))
        for hand in (-1,1):
            with q.at((hand*W/2,0,1.63),yaw=hand*pi/2):
                for k in range(plan['panes']):
                    x=(k+.5)*D-L/2
                    q.box('Enamel',(x-D/2,-.019,0),(.09,.18,1.37),0,ivory)
                    q.quad('Pane' if k%4!=2 else 'Glass',(x,.046,0),D-.14,1.01,
                           c('cream',.72) if k%4!=2 else c('sky',.43))
                q.box('Enamel',(L/2,-.019,0),(.091,.18,1.37),0,ivory)
        q.box('Enamel',(0,0,roof),(W+.4,L+.5,.22),.055,ivory)
        for d in (-1,1):
            q.box('Lamp',(d*(W/2+.2),0,roof),(j*2,L,.064),0,c('cream'))
        q.box('Enamel',(0,L/3,roof+.45),(W*.7,L*.22,.93),.019,ivory)
        q.box('Glass',(0,L/3,roof+.56),(W*.74,L*.23,.53),0,c('sky'))
        q.box('Metal',(0,L/3,roof+1),(W*.86,L*.29,.12),.031,trim)
        q.bar('Metal',(0,0,roof),(0,0,roof*2),.094,c('wire'),.036)
        q.oval('Pearl',(0,0,roof*2),(.1,.1,.196),n=8)
        for y in samples(-L*.39,0,3):
            q.box('Enamel',(0,y,roof+.24),(W*.68,.53,.32),.068,trim)
    for i in range(3):
        q.box('Canvas',(0,-bow*.83+i,deck+.37),(W*.78,.71,.62),.14,trim)
    q.bar('Metal',(0,-bow*.97,deck),(0,-bow*.97,roof+.79),.063,c('ash'))
    q.bunting('Canvas',[(x,-bow*.97+.21*sin(x*4),roof+.71-.13*x)
                        for x in samples(0,1.46,8)],.58,trim)


def build():
    for k,tint in enumerate(['scarlet','teal']):
        q=Kit()
        trim=c(tint)
        shell(q,trim)
        saloon(q,trim)
        q.make('Hull-'+str(k))
    for k,(x,y,turn,size) in enumerate(plan['skiffs']):
        place('Hull-'+str(k%2),'Launch-'+str(k),(x,y,water),radians(turn),(size,)*3)
