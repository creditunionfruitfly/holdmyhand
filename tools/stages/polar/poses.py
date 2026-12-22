"""Pose the same rigid mounts as the player at a course station in the studio."""
from math import pi,tau,sin,cos,radians
from mathutils import Matrix,Vector

bases={}
def ease(x):
    return min(1,max(0,x))


def smooth(a,b,m):
    t=ease((m-a)/(b-a))
    return t*t*(3-2*t)


def spin(axis,a):
    return Matrix.Rotation(a,4,axis)


def grow(x,y,z):
    return Matrix.Diagonal((x,y,z,1))


def shift(x,y,z):
    return Matrix.Translation((x,y,z))


def step_count(t,start,n):
    # Keep each foot fixed on its support half-stride.
    k=max(0,int((t-start)/2))*2+start
    return max(0,k-1)+(min(n,k+1)-max(0,k-1))*smooth(k,k+1,t)


def penguin(cast,a,s,group,index,m,seconds):
    size=cast['birds'][index][-2]*cast['height']
    first,last=cast['crossing']
    t=cast['steps']*ease((m-first)/(last-first))*cast['birds'][index][-1]
    stride=cast['stride']/size
    roll=cast['roll']
    beat=seconds*cast['beat']+index
    rock=roll*(a['sway']*cos(beat)+sin(pi*t))
    at=lambda key:Vector(cast[key])
    if group.startswith('Foot'):
        side=-1 if group=='FootL' else 1
        x,y,z=at('foot')
        forward=step_count(t,int(side>0),cast['steps'])
        high=max(0,-side*sin(pi*t))
        return s@shift(side*x,y-forward*stride,z+high*cast['lift']/size)@spin('X',-high*roll)
    body=s@shift(0,-t*stride,roll*a['heave']*abs(sin(pi*t)))@spin('Y',rock)
    if group=='Look':
        glance=cast['turn']*sin(beat*2+index)
        return body@Matrix.Translation(at('pivot'))@spin('Z',glance)@spin('X',roll*sin(beat*3))
    if group.startswith('Wing'):
        side=-1 if group=='WingL' else 1
        x,y,z=at('wings')
        tilt=cast['beat']*(a['wingRest']+a['wingTilt']*sin(beat+side)+a['wingBeat']*abs(sin(pi*t)))
        return body@shift(x*side,y,z)@spin('Y',-side*tilt)
    return body


def powder(cfg,course,tag,i,k,m):
    f=cfg['fall']
    a=cfg['acting']
    d=m-course[i][1]
    w,y,h=f['source']
    if tag=='Bank':
        t=smooth(-f['rest']*2,-f['rest'],d)
        return None if not t else shift((1-t)*f['width'],0,0)@grow(t,1,t)
    lag=k*f['rest']/f['plumes'] if tag in ('Puff','Snow') else 0
    t=ease((d+f['lead']-lag)/(f['lead']-f['rest']))
    if not t:
        return None
    u=t*t*(2-t)
    height=h*(1-t*t)
    lift=f['height']
    if tag=='Gate':
        return shift((w-abs(course[i][2]))*(1-u),0,height)@spin('Y',tau*round(f['tumble'])*(1-u))
    if tag=='Tumble':
        v=(k+.5)/f['rollers']
        x=w*(1-u)+u*(lift+f['drift']*v)
        y=y*(1-u)+sin(k*a['scatterPeriod'])*lift
        scatter=1-smooth(-f['rest'],-f['rest']/2,d)
        sweep=shift(x,y,height+lift*(a['toss']+a['skip']*k)*scatter)@spin('Y',-tau*t*(f['tumble']+v))
        return sweep@grow(scatter,scatter,scatter) if scatter else None
    size=smooth(0,a['fill'],t)*(1-smooth(-f['rest']+lag,f['trail']+lag,d))
    if not size:
        return None
    x=w*(1-u)+u*(lift+f['drift']*k/(f['plumes']-1))
    r=f['fan']*4*t*(1-t)
    air=height+(lift+r)*a['froth']+a['loft']*k
    return shift(x,y*(1-u)+sin(k*a['scatterPeriod']),air)@spin('Z',k+t*pi)@grow(size,size,size)


