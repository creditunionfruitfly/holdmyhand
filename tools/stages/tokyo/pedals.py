"""Scramble rig in Blender space. The walker faces -Y. All sizes in metres."""
from math import sin, cos, sqrt, pi, tau, radians
from mathutils import Matrix, Vector
import json
from pathlib import Path

def read(key):
    return json.loads(Path('data',key+'.json').read_text())


city=read('tokyo')
spec=city['commuters']
traps=read('hazards')['tokyo']
measure=read('tether')['standIn']
hz=read('run')['hz']
span=traps['crowdSpan']
size=city['motion']['step']/2
ticks=round(hz*size/spec['speed'])
travel=spec['steps']*ticks
duration=travel+max(spec['lead'])+hz
joint=city['kit']['joint']
height=measure['stature']
palm=measure['handWidth']
top=measure['shoulder']
hip=height/2
neck=top+palm/2
chin=height-spec['face'][-1]
arm=measure['shoulderWidth']/2
heel,width,ankle,sole=spec['foot']
waist=spec['stance']/2
upper,lower,hand=spec['arm']
reach=spec['leg']
# The bind legs are straight. Lower the rest soles by the extra length
# of the thigh and shin relative to a bent leg on the ground.
restFloor=hip-2*reach-ankle
radius=span/2-spec['reserve']
turn,roll,swing,bend,look,flare,tilt=map(radians,spec['signal'])
sides=[(-1,'R'),(1,'L')]
V=Vector
T=Matrix.Translation


def spin(centre,axis,angle):
    return T(centre)@Matrix.Rotation(angle,4,axis)@T(-V(centre))


def clamp(t):
    return min(1.,max(0.,t))


def ease(t):
    t=clamp(t)
    return t*t*(3-2*t)


def segment(a,b,c,d):
    q=(b-a).rotation_difference(d-c)
    return T(c)@q.to_matrix().to_4x4()@T(-a)


