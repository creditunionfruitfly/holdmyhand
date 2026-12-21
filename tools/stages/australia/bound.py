"""Original hop and check poses. Face Blender +Y. Keep the feet paired."""
from pathlib import Path
import sys
sys.dont_write_bytecode=True
here=Path(__file__).resolve().parent
sys.path[:0]=[str(here),str(here.parent/'clock')]

from math import sin, cos, atan2, pi, sqrt, radians
from mathutils import Matrix, Vector as V
import atelier
from armature import make_bones,key_poses

cfg=atelier.read('australia')
hop=cfg['hop']
rigging=hop['sockets']
hz=atelier.read('run')['hz']
gravity=atelier.read('gait')['gravity_mps2']
kit=cfg['kit']
period=hop['ticks']
plant=hop['planted']
stride=hop['speed']*period/hz
reach=hop['speed']*plant/(2*hz)
air=(period-plant)/hz
finish=max(d+n*period+plant for *_,d,n in hop['mobs'][0])
last=finish+hop['hold']
radius=atelier.read('hazards')['australia']['mobSpan']/2
j=kit['joint']
sides=[(-1,'L'),(1,'R')]
T=Matrix.Translation
up=V((0,0,1))
along=V((0,1,0))


def point(key,side=1):
    x,y,z=rigging[key]
    return V((side*x,y,z))


P=point('hip')
N=point('neck')
H=point('head')
tail=list(map(V,rigging['caudal']))


def clip(t):
    return max(0,min(t,1))


def ease(t):
    t=clip(t)
    return t*t*(3-2*t)


def turn(p,axis,angle):
    return T(p)@Matrix.Rotation(angle,4,axis)@T(-p)


def link(a,b,start,end):
    return T(start)@(b-a).rotation_difference(end-start).to_matrix().to_4x4()@T(-a)


def knee(start,end):
    v=end-start
    lateral=v.x
    v.x=0
    d=v.length
    u,l=rigging['femur'],rigging['shin']
    a=(u*u-lateral*lateral+d*d-l*l)/(2*d)
    b2=u*u-a*a-lateral*lateral
    assert b2>0,(start,end,d)
    return start+V((lateral,0,0))+v*(a/d)+V((0,-v.z,v.y))*(sqrt(b2)/d)


def ground(y):
    # Sample the same flat strip and sloping verge as geology.grade.
    x=abs(radius-y)
    return -min(kit['rail']/8,max(0,x-kit['shoulder'])/4)


