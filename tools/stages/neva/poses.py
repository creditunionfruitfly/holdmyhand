"""Pose the bridge and the two splashes at the inspection markers in studio.py."""
from math import radians, sqrt, atan, atan2
from mathutils import Vector, Quaternion

bases={}


def smooth(a,b,m):
    u=min(1,max(0,(m-a)/(b-a)))
    return u*u*(3-2*u)


def set_piece(scene,cfg,read,m,key):
    wave=cfg['surge']
    kit,bridge,lion=cfg['kit'],cfg['bridge'],cfg['lion']
    rock,action=cfg['strike'],cfg['action']
    rubble=rock['radius']
    t=m-action['impact']
    crest=action['crest']
    width=crest-action['impact']
    a=lion['ball']
    ledge=lion['plinth']+lion['stand']
    fall=read('performance')['course']['takeSpeed']*sqrt(2*ledge/read('gait')['gravity_mps2'])
    jump=m-lion['at'][-1]
    toss,skip=lion['toss'],lion['skip']
    across=kit['road']/2+cfg['pier']['wing']
    splash=(across+a)/lion['seat']
    distance=max(0,fall+toss+jump)
    roll=lion['seat']*distance/(fall+toss)
    pull=smooth(action['impact'],crest,m)*(1-smooth(crest,crest+cfg['props']['release'],m))
    lift=cfg['props']['sole']*pull
    for obj in scene.objects:
        group,_,index=obj.name.partition('-')
        if group not in ('Asteroid','Tail','Burst','Jet','Wash','Spray','Leaf','Dimple',
                         'Comb') and obj.name not in ('Paw-1','Gate-4','Gate-9'):
            continue
        matrix=bases.setdefault(obj.name,obj.matrix_world.copy())
        obj.matrix_world=matrix
        visible=True
        if group=='Leaf':
            obj.rotation_euler[1]-=radians(bridge['sweep'])*smooth(cfg['join'][0],cfg['finish'],m)
        elif group=='Paw':
            arm=obj.location.x-lion['seat']
            obj.rotation_euler[1]+=atan(lion['lift']/arm)*smooth(-lion['wind'],-cfg['props']['opening'],jump)
        elif obj.name=='Gate-4':
            q=(jump+toss)/(toss-skip) if jump < -skip else (jump+skip)/skip
            obj.location.x-=roll
            obj.location.z+=a*max(0,4*q*(1-q))-ledge*min(distance/fall,1)**2-max(0,roll-across)**2/a
            obj.rotation_euler[1]-=roll/a
            visible=roll<across+2*a
        elif group=='Dimple':
            u=(jump-(splash-1)*(fall+toss))/toss
            visible=0<u<1
            if visible: obj.scale=(1+u,1+u,4*u*(1-u))
        elif group in ('Asteroid','Tail'):
            visible=m>action['streak'] and t<rock['submerge']
            if visible:
                f=t/(action['streak']-action['impact'])
                x,y,z=rock['drift']
                axis=Vector((x,y,z))
                obj.location+=axis*f
                sink=smooth(0,rock['submerge'],t)
                obj.location.z-=2*rubble*sink
                obj.scale*=smooth(action['streak'],action['streak']+rock['heat'],m)*(1-sink)
                if group=='Asteroid':
                    obj.rotation_euler.rotate(Quaternion(axis.normalized(),(1-f)*rock['spin']))
        elif group in ('Jet','Burst'):
            delay=int(index)*rock['heat']/wave['plumes']
            u=t-delay
            length=wave['hang']-delay-(0 if group=='Jet' else rock['heat'])
            visible=0<u<length
            if visible:
                w=wave['collar']/(wave['collar']+rubble)*(1+u/length)
                rise=wave['rise']
                h=1-(1-u/rise)**2 if u<rise else 1-((u-rise)/(length-rise))**2
                obj.scale=(w,w,h)
                obj.location.z-=rubble*(1-smooth(0,rock['heat'],u)+smooth(length-rock['heat'],length,u))
        elif group=='Wash':
            visible=0<t<wave['travel']
            if visible:
                h=smooth(0,wave['rise'],t)*(1-smooth(width,wave['travel'],t))
                obj.scale=(t/width,t/width,h)
        elif group=='Spray':
            visible=abs(m-crest)<wave['spill']
            if visible: obj.scale.z*=1-((m-crest)/wave['spill'])**2
        else:
            obj.location.z+=lift-cfg['props']['sole']+wave['buoy']*(1-smooth(0,wave['spread'],abs(m-crest)))
            if group=='Comb':
                obj.rotation_euler[0]-=int(index)*atan2(lift,read('hazards')['neva']['bandDepth']/2)
        obj.hide_render=not visible
        obj.hide_viewport=not visible
        if key:
            for path in ('location','rotation_euler','scale','hide_render','hide_viewport'):
                obj.keyframe_insert(data_path=path)
