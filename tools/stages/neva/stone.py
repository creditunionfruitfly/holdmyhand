"""Visible granite from the descent, return wall and floating landing."""
from workshop import *

detail=finish['details']
size=detail['ring']
slab=pier['slab']
pitch=2*chunk/detail['setts']
t=detail['piping']
iron=c('rail')
metal=c('steel')


def block(q,left,right,z0,z1,tone):
    def ring(inset,depth):
        return [(left+inset,depth,z0+inset),(right-inset,depth,z0+inset),
                (right-inset,depth,z1-inset),(left+inset,depth,z1-inset)]
    # Mortar lives at the shared back edges. The stone cheeks stand free
    # of the return wall. All visible triangles have nonzero thickness.
    q.poly(ring(0,2*j)+ring(j,0),[(4,5,6,7),(0,1,5,4),(1,2,6,5),
           (2,3,7,6),(3,0,4,7)],'Rose',tone)


def hardware(q,start):
    r=size
    with q.at((start,-j,-slab*2)):
        q.box('Metal',(0,0,0),(2*r,4*j,r*1.65),j,c('wire'))
        q.box('Metal',(0,-2*j,0),(r*1.82,2*j,r*1.47),j,iron)
        for a in (-1,1):
            for b in (-1,1):
                x,z=a*r*.73,b*r*.56
                q.bar('Metal',(x,-2*j,z),(x,-4*j,z),j*1.45,metal,sides=tube//2,smooth=False)
        q.bar('Metal',(0,-3*j,0),(0,-r*.68,0),r*.24,c('wire'))
        q.bar('Metal',(-r/2,-r*.61,0),(r/2,-r*.61,0),r*.23,metal,sides=tube)
        # Round section through the pin, taper the damp lower edge.
        path=[(r*cos(a),-r*.47-r*.16*sin(a),r*(sin(a)-1),j*(2+t*cos(a)))
              for a in samples(-pi/2,pi*1.5,tube*2)]
        q.taper('Metal',path,iron,n=tube//2,cap=False)


def guard(q,where):
    # Timber rubbing strakes with iron collars and two dog bolts each.
    h=water/2
    with q.at((where,-size*.5,h)):
        q.box('Oak',(0,0,0),(size,size,-water),j,c('oak'))
        for z in (-h*.66,0,h*.66):
            q.box('Metal',(0,-j,z),(size+2*j,size,6*j),t,c('wire'))
            for side in (-1,1):
                p=(side*size/4,-size/2-j,z)
                q.bar('Metal',p,(p[0],p[1]-j,z),j,metal,sides=tube//2)


def dressed(q,x,length):
    assert len(detail['bands'])==detail['courses']+1
    rng=random.Random(seed+int(length))
    with q.at((x,0,0),yaw=-pi/2):
        # Make the levels wetter towards the Neva. Each vertical joint
        # is offset by half a block from both neighbours.
        lower=0
        for i,fraction in enumerate(detail['bands']):
            bottom=water*fraction
            if i==detail['courses']:
                bottom-=slab
            positions=[-length/2]+[u-length/2 for u in
                 (pitch*(k+(i%2)/2) for k in range(1+int(length/pitch))) if j<u<length-j]+[length/2]
            for a,b in zip(positions,positions[1:]):
                stone='ash' if i==detail['courses'] else 'putty' if i==0 else 'stone'
                block(q,a,b,bottom,lower,c(stone,rng.uniform(.78,1)))
            lower=bottom
        if length>=chunk:
            hardware(q,0)
            for side in (-1,1):
                guard(q,side*length/4)
