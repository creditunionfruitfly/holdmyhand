"""Bind and sample the six independent skeletons in each street crossing."""
from pathlib import Path
import sys
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
import bpy
from pedals import *


def make_bones(group,key):
    bones=bpy.data.armatures.new(key)
    rig=bpy.data.objects.new(key,bones)
    bpy.context.scene.collection.objects.link(rig)
    bpy.context.view_layer.objects.active=rig
    rig.select_set(True)
    bpy.ops.object.mode_set(mode='EDIT')
    for actor in group:
        for name,(a,b,parent) in actor.bones.items():
            bone=bones.edit_bones.new(actor.name+'.'+name)
            bone.head=actor.anchor@a
            bone.tail=actor.anchor@b
            if parent:
                bone.parent=bones.edit_bones[actor.name+'.'+parent]
    bpy.ops.object.mode_set(mode='OBJECT')
    for bone in rig.pose.bones:
        bone.rotation_mode='QUATERNION'
    return rig


def check_pose(actor,m):
    # Every joint remains connected even when the knee is nearly
    # straight. Check both ends of the contact patch during toe-off.
    soleHeight=[]
    for key,(a,b,parent) in actor.bones.items():
        if parent:
            assert (m[key]@a-m[parent]@a).length<joint/100,(actor.name,key)
        if not key.startswith('Foot'):
            continue
        x=a.x
        tips=[m[key]@V((x,y,restFloor)) for y in (-2*heel/3,heel/3)]
        soleHeight.append(min(p.z for p in tips))
    assert min(soleHeight)>-joint/100 and min(soleHeight)<joint/100,soleHeight
    return m


def animate(rig,group):
    scene=bpy.context.scene
    scene.render.fps=hz
    scene.frame_start=1
    scene.frame_end=duration+1
    take=bpy.data.actions.new('Cross '+str(group[0].line))
    rig.animation_data_create()
    rig.animation_data.action=take
    # Each world-space joint pose is the skin transform times the
    # original bone frame. Recover the basis of the Blender edit bone.
    for actor in group:
        bones={k:rig.pose.bones[actor.name+'.'+k] for k in actor.bones}
        rest={k:bone.bone.matrix_local.copy() for k,bone in bones.items()}
        anchor=actor.anchor
        bind={k:anchor.inverted()@r for k,r in rest.items()}
        initial={k:b.inverted() for k,b in bind.items()}
        previous={}
        for frame in range(duration+1):
            transforms=check_pose(actor,actor.pose(frame))
            for k,(a,b,parent) in actor.bones.items():
                local=transforms[k]
                if parent:
                    local=transforms[parent].inverted()@local
                basis=initial[k]@local@bind[k]
                q=basis.to_quaternion()
                if k in previous and previous[k].dot(q)<0:
                    q.negate()
                previous[k]=q.copy()
                bone=bones[k]
                if not parent:
                    bone.location=basis.translation
                    bone.keyframe_insert('location',frame=frame+1,group=actor.name)
                else:
                    assert basis.translation.length<joint/100,(actor.name,k,basis.translation)
                bone.rotation_quaternion=q
                bone.keyframe_insert('rotation_quaternion',frame=frame+1,group=actor.name)
    scene.frame_set(1)
    # Reload the evaluated Blender channel values at each heel strike
    # and compare to the procedural source in metres.
    for tick in [*range(0,travel,ticks),travel,duration]:
        scene.frame_set(tick+1)
        for actor in group:
            m=actor.pose(tick)
            for k,(head,tail,_) in actor.bones.items():
                pose=rig.pose.bones[actor.name+'.'+k]
                for expected,actual in [(head,pose.head),(tail,pose.tail)]:
                    diff=(actor.anchor@m[k]@expected-actual).length
                    assert diff<joint/100,(actor.name,tick,k,diff)
    scene.frame_set(1)


def cast(index):
    group=[Walker(index,k) for k in range(city['motion']['walkers'])]
    assert len(group)==len(spec['cast'][index])
    rig=make_bones(group,'Scramble-'+str(index))
    animate(rig,group)
    print(rig.name,len(group),'walkers',len(rig.pose.bones),'bones',duration+1,'frames',flush=True)
    return rig,group


if __name__=='__main__':
    for i in range(len(spec['cast'])):
        bpy.ops.wm.read_factory_settings(use_empty=True)
        cast(i)
