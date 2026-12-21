"""Slender skyline on the far horizon. Nothing here is on the running line."""
from workshop import *

city=finish['city']
profile=finish['fortress']
h=city['needle'][-1]
height=[a*h for a in profile['levels']]
width=[a*h for a in profile['widths']]
span=bridge['length']
bank=city['bank']
wall,top,step,front=[h*a for a in profile['wall']]
coping,cornice,pin=profile['torch']
amber=c('sand',.53)
black=c('window')
gold=c('ochre',.85)
cream=c('cream',.72)
lead=c('roof')
rhythm=finish['details']['roof']
shade=finish['details']['dim']


def belfry(q):
    for k in range(5):
        w,z=width[k],height[k]
        d=height[k+1]-z
        if k==3:
            q.lathe('Gilt',(0,0,z),[(0,w*.81),(.33*d,.56*w),(.73*d,.46*w),(d,.38*w)],amber)
            q.bar('Metal',(0,-w*.57,z+d*.37),(0,-w*.74,z+d*.37),w*.193,black)
            continue
        q.box('Stucco',(0,0,z+d/2),(w,w,d),0,amber)
        q.box('Gilt',(0,0,z+d),(w+2*coping,w+2*coping,coping),0,cream)
        for a in (0,-pi/2,pi/2):
            with q.at((0,0,0),yaw=a):
                q.quad('Stone',(0,-w/2-cornice,z+d*.45),w*.35,d*.61,black)
                for sign in (-1,1):
                    q.box('Stucco',(sign*.39*w,-w/2,z+d/2),(coping,coping,d),0,cream)
    q.lathe('Gilt',(0,0,0),[(height[5],width[5]*.92),(height[6],width[6]*.52),
                       (height[7],width[7]),(height[7]+cornice,width[7])],gold)
    # The upper needle is silhouetted against the sky. Only the foot
    # carries the brighter uplight of the cupola.
    q.lathe('Metal',(0,0,0),[(height[7],width[7]*.62),(h-coping,width[8]/2)],c('gold'))
    q.oval('Metal',(0,0,h-coping),(coping,coping,coping),c('brown'),n=8)


def lanterns(q):
    x0,z0,x1,z1,x2,z2=[a*h for a in profile['domes']]
    for x,d,y in [(x0,z0,0),(x1,z1,-step)]:
        w=d/6
        q.lathe('Stucco',(x,y,0),[(0,w),(d*.71,w),(d*.72,1.2*w),(d*.74,1.2*w)],amber,n=8)
        q.lathe('Metal',(x,y,0),[(d*.74,w),(d*.84,w*.91),(d*.91,w*.31)],lead)
        q.lathe('Gilt',(x,y,0),[(d*.91,w*.27),(d*.95,w*.38),(d,w*.08)],gold)
        for t in (-pi/4,0,pi/4):
            with q.at((x,y,0),yaw=t):
                q.quad('Metal',(0,-w-cornice,.61*d),w*.39,d*.159,black)
    with q.at((x2,-span/2-step,top)):
        w=width[0]
        q.box('Stone',(0,0,bank),(w,w,2*bank),0,c('stone'))
        q.lathe('Metal',(0,0,0),[(2*bank,w*.78),(bank*3,w*.44),(bank*4,w*.21)],lead,n=8)
        q.bar('Pane',(0,0,4*bank),(0,0,z2-top),cornice,amber,sides=6)
        for sign in (-1,1):
            q.bar('Metal',(0,0,z2-top-coping*4),(sign*w,0,bank),pin,lead,sides=4)
        q.box('Metal',(-w/4,0,z2-top-coping),(w/2,pin,2*coping),0,lead)


def parapet(q):
    middle=profile['domes'][4]*h
    low=-span/2
    q.box('Stone',(0,0,wall/2),(span*4,span,wall),0,c('stone',.51))
    # Project a short front between the two long curtains. The lit
    # cornice changes height and jogs forward at both corners.
    path=[(-2*span,low,wall),(middle-front,low,wall),(middle-front/2,low-step,top),
          (middle+front/2,low-step,top),(middle+front,low,wall),(2*span,low,wall)]
    for (x,y,z),(u,v,w) in zip(path,path[1:]):
        q.poly([(x,y-coping,0),(u,v-coping,0),(u,v-coping,w),(x,y-coping,z)],
               [(0,1,2,3)],'Pane',c('brown',.245))
        q.beam('Pane',(x,y-coping,z),(u,v-coping,w),coping,coping*2,c('cream'))
        q.beam('Metal',(x,y-coping,z+coping),(u,v-coping,w+coping),coping,coping,lead)
        q.beam('Pane',(x,y-coping,z-2*coping),(u,v-coping,w-2*coping),cornice,cornice,c('gold'))
        for a in samples(0,1,max(1,round((u-x)/wall)))[:-1]:
            q.quad('Metal',(x+(u-x)*a,y+(v-y)*a-2*coping,bank*2),coping,2*coping,black)


def headland(q):
    # Low shore beyond the last course. Extend to the horizon and keep
    # the river under the full length of the visible silhouette.
    rng=random.Random(seed+len(shade))
    u=-2*span
    for k in range(tube):
        t=k/tube
        w=span/tube
        v=u-w
        q.poly([(v,-span/2,0),(u,-span/2,0),(u,-span/2,wall*(1-t)),
                (v,-span/2,wall*(1-t-1/tube))],[(0,1,2,3)] if k<tube-1 else [(0,1,2)],
               'Stone',c('stone',.47))
        for i in range(2):
            radius=bank*rng.uniform(1.53,3.17)
            q.oval('Lime',(u-i*w/2,-span/2+bank,radius+bank*(1-t)),(w*.61,radius,radius),
                   c('white',.56),n=6)
        if k%2:
            q.quad('Pane',(u,-span/2-bank,bank),coping,coping,c('cream'))
        u=v


def roofline(q):
    rng=random.Random(seed+len(rhythm))
    block=span/6
    for k in range(-tube,tube):
        x=(k+.5)*block
        d=bank*rhythm[k%len(rhythm)]
        y=-span/4
        q.box('Stone',(x,y,d/2),(block,block,d),0,c('sand',.54))
        with q.at((x,y,d)):
            q.loft([[(a*w,b*depth,z) for a,b in [(-1,-1),(1,-1),(1,1),(-1,1)]]
                    for w,depth,z in [(block*.5,block*.5,0),(block*.44,bank,bank)]],'Metal',lead)
            for i in range(k%3):
                q.box('Stone',((i-.5)*block/2,0,bank),(coping,coping,bank),0,c('ash'))
        for i in range(3):
            a=x+(i-1)*block/3
            radius=bank*rng.uniform(1.8,3.36)
            z=d+bank*rng.uniform(.28,1.98)
            q.oval('Lime',(a,y-block*.73,z),(radius,radius,radius*.8),
                   c('white',.47+shade[(k+i)%len(shade)]),n=8)
            if k%3==0:
                q.quad('Pane',(a,y-block,wall+coping),coping,coping,c('gold',shade[k%len(shade)]))


def build():
    x,y,_=city['needle']
    root=city['island'][1]
    q=Kit()
    with q.at((0,y-root,0)):
        belfry(q)
        lanterns(q)
        parapet(q)
        headland(q)
        roofline(q)
    install(q,'Skyline-0',(x,root,water))