class Roo:
    def __init__(self,line,k):
        self.line,self.k=line,k
        self.name,self.colour,size,self.landing,plane,self.delay,self.hops=hop['mobs'][line][k]
        self.scale=size/hop['body']
        self.anchor=T((plane,0,0))@Matrix.Scale(self.scale,4)
        self.bones={'Pelvis':(P,N,None),'Back':(P,N,'Pelvis'),'Neck':(N,H,'Back'),
                    'Head':(H,point('nose'),'Neck')}
        for i,(a,b) in enumerate(zip(tail,tail[1:])):
            self.bones['Tail'+str(i)]=(a,b,'Pelvis' if i==0 else 'Tail'+str(i-1))
        for sign,s in sides:
            hip=P+V((sign*rigging['spacing'],0,0))
            ankle=point('hock',sign)
            patella=knee(hip,ankle)
            self.bones.update({
                'Ear'+s:(point('ear',sign),point('tip',sign),'Head'),
                'Thigh'+s:(hip,patella,'Pelvis'),
                'Crus'+s:(patella,ankle,'Thigh'+s),
                'Foot'+s:(ankle,point('toe',sign),'Crus'+s),
                'Arm'+s:(point('shoulder',sign),point('elbow',sign),'Back'),
                'Wrist'+s:(point('elbow',sign),point('wrist',sign),'Arm'+s),
                'Paw'+s:(point('wrist',sign),point('paw',sign),'Wrist'+s)})

    def stage(self,tick):
        t=max(0,min(self.hops*period+plant,tick-self.delay))
        n,at=divmod(t,period)
        foot=self.landing-stride*(self.hops-n)
        u=min(at/plant,1)
        flight=clip((at-plant)/(period-plant))
        # Reaction force eases out of and back into the stationary pose.
        push=ease(u) if n==0 else 1-ease(u) if n==self.hops else 1
        shift=2*u-1
        if n==0:
            shift=u*u
        if n==self.hops:
            shift=-(1-u)**2
        move=reach*shift+flight*(stride-2*reach)
        y=foot+move
        # Smooth height between successive toe planes without moving a
        # planted foot on the gravel. A parabolic free flight between them.
        surface=ground(foot)*(1-flight)+ground(foot+stride)*flight
        # Poses use model coordinates. Undo the actor scale for gravity
        # so both sizes fall at the same acceleration in world metres.
        g=gravity/self.scale
        level=hop['crouch']-g*air*(plant/hz)*u*(1-u)/2
        height=P.z+(level-P.z)*push+g*air*air*flight*(1-flight)/2
        arc=sin(pi*flight)**2
        # Match the advancing hip as the toes leave the soil. Recover
        # the additional distance swept during contact while airborne.
        ankle=foot+flight*(stride-2*reach)+2*reach*ease(flight)-hop['advance']*sin(2*pi*flight)*arc
        hip=V((0,y/self.scale,height+surface/self.scale))
        toe=V((0,ankle/self.scale,hop['fold']*arc+surface/self.scale))
        return hip,toe,arc,push,t/period

    def pose(self,tick):
        hip,toe,arc,push,phase=self.stage(tick)
        beat=phase*2*pi
        settling=(tick-self.delay-self.hops*period)/plant
        tense=sin(beat)*push
        tilt=radians(hop['pitch'])*push
        check=ease(settling/2)
        glance=(1 if self.line==0 else -1)*radians(hop['turn'])*(check if not self.k else check/3)
        breath=sin((tick+self.delay)*2*pi/hz)*j*(1-push)
        m={}
        m['Pelvis']=T(hip-P)@turn(P,'X',-tilt*.31)
        m['Back']=T(hip-P)@turn(P,'X',-tilt*(1+sin(beat)*.14)+breath)
        m['Neck']=m['Back']@turn(N,'X',tilt*.18+tense*.047)@turn(N,'Z',glance*.34)
        m['Head']=m['Neck']@turn(H,'X',tilt*.72-breath*2)@turn(H,'Z',glance*.66)
        p=m['Pelvis']@tail[0]
        for i,(a,b) in enumerate(zip(tail,tail[1:])):
            v=b-a
            rest=atan2(-v.z,-v.y)
            angle=rest*(1-push)+push*(.09+.21*sin(beat-i*.42))
            dest=p+V((0,-cos(angle),-sin(angle)))*v.length
            # A settling tail may touch the ground but cannot enter it.
            floor=ground(dest.y*self.scale)/self.scale+min(a.z,b.z)*.78
            if dest.z<floor:
                dest.z=floor
                dest.y=p.y-sqrt(v.length_squared-(p.z-floor)**2)
            m['Tail'+str(i)]=link(a,b,p,dest)
            p=dest
        for sign,s in sides:
            m['Ear'+s]=m['Head']@turn(point('ear',sign),'X',
                -tilt*.35+.12*tense+sin(tick*pi/plant+sign)*check*.09)
            m['Arm'+s]=m['Back']@turn(point('shoulder',sign),'X',tilt*.65+tense*.15)
            m['Wrist'+s]=m['Arm'+s]@turn(point('elbow',sign),'X',tilt*.82+tense*.13)
            m['Paw'+s]=m['Wrist'+s]@turn(point('wrist',sign),'X',-tilt*.39+arc*.17)
            a,b,_=self.bones['Thigh'+s]
            _,c,_=self.bones['Crus'+s]
            start=m['Pelvis']@a
            end=c+toe
            pivot=knee(start,end)
            m['Thigh'+s]=link(a,b,start,pivot)
            m['Crus'+s]=link(b,c,pivot,end)
            m['Foot'+s]=T(toe)@turn(c,'X',-arc*.53)
        return m


def check_pose(actor,m):
    for key,(a,b,parent) in actor.bones.items():
        if parent:
            assert (m[key]@a-m[parent]@a).length<j/100,(actor.name,key)
    return m


def cast(index):
    group=[Roo(index,k) for k in range(len(hop['mobs'][index]))]
    rig=make_bones(group,'Mob-'+str(index))
    plants={0,last}
    for a in group:
        for n in range(a.hops+1):
            tick=a.delay+n*period
            plants.update([tick,tick+plant])
            for sign,s in sides:
                base=point('toe',sign)
                foot=a.pose(tick)['Foot'+s]
                for i in range(plant+1):
                    current=a.pose(tick+i)['Foot'+s]
                    assert (current@base-foot@base).length<j/100
    key_poses(rig,group,'Bound '+str(index),hz,last,j,check_pose,sorted(plants))
    print(rig.name,len(group),'animals',len(rig.pose.bones),'bones',last+1,'frames',flush=True)
    return rig,group


if __name__=='__main__':
    for i in range(len(hop['mobs'])):
        atelier.init('australia')
        cast(i)