def calve(cfg,course,tag,i,m):
    cut=cfg['calve']
    a=cfg['acting']
    start,hit=cfg['sections'][-3:-1]
    age=m-hit
    wave=course[-1][1]-hit
    if tag=='Gate':
        opening=smooth(-cut['slump'],0,age)
        return shift(0,0,-cut['foot']*opening) if opening<1 else None
    if tag in ('Tower','Splinter'):
        if tag=='Splinter' and age>0:
            return None
        j=i-(cut['pieces']-1)/2
        lag=abs(j)*cut['delay']
        u=ease((m-start-lag)/(hit-start))
        sink=smooth(0,cut['rise'],age)
        settle=smooth(cut['rise'],cut['cooling'],age)
        roll=(pi/2)*u*(a['windUp']+(1-a['windUp'])*u*u)
        roll+=(radians(cut['rotation'])-pi/2)*sink*(1-settle)+sin(i)*cut['split']*u/2
        x=j*cut['split']*u*2
        drop=cut['slump']*(sink-settle)+cut['bob']*settle
        if tag=='Splinter':
            f=smooth(-cut['crumble'],0,age)
            x+=j*cut['split']*f
            drop+=cut['fling']*f
            roll+=cut['split']*f
        return shift(x,0,-drop)@spin('X',roll)
    if tag in ('Punch','Wall'):
        t=age-i*cut['slump']/cut['jets']
        if not 0<t<cut['hang']:
            return None
        end=cut['hang']
        peak=cut['rise']
        u=1-((t-peak)/(peak if t<peak else end-peak))**2
        v=a['funnel']+a['swell']*t/end
        return shift(0,0,-cut['lip']*(1-u))@grow(v,v,u)
    if tag=='Swash':
        if not 0<age<wave+cut['drain']:
            return None
        life=smooth(0,cut['rise'],age)*(1-smooth(wave,wave+cut['drain'],age))
        return grow(age/wave,age/wave,life)
    if tag=='Lace':
        y=(age-wave)/cut['spread']
        return None if abs(y)>=1 else grow(1,1,1-y*y)
    raise ValueError(tag)


def set_piece(scene,cfg,read,m,key=False):
    course=read('hazards')['polar']['crossings']
    perf=read('performance')['course']
    sec=m/perf['takeSpeed']+perf['rampSteps']/(2*perf['cadence'])
    for obj in scene.objects:
        bases.setdefault(obj.name,obj.matrix_world.copy())
    for obj in scene.objects:
        tag,_,keypart=obj.name.partition('-')
        if tag not in ('Bird','Look','WingL','WingR','FootL','FootR','Gate','Bank','Puff','Snow','Tumble',
                       'Tower','Splinter','Punch','Wall','Swash','Lace','Fly','Berg','Drift'):
            continue
        i,_,suffix=keypart.partition('-')
        i=int(i)
        base=bases[obj.name]
        if tag in ('Bird','Look','WingL','WingR','FootL','FootR'):
            pose=penguin(cfg['rookery'],cfg['acting'],bases['Bird-'+str(i)],tag,i,m,sec)
        elif tag=='Fly':
            flag=cfg['apron']
            pose=base@spin('Z',flag['flutter']*sin(sec*flag['wind']+i))
        elif tag in ('Berg','Drift'):
            brash=cfg['tongues']
            w=sec*brash['freq']+i
            pose=base@shift(0,0,brash['bob']*sin(w))@spin('X',brash['tilt']*cos(w))
        elif tag in ('Bank','Puff','Snow','Tumble') or (tag=='Gate' and course[i][0]=='powder'):
            local=powder(cfg,course,tag,i,int(suffix or 0),m)
            pose=base@local if local else None
        elif tag!='Gate' or course[i][0]=='fracture':
            local=calve(cfg,course,tag,i,m)
            pose=base@local if local else None
        else:
            continue
        if pose is not None:
            obj.matrix_world=pose
        obj.hide_render=obj.hide_viewport=pose is None
        if key:
            for prop in ('location','rotation_euler','scale','hide_render','hide_viewport'):
                obj.keyframe_insert(data_path=prop,frame=scene.frame_current)
