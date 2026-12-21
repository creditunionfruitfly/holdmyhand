"""Bind and sample the six independent skeletons in each street crossing."""
from pathlib import Path
import sys
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
import bpy
from pedals import *


sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'clock'))
from armature import make_bones,key_poses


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
    key_poses(rig,group,'Cross '+str(group[0].line),hz,duration,joint,check_pose,
              [*range(0,travel,ticks),travel,duration])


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