class Walker:
    def __init__(self,line,k):
        row=spec['cast'][line][k]
        self.name,h,self.skin,self.hair,self.tint,self.trim,self.cut,self.bag,self.roof=row
        self.k=k
        self.line=line
        self.scale=h/height
        self.lag=spec['lead'][k]
        self.hand=1 if (k+line)%2==0 else -1
        self.anchor=T(((k%2)*city['kit']['curb'],k*span,0))@Matrix.Scale(self.scale,4)
        self.bones={}
        def bone(key,head,tail,parent=None):
            self.bones[key]=V(head),V(tail),parent
        bone('Hip',(0,0,hip),(0,0,hip+palm))
        bone('Spine',(0,0,hip+palm),(0,0,top-arm),'Hip')
        bone('Chest',(0,0,top-arm),(0,0,neck),'Spine')
        bone('Neck',(0,0,neck),(0,0,chin+palm/2),'Chest')
        bone('Face',(0,0,chin+palm/2),(0,0,height),'Neck')
        bone('Locks',(0,palm,chin+palm),(0,palm,top),'Face')
        bone('Collar',(0,0,neck),(0,palm,neck+palm),'Chest')
        bone('Bag',(0,arm,top-palm),(0,arm,hip+palm),'Chest')
        bone('Hem',(0,0,hip+palm),(0,0,hip-palm*2),'Hip')
        for sign,tag in sides:
            x=sign*waist
            bone('Thigh'+tag,(x,0,hip),(x,0,hip-reach),'Hip')
            bone('Shin'+tag,(x,0,hip-reach),(x,0,restFloor+ankle),'Thigh'+tag)
            bone('Foot'+tag,(x,0,restFloor+ankle),(x,-heel/3,restFloor+sole),'Shin'+tag)
            bone('Toe'+tag,(x,-heel/3,restFloor+sole),(x,-2*heel/3,restFloor+sole),'Foot'+tag)
            x=sign*arm
            elbow=top-upper
            wrist=elbow-lower
            bone('Arm'+tag,(x,0,top),(x,0,elbow),'Chest')
            bone('Sleeve'+tag,(x,0,elbow),(x,0,wrist),'Arm'+tag)
            bone('Hand'+tag,(x,0,wrist),(x,0,wrist-palm),'Sleeve'+tag)
            bone('Thumb'+tag,(x,-joint*2,wrist-joint),(x,-joint*3,wrist-palm),'Hand'+tag)
            bone('Curl'+tag,(x,0,wrist-palm),(x,0,wrist-hand),'Hand'+tag)
            if sign==self.hand:
                bone('Grip',(x,0,wrist-palm),(x,0,wrist),'Hand'+tag)

    def root(self,key):
        return self.bones[key][0]

    def shoe(self,step,sign):
        # In stance the whole foot has one fixed world transform. During
        # transfer rock around the toe on release and the heel on arrival.
        first=int(sign==self.hand)
        n=spec['steps']-1
        slot=first+2*int((step-first)//2)
        u=step-slot
        a=max(0,slot-1)
        b=min(n,slot+1)
        f=ease((u-1/8)*4/3)
        y=(n-a-(b-a)*f)*size/self.scale
        h=spec['strideLift']*sin(pi*clamp(u))**2
        rock=radians(spec['stepRoll'][0] if u<=.5 else -spec['stepRoll'][1])
        rock*=sin(tau*clamp(u))**2
        x=sign*waist
        pivot=(x,heel*(-2 if rock>0 else 1)/3,restFloor)
        cut=V((x,0,restFloor+ankle))
        m=T((0,y,h-restFloor))@spin(pivot,'X',rock)
        return m,m@cut

    def pose(self,frame):
        t=(frame-self.lag)/ticks
        u=min(float(spec['steps']),max(0.,t))
        n=spec['steps']-1
        progress=.5*u*u if u<1 else n-.5*(n+1-u)**2 if u>n else u-.5
        y=(n-progress)*size/self.scale
        swingCycle=self.hand*sin(pi*u)
        step=sin(pi*u)**2
        rate=ease(u)*ease(n+1-u)
        phase=self.hand*cos(pi*u)*rate
        wave=sin(tau*(t+self.k)/spec['steps'])
        check=ease(t-n+1)*ease(n+1+hz/ticks-t)
        glance=(1 if self.line==0 else -1)*look*check
        goals={s:self.shoe(u,s) for s,_ in sides}
        # Project the pelvis onto the intersection of both leg reaches.
        # Keep the knees bent at mid stance without skating either sole.
        hipZ=hip+joint*step
        lateral=joint*swingCycle
        for s,(matrix,point) in goals.items():
            d=(point.y-y)**2+lateral*lateral
            hipZ=min(hipZ,point.z+sqrt((2*reach-joint)**2-d))
        pelvis=T((lateral,y,hipZ-hip))@spin(self.root('Hip'),'Y',roll*swingCycle/3)
        pelvis=pelvis@spin(self.root('Hip'),'Z',turn*phase/2)
        spine=pelvis@spin(self.root('Spine'),'X',roll*(1+rate)/2)
        spine=spine@spin(self.root('Spine'),'Z',-turn*phase)
        chest=spine@spin(self.root('Chest'),'Y',-roll*swingCycle/2)
        chest=chest@spin(self.root('Chest'),'Z',glance/3)
        head=chest@spin(self.root('Neck'),'Z',glance*2/3+roll*wave)
        head=head@spin(self.root('Neck'),'X',-roll*(1+phase/2))
        m={'Hip':pelvis,'Spine':spine,'Chest':chest,'Neck':head,'Face':head,
           'Locks':head@spin(self.root('Locks'),'X',tilt*(step+wave)/2),
           'Collar':chest@spin(self.root('Collar'),'X',roll*wave),
           'Bag':chest@spin(self.root('Bag'),'X',roll*(step+1)),
           'Hem':pelvis@spin(self.root('Hem'),'X',flare*(rate+step)/4)}
        for sign,tag in sides:
            shoe,ankleAt=goals[sign]
            a,b,c=[self.root(k+tag) for k in ('Thigh','Shin','Foot')]
            start=pelvis@a
            axis=ankleAt-start
            pole=V((0,-1,0))
            knee=(start+ankleAt)/2
            knee+=(pole-pole.project(axis)).normalized()*sqrt(max(0,reach*reach-axis.length_squared/4))
            m['Thigh'+tag]=segment(a,b,start,knee)
            m['Shin'+tag]=segment(b,c,knee,ankleAt)
            m['Foot'+tag]=m['Toe'+tag]=shoe
            a,b,c=[self.root(k+tag) for k in ('Arm','Sleeve','Hand')]
            loaded=sign==self.hand
            canopy=loaded and self.roof!='hood'
            reachBack=sign*phase*swing
            upperAt=chest@spin(a,'Y',-sign*tilt)
            pitch=(reachBack-bend/2) if not loaded else reachBack/4-bend/2
            armAt=upperAt@spin(a,'X',pitch)
            curl=(pi/2+bend if canopy else pi/2-bend if self.bag=='camera' else bend) if loaded else bend
            sleeve=armAt@spin(b,'X',-curl)
            if loaded:
                sleeve=sleeve@spin(b,'Z',-sign*bend)
            palmAt=sleeve@spin(c,'X',bend if canopy else bend/2)
            m['Arm'+tag],m['Sleeve'+tag],m['Hand'+tag]=armAt,sleeve,palmAt
            m['Thumb'+tag]=palmAt@spin(self.root('Thumb'+tag),'Y',sign*(roll*wave if not loaded else tilt))
            m['Curl'+tag]=palmAt@spin(self.root('Curl'+tag),'Y',sign*(bend if loaded else roll+roll*wave/2))
            if loaded:
                grip=self.root('Grip')
                # Keep the ferrule above the cuff as the elbow rolls.
                m['Grip']=T(palmAt@grip)@Matrix.Rotation(tilt*swingCycle/2,4,'Y')@T(-grip)
        assert self.bones.keys()==m.keys()
        return m
