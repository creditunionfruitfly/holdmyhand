"""Use the actual gameplay transforms and both complete armatures in Cycles."""
from pathlib import Path
import json
import numpy as np
import bpy
from mathutils import Matrix

# A RaySynapse Y-up matrix back to the Blender stage's +Y street.
basis=Matrix(((1,0,0,0),(0,0,-1,0),(0,1,0,0),(0,0,0,1)))
inverse=basis.transposed()


def curves(obj,paths):
    action=bpy.data.actions.new('Move '+obj.name)
    obj.animation_data_create().action=action
    for path,channels in paths.items():
        for i,values in enumerate(np.array(channels).T):
            if np.allclose(values,values[0]):
                getattr(obj,path)[i]=values[0]
                continue
            curve=action.fcurve_ensure_for_datablock(obj,path,index=i)
            keys=curve.keyframe_points
            keys.add(len(values))
            xy=np.column_stack((np.arange(len(values))+1,values)).astype(np.float32)
            keys.foreach_set('co',xy.ravel())
            # No spline overshoot past contact or release.
            for key in keys:
                key.interpolation='LINEAR'
            curve.update()


def from_game(matrix):
    return basis@Matrix(matrix.T).to_4x4()@inverse


def animate(obj,stream):
    obj.rotation_mode='QUATERNION'
    paths=dict(location=[],rotation_quaternion=[],scale=[])
    for pose in stream:
        p,r,s=from_game(pose).decompose()
        prior=paths['rotation_quaternion']
        if prior and prior[-1].dot(r)<0:
            r.negate()
        paths['location'].append(p)
        prior.append(r)
        paths['scale'].append(s)
    curves(obj,paths)


def actors(root,stem,gate,stop,hz):
    file=root/('scramble-'+stem+'.blend')
    with bpy.data.libraries.load(str(file),link=False) as (source,target):
        target.objects=source.objects
    people=bpy.data.collections.new('Walk '+stem)
    bpy.context.scene.collection.children.link(people)
    for obj in target.objects:
        people.objects.link(obj)
    rig,=[obj for obj in people.objects if obj.type=='ARMATURE']
    rig.matrix_world=gate
    anim=rig.animation_data
    take=anim.action
    # The source holds its planted pose for the last second. Place
    # this hold on exactly the same fractional frame as the player.
    start=stop-(take.frame_range[1]-take.frame_range[0]-hz)
    anim.action=None
    strip=anim.nla_tracks.new().strips.new('Walk '+stem,round(start),take)
    strip.frame_start=start
    strip.frame_end=start+take.frame_range[1]-take.frame_range[0]
    strip.extrapolation='HOLD'
    assert abs(strip.scale-1)<np.finfo(np.float32).eps*hz
    assert all(o.parent==rig and o.modifiers['Crossing'].object==rig for o in people.objects if o!=rig)
    return rig


def stage(root,s):
    hazards=json.loads(Path('data/hazards.json').read_text())['tokyo']['crossings']
    tolerance=json.loads(Path('data/tokyo.json').read_text())['commuters']['reserve']
    indexes=[i for i,item in enumerate(hazards) if item[0]=='crowd']
    with (root/'cues.txt').open() as f:
        hz,first=map(int,f.readline().split())
        stops=[float(v)-first+1 for v in f.readline().split()]
        names=f.readline().split()
        frames=np.loadtxt(f)
    assert len(set(names))==len(names) and np.isfinite(frames).all()
    pose=frames[:,2:].reshape(len(frames),len(names),4,3)
    positions=frames[:,0]
    assert np.all(np.diff(positions)>0)
    s.frame_start=1
    s.frame_end=len(positions)
    s.render.fps=hz
    gates=['Gate-'+str(k) for k in indexes]
    for obj in list(s.objects):
        if obj.name in gates or obj.name.startswith(('Foot-','March-')):
            bpy.data.objects.remove(obj,do_unlink=True)
        elif obj.name.startswith('Train-'):
            track=np.tile(obj.location,(len(frames),1))
            track[:,1]+=frames[:,1]
            curves(obj,dict(location=track))
    for k,name in enumerate(names):
        if name not in gates:
            animate(s.objects[name],pose[:,k])
    for stem,key,stop in zip(('red','gold'),gates,stops,strict=True):
        gate=from_game(pose[0,names.index(key)])
        rig=actors(root,stem,gate,stop,hz)
        hips=[b for b in rig.pose.bones if b.name.endswith('.Hip')]
        s.frame_set(round(stop+hz/2))
        assert min((rig.matrix_world@b.head-gate.translation).xy.length for b in hips)<tolerance
        print(rig.name,len(hips),'walkers stop at',stop)
    print(len(frames),'frames,',len(names),'transforms at',hz,'Hz')
    return positions
